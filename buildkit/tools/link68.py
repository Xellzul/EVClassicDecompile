"""Build Escape Velocity 1.0.5's 68k half end to end and compare it with the target (the 68k twin of link.py).

    python buildkit/tools/link68.py

1. compile every sources/game/*.c for 68k (cw68k.py): the game files with [m68k]'s compiler and default_flags, each
   library part ([m68k] parts) with its own compiler, flags and headers; objects land in build/68k/obj;
2. link with the CW11 Gold CD's IDE plugin "MacOS 68K Linker" under buildkit/tools/machost (the project is [link68]
   ide_segments; its panels from the CD's "Basic Toolbox 68k" stationery);
3. take CODE/DATA out of the linker's output and rebuild the user's resource fork with ours substituted
   (forkbuild.py) into build/Escape Velocity.rsrc;
4. report per CODE/DATA resource: size ours/target and the first difference.
"""
import glob
import hashlib
import json
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

TOOLS = os.path.dirname(os.path.abspath(__file__))                   # buildkit/tools
ROOT = os.path.dirname(os.path.dirname(TOOLS))                         # the repository
sys.path.insert(0, TOOLS)
import cw68k as g  # noqa: E402
import forkbuild  # noqa: E402
import rsrc  # noqa: E402

BUILD = os.path.join(ROOT, "build")
OBJ = os.path.join(g.SCR, "obj")
OUT = os.path.join(BUILD, "link68")


def p(rel):
    return os.path.join(ROOT, *rel.split("/"))


def compile_one(cl, src, dst):
    """One source to a 68k object: a library part ([m68k] parts) with its compiler, flags and header set, anything
    else with the game compiler and [m68k] default_flags."""
    stem = os.path.splitext(os.path.basename(src))[0]
    m = cl["m68k"]
    part = m.get("parts", {}).get(stem)
    g.PART = part or {}   # read at the top of mpw68_compile (the system header set)
    comp = (part or m)["compiler"]
    flags = list(part["flags"]) if part else m["default_flags"].split()
    try:
        g.mpw68_compile(src, flags, p(comp[6:]))
    except SystemExit as e:
        return stem, str(e)[-600:].replace("\n", " | ")
    finally:
        g.PART = {}
    shutil.copy(os.path.join(g.BUILD, stem + ".o"), dst)
    return stem, None


def compile_all(cl):
    os.makedirs(OBJ, exist_ok=True)
    srcs = sorted(glob.glob(p("sources/game/*.c")))
    gen = os.path.join(OUT, "gen")
    os.makedirs(gen, exist_ok=True)
    for _, objs in cl["link68"]["ide_segments"]:  # "dummyN": code the linker strips; it only keeps segment N allocated
        for o in objs:
            if o.startswith("dummy"):
                d = os.path.join(gen, o + ".c")
                open(d, "w").write("void %s(void) { }\n" % o)
                srcs.append(d)
    parts = cl["m68k"].get("parts", {})
    jobs = [(os.path.splitext(os.path.basename(s))[0] in parts, s,
             os.path.join(OBJ, os.path.splitext(os.path.basename(s))[0] + ".o")) for s in srcs]
    failed = []

    def done(r):
        if r[1]:
            print("COMPILE FAILED", r[0], r[1], flush=True)
            failed.append(r[0])
        else:
            print("compiled", r[0], flush=True)
    # the game files share one compiler and header set (g.PART empty): a few at a time; the parts one by one
    with ThreadPoolExecutor(3) as ex:
        for r in ex.map(lambda j: compile_one(cl, j[1], j[2]), [j for j in jobs if not j[0]]):
            done(r)
    for j in jobs:
        if j[0]:
            done(compile_one(cl, j[1], j[2]))
    if failed:
        sys.exit("not linking: %s failed to compile" % ", ".join(failed))


