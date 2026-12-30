#!/usr/bin/env python3
"""mwlink68k17.py -- run the CW11 Gold CD's IDE 68K linker plugin ("MacOS 68K Linker", PEF/PPC built 1996-12-27;
unmodified) under Unicorn.  The linker of EV 1.0.3 to 1.0.5 and EV Override 1.0.0.

    python -I buildkit/tools/machost/mwlink68k17.py <plugin base> <workdir> <spec.json>

The same job and the same spec.json as mwlink68k3.py (the CW Pro 3 plugin, EVO's linker), whose host this file
subclasses: only the plugin interface differs, IDE 1.7's against IDE 2.1's.

What the 1.7 plugin reads, measured (a read hook on the context, the callbacks' procInfo
and arguments, and the callers of the callback wrappers in the plugin's code):
- ctx: +0 request (long: -2 init, 0 link, -1 term), +0x10 project FSSpec, +0x56 number of project files (long),
  +0x2de the one callback table.  It writes the output beside the project file.
- callbacks (table offset: arguments): +4 GetNamedPreferences(ctx, Pascal name, Handle*), +8 GetFileInfo(ctx,
  file 0.., info*), +0xc GetSegmentInfo(ctx, segment 1.., info*), +0x10 LoadObjectData(ctx, file, Handle*),
  +0x18 FreeObjectData(ctx, file, Handle), +0x1c ReportError(ctx, line 1, line 2, number), +0x20 ReportWarning
  (same), +0x34 Alert(ctx, Pascal message, OSErr), +0x38 UserBreak(ctx), +0x3c ShowStatus(ctx, line 1, line 2).
- file info: +0 FSSpec, +0x46 file type ('TEXT' a source, 'MPLF' a library), +0x4a / +0x4e dates, +0x52 segment,
  +0x54 hasobjectcode, +0x55 hasresources, +0x56 isresourcefile, +0x57 weakimport, +0x58 initbefore.
- segment info: Str31 name (a Pascal string, where Pro 3 takes a C string), short attributes at +32.
- panels "68K CodeGen" (version 5, 22 bytes; the byte map is Pro 3's version 6: 2 code model, 3 68020, 9 far
  strings, 10 A6 frames, 11 4-byte ints, 12 8-byte doubles, 16 far data), "68K Project" (version 7), "68K Linker"
  (version 7), "CFM68K" (version 4): all four must be given in this IDE's layout (spec "panels"); the caller takes
  them from the CD's "Basic Toolbox 68k" stationery and sets what the project sets.
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mwlink68k3 as M  # noqa: E402


class Ide17Link(M.IdeLink):
    def __init__(self, plugin, spec):
        super().__init__(plugin, spec)
        self.wr(self.ctx + 0x56, bytes(0x400 - 0x56))     # Pro 3's fields from here on are not this IDE's
        self.w32(self.ctx + 0x56, len(self.files_))
        t = self.alloc(0x200)
        for s in range(0, 0x200, 4):
            self.w32(t + s, 0xC0000000 | (0x2de << 8) | (s >> 2))
        self.w32(self.ctx + 0x2de, t)

    def f__MPIsFullyInitialized(self, *a): return 0       # no Multiprocessing library: the single-thread path
    def f__MPLibraryIsCompatible(self, *a): return 0

    def cb_2de_4(self, ctx, pname, pout, *a):             # GetNamedPreferences (a Pascal name here)
        d = self.panels.get(self.pstr(pname).decode("mac_roman"))
        if d is None:
            return 2
        h = self.newh(len(d))
        self.wr(self.r32(h), d)
        self.w32(pout, h)
        return 0

    def cb_2de_8(self, ctx, which, out, *a):              # GetFileInfo
        which = M.s32(which)
        if not 0 <= which < len(self.files_):
            return 2
        path, seg, obj = self.files_[which]
        self.wr(out, bytes(0x5a))
        self.spec_at(out, path)
        self.wr(out + 0x46, b"MPLF" if obj is None else b"TEXT")
        self.w32(out + 0x4a, 0xB5000000 + which)
        self.w32(out + 0x4e, 0xB5000000 + which)
        self.w16(out + 0x52, seg)
        self.wr(out + 0x54, bytes([1 if obj is not None else 0]))
        return 0

    def cb_2de_c(self, ctx, which, out, *a):              # GetSegmentInfo
        which = M.s32(which) - 1
        if not 0 <= which < len(self.segments):
            return 2
        name, attrs = self.segments[which]
        nm = name.encode("mac_roman")[:31]
        self.wr(out, bytes([len(nm)]) + nm + bytes(31 - len(nm)) + struct.pack(">H", attrs))
        return 0

    def cb_2de_10(self, ctx, which, pout, *a):            # LoadObjectData
        return self.cb_266_4(ctx, which, pout)

    def cb_2de_18(self, ctx, which, h, *a):               # FreeObjectData
        return 0

    def report(self, kind, l1, l2):
        txt = " ".join(self.cstr(x).decode("mac_roman").replace("\r", " ") for x in (l1, l2) if x)
        print("%s: %s" % (kind, txt), flush=True)
        return 0

    def cb_2de_1c(self, ctx, l1, l2, number, *a):         # ReportError
        self.errors += 1
        return self.report("Error", l1, l2)

    def cb_2de_20(self, ctx, l1, l2, number, *a):         # ReportWarning
        return self.report("Warning", l1, l2)

    def cb_2de_34(self, ctx, msg, err, *a):               # Alert
        self.errors += 1
        print("Error: %s (%d)" % (self.pstr(msg).decode("mac_roman"), M.s32(err)), flush=True)
        return 0

    def cb_2de_38(self, ctx, *a):                         # UserBreak
        return 0

    def cb_2de_3c(self, ctx, l1, l2, *a):                 # ShowStatus
        return 0


def main():
    plugin, work, specfile = sys.argv[1:4]
    plugin = os.path.abspath(plugin)
    spec = json.load(open(specfile))
    for n in ("68K CodeGen", "68K Project", "68K Linker", "CFM68K"):
        if n not in spec["panels"]:
            sys.exit("mwlink68k17: panel %r missing (give all four in the CW11 IDE's layout)" % n)
    os.chdir(work)
    e = Ide17Link(plugin + ".data", spec)
    r = e.request(-2)
    if r == 0:
        r = e.request(0)
        e.request(-1)
    for ref in list(e.rfiles):
        e.f_CloseResFile(ref)
    print("[mwlink68k17] result %d, %d errors" % (r, e.errors), file=sys.stderr)
    sys.exit(1 if r or e.errors else 0)


if __name__ == "__main__":
    main()
