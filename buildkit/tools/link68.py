"""The 68k program and the application's resource fork: compile its units, link them, put the fork together.

    python buildkit/tools/link68.py [--version N] [-j N]

decomp.toml [link68] is the project: `segments`, each with its units and libraries, and the settings of the linker, a
plugin of the CodeWarrior IDE, which `host` in machost/ runs, or MWLink68K, a tool of MPW. The outputs are build/<application>.rsrc and .finf, by forkbuild.py; the linker's own are in
build/link68/.
"""
import argparse
import json
import os
import re
import shutil
import subprocess
import sys

import compiler
import forkbuild
import ldef
import rsrc
import version
from link import library, report

J = os.path.join
WORK = J(version.BUILD, "link68")


def settings(cfg, c, module):
    """{panel: its bytes in hexadecimal}: those of the disc's own project for the 68k, if [link68] names one, then [panels]"""
    out = {}
    if "stationery" in c:
        for r in rsrc.load(version.path(c["stationery"])).resources:
            if r.type == "pref" and r.name in ("68K Project", "CFM68K", "68K CodeGen", "68K Linker"):
                out[r.name] = r.data.hex()
        name = module.encode()
        out["68K Project"] = out["68K Project"][:8] + (bytes([len(name)]) + name).ljust(64, b"\0").hex() + out["68K Project"][136:]
    return {**out, **version.panels(cfg["panels"])}


def link(cfg):
    """returns the linker's output, a resource fork"""
    c, module = cfg["link68"], cfg["target"]["module"]
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)

    def stage(name, data):
        with open(J(WORK, name), "wb") as f:
            f.write(data)
        return name

    files = []
    for k, (_, group) in enumerate(c["segments"]):
        for n in group:
            if n.startswith("lib:"):
                spec, name = c["lib_" + n[4:]], n[4:] + ".lib"
                data = library(spec)
            else:
                spec, name = "", n + ".o"
                with open(J(version.BUILD, "m68k", name), "rb") as f:
                    data = f.read()
            if not data:
                sys.exit("an input of the link is empty: " + name)
            if spec.endswith(".rsrc"):
                stage(name + ".rsrc", data)
                stage(name + ".finf", b"MMLBMWPS")
                data = b""
            files.append([stage(name, data), k + 1, n.startswith("lib:") or n in c["libraries"]])
    if not os.path.basename(c["linker"]).startswith("MWLink"):
        with open(J(WORK, "project.json"), "w") as f:
            json.dump({"out": module, "segments": [[n, 0x28] for n, _ in c["segments"]], "files": files,
                       "panels": settings(cfg, c, module)}, f)
        cmd = [J("machost", c["host"]), version.path(c["linker"]), WORK, J(WORK, "project.json")]
    else:
        cmd = [J("mpwhost", "mwlink68k.py"), version.path(c["linker"]) + ".data", WORK, "--", "-xm", "a", "-intsize", "2",
               "-model", "far", "-IDEseg", *[a for k, (n, _) in enumerate(c["segments"])
                                             for a in ("-sb", n, *[f[0] for f in files if f[1] == k + 1])],
               "-map", module + ".MAP", "-o", module]
    r = subprocess.run([sys.executable, "-I", J(version.TOOLS, cmd[0]), *cmd[1:]], capture_output=True)
    said = (r.stdout + r.stderr).decode("mac_roman").replace("\r", "\n")
    out = J(WORK, module + ".rsrc")
    if r.returncode or "undefined" in said or "Linker Error" in said or not os.path.exists(out):
        sys.exit("NOT LINKED\n" + said[-4000:])
    return out


def functions(module):
    """{segment: [(offset, name)]} from the linker's map"""
    out, seg = {}, None
    with open(J(WORK, module + ".MAP"), encoding="mac_roman") as f:
        for line in f:
            if m := re.match(r"Segment: +(\d+)", line):
                seg = out.setdefault(int(m[1]), [])
            if m := re.match(r'Code: (\w+) +\d+ bytes +"([^"]*)"', line):
                seg.append((int(m[1], 16), m[2]))
            if m := re.match(r'Segment ".*rsrcid=(\d+)', line):        # MPW's
                seg = out.setdefault(int(m[1]), [])
            if (m := re.match(r"\t(\w+) +\$([0-9A-F]+)  size=", line)) and seg is not None:
                seg.append((int(m[2], 16), m[1]))
    return {k: sorted(v) for k, v in out.items()}


def program(cfg):
    """link the objects, put the fork together, compare it with the original"""
    fork = link(cfg)
    ldef.build()
    original = version.path(cfg["target"]["resource_fork"])
    out = J(version.BUILD, forkbuild.APPLICATION + ".rsrc")
    sha = forkbuild.assemble(fork, original, out)

    ours, theirs = ({(r.type, r.id): r.data for r in rsrc.load(f).resources} for f in (out, original))
    names = functions(cfg["target"]["module"])
    for k in theirs:
        report("%s %d" % k, ours[k], theirs[k], names.get(k[1], ()) if k[0] == "CODE" else ())
    print("%s: %d bytes, %s" % (out, os.path.getsize(out),
                                "the original's" if sha == cfg["target"]["resource_fork_sha256"] else "DIFFERENT"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-j", type=int, default=4, metavar="N", help="compile N units at a time")
    a = ap.parse_args()
    cfg = version.config()
    compiler.build(cfg, "m68k", compiler.units(cfg, "m68k"), a.j)
    program(cfg)


if __name__ == "__main__":
    main()
