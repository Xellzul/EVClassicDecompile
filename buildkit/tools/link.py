"""Build Escape Velocity 1.0.5's PPC data fork end to end and compare it with the target.

    python buildkit/tools/link.py

1. compile every sources/**/*.c with decomp.toml's compiler and flags (a file's `// COMPILE:` line replaces the
   flags and its `// COMPILER:` the compiler), in link order (first FUNCTION marker address);
2. stage the prebuilt libraries ([link] libs: the CW11 Gold CD's runtime and ANSI libraries, SAT 2.3.8) at their
   addresses and the stub libraries;
3. link with the period linker, MWLinkPPC 1.7 (CW11 Gold's MPW tool under buildkit/tools/mpwhost; every symbol must
   resolve);
4. patch the stamp, write build/Escape Velocity.pef;
5. report the first differing offset against the target (and the function holding it).
"""
from __future__ import annotations

import os
import re
import shutil
import struct
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))                   # buildkit/tools
ROOT = os.path.dirname(os.path.dirname(TOOLS))                         # the repository
sys.path.insert(0, TOOLS)
import cwppc  # noqa: E402

BUILD = os.path.join(ROOT, "build")
OBJ = os.path.join(BUILD, "obj")
LNK = os.path.join(BUILD, "link")
PEF_OUT = os.path.join(BUILD, "Escape Velocity.pef")

UNDEF = re.compile("undefined [‘'](.*?)[’'] \\((code|data|descriptor)\\)")
MPLF = b"MPLFCWIE"      # a CodeWarrior object/library file
STUB = b"stubMPS "      # a PEF stub (import) library


def p(rel: str) -> str:
    return os.path.join(ROOT, *rel.split("/"))


def source_files(roots) -> list[tuple[int, str]]:
    found, dataonly = [], []
    for root in roots:
        for d, _, fs in os.walk(p(root)):
            for f in fs:
                if not f.endswith(".c"):
                    continue
                path = os.path.join(d, f)
                _, funcs = cwppc.read_source(path)
                if funcs:
                    found.append((min(a for a, _ in funcs), path))
                else:
                    # A data-only object has no FUNCTION marker: `// LINK-AFTER: <File>.c` places
                    # it right behind that file in link order.
                    m = re.search(r"^// LINK-AFTER:\s*(.+?)\s*$", open(path, encoding="latin-1").read(), re.M)
                    if m:
                        dataonly.append((m.group(1), path))
    for after, path in dataonly:
        base = next((a for a, f in found if os.path.basename(f) == after), None)
        if base is None:
            sys.exit(f"{path}: LINK-AFTER {after} names no source file with functions")
        found.append((base + 0.5, path))
    return sorted(found)


def compile_sources(cfg, files):
    """Returns [(first_addr, obj)]; exits if any source fails to compile."""
    os.makedirs(OBJ, exist_ok=True)
    out, failed = [], []
    for addr, src in files:
        stem = os.path.splitext(os.path.basename(src))[0]
        obj = os.path.join(OBJ, stem.replace(" ", "_") + ".o")
        flags, _ = cwppc.read_source(src)
        if flags is None:
            flags = cfg["build"]["default_flags"].split()
        # CW7 Gold's MPW MWCPPC 1.3 predates the option and rejects it ("unexpected parameter"):
        # the QCAPI.c part. Its objects carry no exception hunks anyway.
        if not any(f.startswith("-Cpp_exceptions") for f in flags) and cwppc.file_compiler(src) != "CW7":
            flags = flags + ["-Cpp_exceptions", "off"]
        compiler = cwppc.file_compiler(src) or cfg["build"]["compiler"]
        try:
            shutil.copyfile(cwppc.compile_object(cfg, src, flags, compiler), obj)
        except SystemExit as e:
            print(f"  {os.path.basename(src)}: COMPILE FAILED\n{str(e)[:400]}")
            failed.append(os.path.basename(src))
            continue
        out.append((addr, obj))
        print(f"  {os.path.basename(src)}: ok")
    if failed:
        sys.exit("not linking: %s failed to compile" % ", ".join(failed))
    return out


