"""THINK C 6.0.1's 68k compiler on Unicorn. The compiler is no program: it is a translator, a file that the THINK Project
Manager loads and calls with a block of its wishes and callbacks. Here is the Project Manager's side of that, and the few
traps the compiler uses. compile_c() gives the parts of the object: {"CODE": bytes, "CREL": relocations of it, "DATA":, ...}."""
import os
import struct
import sys

import unicorn as U
from unicorn import m68k_const as M

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import rsrc  # noqa: E402

HEAP, STACK, SHELL, TRAPS = 0x100000, 0x1F00000, 0x1F80000, 0xF0000
D0, A0, A1, A5, A7, PC = (getattr(M, "UC_M68K_REG_" + r) for r in ("D0", "A0", "A1", "A5", "A7", "PC"))
TRANSLATE, START = 0, 8                 # the first byte of the block
CODE_RESOURCE = 0x80                    # the block's byte 6: the project's type
CALLBACK, RETURNED = 0xAFFF, 0xAFFE     # traps no Macintosh has


class ThinkC:
    def __init__(self, translator, prefix, find):
        """TRANSLATOR: the file's resource fork; PREFIX: the text of the project's Prefix page; FIND(name) -> bytes or None"""
        self.find, self.parts, self.stop = find, {}, None
        u = self.u = U.Uc(U.UC_ARCH_M68K, U.UC_MODE_BIG_ENDIAN)
        u.ctl_set_cpu_model(M.UC_CPU_M68K_M68020)
        u.mem_map(0, 0x2000000)
        self.top, self.size, self.room, self.loaded = HEAP, {}, {}, {}
        self.res = {(r.type, r.id): r.data for r in rsrc.load(translator).resources}
        code = {i: d for (t, i), d in self.res.items() if t == "CODE"}
        above, below, size, table = struct.unpack_from(">4I", code[0])
        self.a5 = self.pointer(above + below) + below
        self.put(0x904, ">II", self.a5, self.a5 - below)            # CurrentA5, CurStackBase
        at = {}
        for i in code:
            at[i] = self.pointer(len(code[i]))
            u.mem_write(at[i], code[i])
        for o in range(0, size, 8):                                 # every segment is loaded
            offset, _, i, _ = struct.unpack_from(">4H", code[0], 16 + o)
            self.put(self.a5 + table + o, ">HHI", i, 0x4EF9, at[i] + 4 + offset)
        self.entry = self.a5 + struct.unpack_from(">I", code[1], 4)[0]
        self.calls = {0x0C: self.open, 0x10: lambda sp: 0, 0x2C: lambda sp: 0, 0x30: self.take}     # 10: close, 2C: go on?
        self.block = self.pointer(0x80)
        for o in range(0x0C, 0x40, 4):
            self.put(self.block + o, ">I", SHELL + o)
            self.put(SHELL + o, ">HH", CALLBACK, 0x4E75)
        self.put(SHELL, ">H", RETURNED)
        self.put(self.block + 6, ">BxI", CODE_RESOURCE, self.handle(self.res["CNFG", 0][:10] + prefix + b"\0"))
        u.hook_add(U.UC_HOOK_INTR, self.exception)

    def get(self, a, form):
        v = struct.unpack(form, self.u.mem_read(a, struct.calcsize(form)))
        return v if len(v) > 1 else v[0]

    def put(self, a, form, *v):
        self.u.mem_write(a, struct.pack(form, *v))

    def text(self, a):
        d = bytes(self.u.mem_read(a, 256))
        return d[:d.index(0)].decode("mac-roman")

    # memory: nothing is ever given back
    def pointer(self, n):
        a = self.top = self.top + 15 & ~15
        self.top += n + 16
        if self.top > STACK - 0x80000:
            raise MemoryError
        return a

    def handle(self, data):
        h = self.pointer(4)
        self.resize(h, len(data))
        self.u.mem_write(self.get(h, ">I"), bytes(data))
        return h

    def resize(self, h, n):
        if n > self.room.get(h, -1):
            old = self.data(h) if h in self.size else b""
            self.room[h] = 2 * n + 64
            self.put(h, ">I", self.pointer(self.room[h]))
            self.u.mem_write(self.get(h, ">I"), old)
        self.size[h] = n

    def data(self, h):
        return bytes(self.u.mem_read(self.get(h, ">I"), self.size[h]))

    # what the compiler asks of the Project Manager, with C's calling
    def open(self, sp):
        name, _, length, kind, volume = self.get(sp, ">IHIII")
        text = self.find(self.text(name))
        if text is None:
            return 0
        p = self.pointer(len(text) + 2)
        self.u.mem_write(p, text)
        self.put(length, ">I", len(text))
        self.put(kind, ">4s", b"TEXT")
        self.put(volume, ">H", 0)
        return p

    def take(self, sp):
        kind, _, h = self.get(sp, ">4sHI")
        self.parts[kind.decode("mac-roman")] = self.data(h) if h else b""
        return 0

    def exception(self, u, number, _):
        try:
            pc = u.reg_read(PC)
            trap = self.get(pc, ">H")
            if number != 10:
                raise RuntimeError("exception %d" % number)
            if trap == RETURNED:
                self.stop = "returned"
                u.emu_stop()
                return
            if trap == CALLBACK:
                if pc - SHELL not in self.calls:
                    raise RuntimeError("callback %X" % (pc - SHELL))
                u.reg_write(D0, self.calls[pc - SHELL](u.reg_read(A7) + 4))
            else:
                self.trap(trap)
            u.reg_write(PC, pc + 2)
        except Exception as e:                  # Unicorn swallows it
            self.stop = "%s at %X, %r" % (hex(trap), pc, e)
            u.emu_stop()

    def trap(self, trap):
        u = self.u
        d0, a0, sp = u.reg_read(D0), u.reg_read(A0), u.reg_read(A7)
        if trap in (0xA81F, 0xA9A0):                                # Get1Resource, GetResource
            i, kind = self.get(sp, ">h4s")
            key = kind.decode("mac-roman"), i
            if key in self.res and key not in self.loaded:
                self.loaded[key] = self.handle(self.res[key])
            u.reg_write(A7, sp + 6)
            self.put(sp + 6, ">I", self.loaded.get(key, 0))
        elif trap == 0xA9A3:                                        # ReleaseResource
            u.reg_write(A7, sp + 4)
        elif trap == 0xA975:                                        # TickCount
            self.put(sp, ">I", 1000)
        elif trap == 0xA9C6:                                        # Secs2Date
            self.put(a0, ">7H", 1996, 1, 1, 0, 0, 0, 2)
        elif trap >= 0xA800:
            raise RuntimeError("not known")
        elif trap & 0xFF == 0x25:                                   # GetHandleSize
            u.reg_write(D0, self.size[a0])
        else:
            if trap & 0xFF == 0x22:                                 # NewHandle
                a0 = self.handle(bytes(d0))
            elif trap & 0xFF == 0x1E:                               # NewPtr
                a0 = self.pointer(d0)
            elif trap & 0xFF == 0x24:                               # SetHandleSize
                self.resize(a0, d0)
            elif trap & 0xFF == 0x28:                               # RecoverHandle
                a0 = next(h for h in self.size if self.get(h, ">I") == a0)
            elif trap & 0xFF == 0x46:                               # GetTrapAddress: temporary memory is not there
                a0 = TRAPS + 4 * (d0 & 0x3FF if d0 & 0xFFFF != 0xA88F else 0x9F)
            elif trap & 0xFF not in (0x1F, 0x23, 0x29, 0x2A, 0x49, 0x4A, 0x64):     # dispose, lock, purge, MoveHHi
                raise RuntimeError("not known")
            u.reg_write(A0, a0)
            u.reg_write(D0, 0)

    def ask(self, request, name=b""):
        p = self.pointer(len(name) + 1)
        self.u.mem_write(p, name + b"\0")
        self.put(self.block, ">BxI", request, p)
        self.put(self.block + 0x40, ">II", 0, 0)
        self.put(STACK, ">III", SHELL, 1, self.block)
        self.u.reg_write(A7, STACK)
        self.u.reg_write(A5, self.a5)
        self.stop = None
        try:
            self.u.emu_start(self.entry, 0xFFFFFFFE)
        except U.UcError as e:
            self.stop = self.stop or "%s at %X" % (e, self.u.reg_read(PC))
        if self.stop != "returned":
            raise RuntimeError("THINK C stopped: %s" % self.stop)
        if not self.u.reg_read(D0) & 0xFFFF:
            line, message = self.get(self.block + 0x40, ">II")
            sys.exit("THINK C, line %d of file %d: %s" % (line & 0xFFFF, line >> 16, self.text(message)))


def compile_c(translator, name, prefix, find):
    c = ThinkC(translator, prefix, find)
    c.ask(START)
    c.ask(TRANSLATE, name.encode("mac-roman"))
    return c.parts
