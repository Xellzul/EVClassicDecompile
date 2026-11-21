"""The PowerPC compile step: one source file to a CodeWarrior object with the period MPW compiler.

buildkit/decomp.toml [build] names the compiler and flags; a file's `// COMPILE:` line (first 30 lines) replaces the
flags and its `// COMPILER: <id>` (an id of [build.compilers]) the compiler of a separately built part (a library).
A function is marked by `// FUNCTION: EV 0x1000xxxx` directly above its definition.

compile_object() writes build/<stem>.o.
"""
from __future__ import annotations

import os
import re
import sys
import tomllib

KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))     # buildkit/
ROOT = os.path.dirname(KIT)                                            # the repository: sources/, toolchain/, game/
TOOLS = os.path.join(KIT, "tools")

MARKER = re.compile(r"^\s*//\s*FUNCTION:\s*EV\s+(0x[0-9A-Fa-f]+)")
COMPILE = re.compile(r"^\s*//\s*COMPILE:\s*(.*)$")
COMPILER = re.compile(r"^\s*//\s*COMPILER:\s*(\S+)")
DEFN = re.compile(r"([A-Za-z_]\w*)\s*\(")


def load_config() -> dict:
    """buildkit/decomp.toml"""
    with open(os.path.join(KIT, "decomp.toml"), "rb") as fh:
        return tomllib.load(fh)


def read_source(path: str) -> tuple[list[str] | None, list[tuple[int, str]]]:
    """The file's `// COMPILE:` flags (or None) and its [(marker address, function name)]."""
    lines = open(path, encoding="mac-roman", errors="replace").read().splitlines()
    flags = None
    for line in lines[:30]:
        m = COMPILE.match(line)
        if m:
            flags = m.group(1).split()
            break
    funcs = []
    for i, line in enumerate(lines):
        m = MARKER.match(line)
        if not m:
            continue
        for nxt in lines[i + 1:i + 6]:
            if nxt.strip().startswith("//") or not nxt.strip():
                continue
            d = DEFN.findall(nxt)
            if d:
                funcs.append((int(m.group(1), 16), d[0] if d[0] not in ("static", "pascal") else d[1]))
            break
    return flags, funcs


def file_compiler(path: str) -> str | None:
    """The file's `// COMPILER:` id, or None for the project compiler."""
    lines = open(path, encoding="mac-roman", errors="replace").read().splitlines()
    for line in lines[:30]:
        m = COMPILER.match(line)
        if m:
            return m.group(1)
    return None


def compile_object(cfg: dict, src: str, flags: list[str], compiler: str) -> str:
    """Compile SRC to build/<stem>.o; returns the object."""
    build = os.path.join(ROOT, "build")
    os.makedirs(build, exist_ok=True)
    stem = os.path.splitext(os.path.basename(src))[0]
    obj = os.path.join(build, stem + ".o")
    comp = cfg["build"]["compilers"][compiler]
    if not comp.startswith("mpw:"):
        sys.exit(f"{compiler}: not an MPW tool (mpw:<dir>)")
    # Project headers are user paths (searched by #include "..."); toolchain headers are system paths, so
    # <Resources.h> can never resolve to a project file.
    user, system = [os.path.dirname(os.path.abspath(src))], []
    for p in cfg["build"].get("includes", []):
        (user if p.startswith("sources") else system).append(os.path.join(ROOT, p))
    if os.path.exists(obj):
        os.remove(obj)
    sys.path.insert(0, os.path.join(TOOLS, "mpwhost"))
    import mpwhost
    # the target's period header set, unless the file is a separately built library part with its own
    # `// COMPILER:`: then its [build.parts.<stem>] includes, or else that compiler's own CIncludes and the cw8 shim
    own = cfg["build"].get("mpw_system_includes", False) and file_compiler(src) is None
    shim = None if own else os.path.join(ROOT, "sources", "include", "cw8")
    part = cfg["build"].get("parts", {}).get(stem, {})
    if part.get("includes"):
        system, own = [os.path.join(ROOT, d) for d in part["includes"]], True
        shim = os.path.join(ROOT, "sources", "include", "cw8") if part.get("shim") else None
    ok, text = mpwhost.compile(os.path.join(ROOT, comp[4:]), src, obj,
                               [u for u in user if os.path.normpath(u).startswith(os.path.join(ROOT, "sources"))],
                               list(flags), shim, ROOT, system if own else None)
    out = (text or "").strip()
    if not ok or not os.path.exists(obj):
        sys.exit(f"COMPILE FAILED ({compiler} {' '.join(flags)} {src})\n{out}")
    if out:
        print(out)
    return obj