def link_ide(cl):
    """The CW11 Gold CD's IDE plugin "MacOS 68K Linker" (machost/mwlink68k17.py, on the CW Pro 3 plugin host
    mwlink68k3.py) with the project of [link68] ide_segments.  Returns the linker's resource fork."""
    c = cl["link68"]
    work = os.path.join(OUT, "w")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    libs = set(c.get("ide_libraries", []))
    files, staged = [], set()
    for k, (name, objs) in enumerate(c["ide_segments"]):
        for o in objs:
            if o.startswith("lib:"):
                src, nm, lib = p(c["lib_" + o[4:]]), o[4:] + ".lib", True
            else:
                src, nm, lib = os.path.join(OBJ, o + ".o"), o + ".o", o in libs
            if nm in staged:
                sys.exit("duplicate input name %s" % nm)
            staged.add(nm)
            shutil.copyfile(src, os.path.join(work, nm))
            files.append([nm, k + 1, lib])
    # IDE 1.7's panel layouts: the CD's "Basic Toolbox 68k" stationery project ('pref' resources by name),
    # with the output name and the panels [link68] ide17_panels gives whole
    st = {r.name: r.data for r in rsrc.load(p(c["ide17_stationery"])).resources if r.type == "pref"}
    pj = bytearray(st["68K Project"])
    pj[4:68] = b"\x02EV" + bytes(61)  # the output name, a Pascal string
    panels = {"68K Project": bytes(pj).hex(), "CFM68K": st["CFM68K"].hex(),
              "68K CodeGen": st["68K CodeGen"].hex(), "68K Linker": st["68K Linker"].hex()}
    panels.update({n: h.replace(" ", "") for n, h in c.get("ide17_panels", {}).items()})
    spec = os.path.join(OUT, "ide.json")
    json.dump({"out": "EV", "segments": [[n, 0x28] for n, _ in c["ide_segments"]], "files": files, "panels": panels},
              open(spec, "w"), indent=1)
    r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "machost", "mwlink68k17.py"), p(c["linker"]), work, spec],
                       capture_output=True, text=True, errors="replace")
    text = r.stdout + r.stderr
    open(os.path.join(OUT, "link.log"), "w", encoding="utf-8").write(text)
    fk = os.path.join(work, "EV.rsrc")
    undef = sorted(set(l.strip() for l in text.splitlines() if "undefined" in l.lower()))
    if undef:
        print("undefined (%d):" % len(undef), *undef[:60], sep="\n  ")
    if r.returncode or not os.path.exists(fk) or "Linker Error:" in text or "Usage Error:" in text:
        sys.exit("LINK FAILED\n" + text[-4000:])
    return fk


def code_data(fork):
    return {(r.type, r.id): r.data for r in rsrc.load(fork).resources if r.type in ("CODE", "DATA")}


def report(ours, tgt):
    print("\n%-10s %9s %9s  first diff" % ("resource", "ours", "target"))
    for k in sorted(set(ours) | set(tgt)):
        a, b = ours.get(k, b""), tgt.get(k, b"")
        fd = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
        if fd is None and len(a) != len(b):
            fd = min(len(a), len(b))
        print("%-10s %9d %9d  %s" % ("%s %d" % k, len(a), len(b), "none" if fd is None else "0x%X" % fd))


def main():
    cl = g.config()
    os.makedirs(OUT, exist_ok=True)
    compile_all(cl)
    ours = code_data(link_ide(cl))
    f = rsrc.load(p(cl["resource_fork"]))
    tgt = {(r.type, r.id): r.data for r in f.resources if r.type in ("CODE", "DATA")}
    # every other resource, the names and attributes and the rest of the map: the pinned fork's
    built = forkbuild.build(f, {k: v for k, v in ours.items() if k in tgt})
    out = os.path.join(BUILD, "Escape Velocity.rsrc")
    open(out, "wb").write(built)
    h = hashlib.sha256(built).hexdigest()
    print("wrote %s: %d B, sha256 %s%s" % (out, len(built), h[:16], " = target" if h == cl["resource_fork_sha256"] else ""))
    report(ours, tgt)


if __name__ == "__main__":
    main()
