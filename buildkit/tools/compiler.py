"""The compile step: a unit of the program to an object, for the PowerPC (table [ppc] of decomp.toml) or the 68k ([m68k]).

A table says with what the game's own units are compiled, its parts.<unit> with what a library that was built apart. A
library's file says that itself for the PowerPC: `// COMPILER: <id>`, of [ppc.compilers], and `// COMPILE: <flags>`.

  compiler   the tool, without the ending of its two forks (.data, .rsrc): MWCPPC or MWC68K, a tool of MPW, or MW_C_C++_...,
             a plugin of the CodeWarrior IDE, whose settings are [panels]; the part's own `panels` go over them
  flags      its options
  headers    a row of [headers]: the system's folders, searched after the project's own
  prefix     a header put before each unit of the game

The tools take names without regard to case and read Mac text, so they run in build/<table>/ on copies: the project's
sound.h is evsound.h there, or <Sound.h> would find it. The object lies there too.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

import version

J = os.path.join
TOOLS = os.path.dirname(os.path.abspath(__file__))
PROJECT = ("sources/game", "sources/include")


class Failed(Exception):
    pass


def units(cfg, table):
    """the units of the program: those of the link"""
    if table == "ppc":
        names = cfg["link"]["order"]
    else:
        names = [n for _, group in cfg["link68"]["segments"] for n in group]
    return [n for n in names if not n.startswith("lib:")]


def inputs(cfg):
    """the files and folders of toolchain/ and game/ that a version is built with"""
    out = [cfg["target"]["data_fork"], cfg["target"]["resource_fork"], cfg["ldef"]["compiler"], cfg["ldef"]["headers"]]
    out += [r["file"] for r in cfg["resources"].values() if r]
    for table, link in ("ppc", cfg["link"]), ("m68k", cfg["link68"]):
        for u in units(cfg, table):
            o = options(cfg, table, u)
            out += [o["compiler"], *cfg["headers"][o["headers"]]]
        out += [link["linker"], *([link["stationery"]] if "stationery" in link else [])]
        out += [link["stub_dir"] + "/" + n for n in link.get("stub_libs", [])]
        for n in libraries(link):
            spec = link["lib_" + n]
            out += [spec] if isinstance(spec, str) else [spec["file"], spec["newer"]]
    return sorted({n for n in out if not n.startswith("sources")})


def libraries(link):
    names = link["order"] if "order" in link else [n for _, group in link["segments"] for n in group]
    return [n[4:] for n in names if n.startswith("lib:")]


def path(unit):
    return J(version.ROOT, "sources", "game", unit + ".c")


def options(cfg, table, unit):
    if unit.startswith("dummy"):
        return cfg[table]
    t = cfg[table]
    part = dict(t.get("parts", {}).get(unit, {}))
    if table == "ppc":
        with open(path(unit), encoding="mac_roman") as f:
            head = f.read(1000)
        marks = {k: m[1] for k in ("COMPILER", "COMPILE") if (m := re.search(r"^// %s: *(.*)$" % k, head, re.M))}
        if marks:
            by = t["compilers"][part.get("id", marks["COMPILER"])]
            part = {**by, "flags": " ".join((part.get("flags", marks["COMPILE"]), by["flags"]))}
    if not part:
        return t
    return {**{k: t.get(k) for k in ("compiler", "flags", "headers")}, **part}


def mac_text(text):
    return text.replace(b"\r\n", b"\r").replace(b"\n", b"\r").replace(b'"sound.h"', b'"evsound.h"')


def staged(folder):
    """the name of FOLDER's copy"""
    return "h" + hashlib.md5(folder.encode()).hexdigest()[:8]


def stage(folder, work):
    """a copy of FOLDER's headers in WORK"""
    ours = folder.startswith("sources")
    src, dst = version.path(folder), J(work, staged(folder))
    shutil.rmtree(dst, ignore_errors=True)
    os.makedirs(dst)
    for f in os.listdir(src):
        if os.path.splitext(f)[1] in ("", ".h") and os.path.isfile(J(src, f)):
            with open(J(src, f), "rb") as fh:
                text = fh.read()
            with open(J(dst, "evsound.h" if ours and f == "sound.h" else f), "wb") as fh:
                fh.write(mac_text(text) if ours else text)


def compile_unit(cfg, table, unit):
    """returns the object"""
    o = options(cfg, table, unit)
    work = J(version.BUILD, table)
    ours, system = ([staged(d) for d in folders] for folders in (PROJECT, cfg["headers"][o["headers"]]))
    text = version.source(unit)
    if o.get("prefix"):
        text = b'#include "%s"\n' % o["prefix"].encode() + text
    with open(J(work, unit + ".c"), "wb") as f:
        f.write(mac_text(text))
    obj = J(work, unit + ".o")
    if os.path.exists(obj):
        os.remove(obj)
    tool, env = version.path(o["compiler"]), dict(os.environ)
    if os.path.basename(tool).startswith("MWC"):
        env["MPW_MWCIncludes"] = ",".join(system)
        cmd = [J(TOOLS, "mpwhost", "cwemu.py"), tool + ".data", "--", *o["flags"].split(),
               *[a for d in ours + system for a in ("-i", d)], unit + ".c", "-o", unit + ".o"]
    else:
        cmd = [J(TOOLS, "machost", "mwppc3.py"), "--plugin", tool, *o["flags"].split(), "--sysdirs", ";".join(system),
               *[a for n, h in version.panels({**cfg["panels"], **o.get("panels", {})}).items() for a in ("--panel", "%s=%s" % (n, h))],
               *[a for d in ours for a in ("-i", d)], "-o", unit + ".o", unit + ".c"]
    r = subprocess.run([sys.executable, "-I", *cmd], capture_output=True, cwd=work, env=env)
    if r.returncode or not os.path.exists(obj) or not os.path.getsize(obj):
        said = (r.stdout + r.stderr).decode("mac_roman").replace("\r", "\n")
        errors = re.findall(r"### \w+ Compiler Error:.*?(?=\n#--)", said, re.S)
        raise Failed("%s: not compiled\n%s" % (unit, "\n".join(errors)[:2000] or said[-2000:]))
    return obj


def build(cfg, table, names, jobs):
    """compile the units NAMES, JOBS at a time"""
    def one(unit):
        t = time.time()
        try:
            compile_unit(cfg, table, unit)
        except Failed as e:
            return unit, e, 0
        return unit, None, time.time() - t

    for d in {d for u in names for d in (*PROJECT, *cfg["headers"][options(cfg, table, u)["headers"]])}:
        stage(d, J(version.BUILD, table))
    failed = []
    with ThreadPoolExecutor(jobs) as pool:
        for unit, error, t in pool.map(one, names):
            print("  %-4s  %-18s %s" % (table, unit, "FAILED" if error else "%4.0f s" % t), flush=True)
            failed += [error] if error else []
    if failed:
        sys.exit("\n".join(map(str, failed)))