def stage_libs(lk):
    """Copy the libraries into the link dir under plain names, each with the Finder type the MPW tool looks at.
    Returns [(link address, staged name)]."""
    os.makedirs(LNK, exist_ok=True)
    libs = []
    for i, lib in enumerate(lk["libs"]):
        src, dst = p(lib["file"]), "lib%d.lib" % i
        if not os.path.exists(src):
            sys.exit(f"library missing: {lib['file']} (decomp.toml [link] says where it comes from)")
        shutil.copyfile(src, os.path.join(LNK, dst))
        open(os.path.join(LNK, dst + ".finf"), "wb").write(MPLF)
        libs.append((lib["at"], dst))
    for lib in lk["stub_libs"]:
        src = os.path.join(p(lk["stub_dir"]), lib)
        if not os.path.exists(src):
            sys.exit(f"stub library missing: {lk['stub_dir']}/{lib} (decomp.toml [link] says where it comes from)")
        shutil.copyfile(src, os.path.join(LNK, lib))
        open(os.path.join(LNK, lib + ".finf"), "wb").write(STUB)
    return libs


def link(lk, inputs):
    """MWLinkPPC 1.7 under tools/mpwhost/mwlink68k.py (cwemu's StdCLib/Toolbox shim plus the Resource Manager
    subset: it writes the cfrg) in LNK; returns (text, path of the PEF or None)."""
    libs = []
    for lib in lk["stub_libs"]:
        if lib in lk["weak_libs"]:
            libs.append("-wi")
        libs.append(lib)
    host = os.path.join(TOOLS, "mpwhost", "mwlink68k.py")
    r = subprocess.run([sys.executable, "-I", host, p(lk["linker"]), LNK, "--", "-xm", "a", "-stacksize",
                        str(lk["stacksize"]), "-name", lk["fragname"], "-map", "map.txt", "-o", "EV", *inputs, *libs],
                       capture_output=True)
    text = (r.stdout + r.stderr).decode("mac_roman").replace("\r", "\n")
    mp = os.path.join(LNK, "map.txt")
    if os.path.exists(mp):      # the MPW tool writes Mac text: CR line ends, Mac Roman
        t = open(mp, "rb").read().decode("mac_roman").replace("\r", "\n")
        open(mp, "w", encoding="latin-1", errors="replace", newline="\n").write(t)
    out = os.path.join(LNK, "EV")
    ok = os.path.exists(out) and os.path.getsize(out) > 0 and "Linker Error" not in text
    return text, (out if ok else None)


def code_map(path):
    syms = {}
    for line in open(path, encoding="latin-1"):
        m = re.match(r"^([0-9A-F]{6})\tPR\s+\.?(\S+?)\s*(?:\s+file\s*=.*)?$", line.rstrip("\n"))
        if m:
            syms.setdefault(m.group(2), int(m.group(1), 16))
    return syms


def report(cfg, ours):
    tgt = open(p(cfg["target"]["data_fork"]), "rb").read()
    print(f"\nsize: ours {len(ours)}, target {len(tgt)}")
    first = next((i for i, (a, b) in enumerate(zip(ours, tgt)) if a != b), None)
    if first is None:
        print("first differing offset: none" + (" (the data fork is identical)" if len(ours) == len(tgt) else ", sizes differ"))
        return
    print(f"first differing offset: {first} (0x{first:X})")
    # section 0 of the PEF container is the code: its packed size and container offset, from its section header
    code_len, code_off = struct.unpack(">II", tgt[40 + 16:40 + 24])
    if code_off <= first < code_off + code_len:
        rel = first - code_off
        at = [(o, n) for n, o in code_map(os.path.join(LNK, "map.txt")).items() if o <= rel]
        if at:
            o, n = max(at)
            print(f"  in code at 0x{cfg['ppc']['code_base'] + rel:08X}: {n} +0x{rel - o:X}")


def main():
    cfg = cwppc.load_config()
    lk = cfg["link"]
    shutil.rmtree(LNK, ignore_errors=True)
    print("compiling sources")
    comp = compile_sources(cfg, source_files(cfg["source"]["roots"]))
    libs = stage_libs(lk)
    # link order = address order: the objects by first FUNCTION marker, each library at its [link] address
    order = []
    for addr, obj in comp:
        nm = os.path.basename(obj)
        shutil.copyfile(obj, os.path.join(LNK, nm))
        open(os.path.join(LNK, nm + ".finf"), "wb").write(MPLF)
        order.append((addr, nm))
    text, out = link(lk, [nm for _, nm in sorted(order + libs)])
    undefined = UNDEF.findall(text)
    if out is None or undefined:
        print(text[-3000:])
        sys.exit("link failed" + (f": {len(undefined)} undefined symbols" if undefined else ""))
    fork = bytearray(open(out, "rb").read())
    fork[16:20] = struct.pack(">I", lk["stamp"])
    open(PEF_OUT, "wb").write(fork)
    report(cfg, bytes(fork))
    print(f"\nwrote {PEF_OUT}")


if __name__ == "__main__":
    main()
