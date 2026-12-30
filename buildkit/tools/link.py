"""The PowerPC program: compile its units, link them, compare with the original.

    python buildkit/tools/link.py [--version N] [-j N]

decomp.toml [link] is the project: `order`, the units and libraries as they follow in the program, the import libraries, and
what no tool of ours writes. The output is build/<application>.pef; the linker's map, its messages and its resource fork,
which forkbuild.py reads, are in build/link/.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys

import compiler
import version

J = os.path.join


def lib_members(d):
    """{name: (its 20 byte record, its object)} of a PowerPC library, in its order"""
    out = {}
    for k in range(struct.unpack_from(">I", d, 24)[0]):
        _date, name, _path, at, size = struct.unpack_from(">5I", d, 28 + 20 * k)
        out[d[name:d.index(b"\0", name)].decode("mac_roman")] = 28 + 20 * k, d[at:at + size]
    return out


def library(spec):
    """the bytes of a library: a file, or one with some of its objects taken from another file"""
    def read(name):
        with open(version.path(name), "rb") as f:
            return f.read()
    if isinstance(spec, str):
        return read(spec)
    d = bytearray(read(spec["file"]))
    ours, other = lib_members(bytes(d)), lib_members(read(spec["newer"]))
    for name in spec["objects"]:
        obj = other[name][1]
        d += bytes(-len(d) % 4)
        struct.pack_into(">2I", d, ours[name][0] + 12, len(d), len(obj))
        d += obj
    return bytes(d)


def link(cfg, objects, work):
    """returns the linker's output, a PEF"""
    lk, module = cfg["link"], cfg["target"]["module"]
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)

    def stage(name, data, kind):
        """an input, with the Finder's type and creator that the linker looks at"""
        if not data:
            sys.exit("an input of the link is empty: " + name)
        with open(J(work, name), "wb") as f, open(J(work, name + ".finf"), "wb") as g:
            f.write(data)
            g.write(kind)
        return name

    inputs = []
    for n in lk["order"]:
        if n.startswith("lib:"):
            inputs.append(stage(n[4:] + ".lib", library(lk["lib_" + n[4:]]), b"MPLFCWIE"))
        else:
            with open(J(objects, n + ".o"), "rb") as f:
                inputs.append(stage(n + ".o", f.read(), b"MPLFCWIE"))
    for n in lk["stub_libs"]:
        inputs += ["-wi"] * (n in lk["weak_libs"]) + [stage(n, library(lk["stub_dir"] + "/" + n), b"stubMPS ")]
    r = subprocess.run([sys.executable, "-I", J(version.TOOLS, "mpwhost", "mwlink68k.py"), version.path(lk["linker"]) + ".data",
                        work, "--", "-xm", "a", "-stacksize", str(lk["stacksize"]), "-name", lk["fragname"], "-map", "map.txt",
                        "-o", module, *inputs], capture_output=True)
    said = (r.stdout + r.stderr).decode("mac_roman").replace("\r", "\n")
    out = J(work, module)
    if "undefined" in said or "Linker Error" in said or not os.path.exists(out) or not os.path.getsize(out):
        sys.exit("NOT LINKED\n" + said[-4000:])
    with open(out, "rb") as f:
        return f.read()


def sections(d):
    """[(name, bytes)] of a PEF"""
    out = []
    for k in range(struct.unpack_from(">H", d, 32)[0]):
        size, at, kind = struct.unpack_from(">2IB", d, 40 + 28 * k + 16)
        out.append(({0: "code", 4: "loader"}.get(kind, "data, packed"), bytes(d[at:at + size])))
    return out


def functions(work):
    """[(offset, name)] of the program's code, from the linker's map"""
    with open(J(work, "map.txt"), encoding="mac_roman", newline="") as f:
        return sorted((int(m[1], 16), m[2]) for m in re.finditer(r"([0-9A-F]{6})\tPR\s+\.?(\S+)", f.read()))


def differences(ours, theirs, names):
    """where OURS is not THEIRS: the functions [(offset, name)] that hold the differing bytes; after another size only the first"""
    at = [i for i in range(min(len(ours), len(theirs))) if ours[i] != theirs[i]]
    if len(ours) != len(theirs):
        at = at[:1] or [min(len(ours), len(theirs))]
    out = []
    for i in at:
        n = next((n for a, n in reversed(names) if a <= i), "+0x%X" % i)
        if n not in out:
            out.append(n)
    return out


def report(what, ours, theirs, names=()):
    bad = [] if ours == theirs else differences(ours, theirs, names)
    if bad:
        print("  %s: %d bytes, the original has %d; different: %s%s" % (what, len(ours), len(theirs), ", ".join(bad[:12]),
                                                                        " and %d more" % (len(bad) - 12) if len(bad) > 12 else ""))
    return not bad


def program(cfg):
    """link the objects, write the program, compare it with the original"""
    original = version.path(cfg["target"]["data_fork"])
    out = J(version.BUILD, os.path.basename(original) + ".pef")
    if os.path.exists(out):
        os.remove(out)
    work = J(version.BUILD, "link")
    fork = bytearray(link(cfg, J(version.BUILD, "ppc"), work))
    for at, data in cfg["link"]["unwritten"]:
        fork[at:at + len(data) // 2] = bytes.fromhex(data)
    with open(out, "wb") as f:
        f.write(fork)

    with open(original, "rb") as f:
        theirs = f.read()
    same = report("the whole file", bytes(fork), theirs)
    for (name, x), (_, y) in zip(sections(fork), sections(theirs)):
        report(name, x, y, functions(work) if name == "code" else ())
    print("%s: %d bytes, %s" % (out, len(fork), "the original's" if same else "DIFFERENT"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-j", type=int, default=4, metavar="N", help="compile N units at a time")
    a = ap.parse_args()
    cfg = version.config()
    compiler.build(cfg, "ppc", compiler.units(cfg, "ppc"), a.j)
    program(cfg)


if __name__ == "__main__":
    main()
