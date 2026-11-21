"""The 68k compile step: one source file to a CodeWarrior 68k object with a period MPW MWC68K, run under Unicorn by
tools/mpwhost/cwemu.py. buildkit/decomp.toml [m68k] names the game compiler and flags; [m68k.parts] the separately built
library parts, each with its compiler, flags and system header set (`includes`). The module state (PART) is set by
the caller, tools/link68.py, per file.
"""
import os
import shutil
import subprocess
import sys
import tomllib

J = os.path.join
KIT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))     # buildkit/
ROOT = os.path.dirname(KIT)                                            # the repository
TOOLS = J(KIT, "tools")
SCR = J(ROOT, "build", "68k")
BUILD = J(SCR, "b")
INCDIR = J(ROOT, "sources", "include")
CLASSIC = None      # buildkit/decomp.toml [target] with [m68k], [link68] and [build] includes, once config() ran
PART = {}           # the [m68k] parts entry of the file being compiled, if it is a library part


def config():
    """buildkit/decomp.toml: [target] with [m68k], [link68] and [build]'s header set beside it."""
    global CLASSIC
    t = tomllib.load(open(J(KIT, "decomp.toml"), "rb"))
    CLASSIC = {**t["target"], "m68k": t["m68k"], "link68": t["link68"], "includes": t["build"]["includes"]}
    return CLASSIC


def mpw68_compile(src, flags, compdir):
    """An old CodeWarrior MPW MWC68K (a PPC-native MPW tool, <dir>/MWC68K.data + .rsrc) under tools/mpwhost/cwemu.py.
    System headers: the part's `includes`, else [build]'s period header set (not the tool's own CIncludes). One work
    directory per (compiler, stem) under the scratch root, CR line endings, project sound.h renamed (it would shadow
    <Sound.h>)."""
    sys.path.insert(0, J(TOOLS, "mpwhost"))
    import mpwhost
    import hashlib
    ver = os.path.basename(os.path.normpath(compdir))
    stem = os.path.splitext(os.path.basename(src))[0]
    w = J(SCR, "mpw", ver, stem.replace(" ", "_"))
    system = ([J(ROOT, *d.split("/")) for d in PART["includes"]] if PART.get("includes") else
              [J(ROOT, *d.split("/")) for d in CLASSIC["includes"] if not d.startswith("sources")])
    os.makedirs(BUILD, exist_ok=True)
    obj = J(BUILD, stem + ".o")
    if os.path.exists(obj):
        os.remove(obj)
    si = ["s%d_%s" % (i, hashlib.md5(os.path.normcase(os.path.abspath(d)).encode()).hexdigest()[:8])
          for i, d in enumerate(system)]
    for d, s in zip(system, si):
        mpwhost.sync(d, J(w, s), False)
    ui = []
    for i, u in enumerate((os.path.dirname(os.path.abspath(src)), INCDIR)):
        mpwhost.sync(u, J(w, "u%d" % i), True)
        ui.append("u%d" % i)
    open(J(w, os.path.basename(src)), "wb").write(mpwhost.cr(open(src, "rb").read()).replace(b'"sound.h"', b'"evsound.h"'))
    o = J(w, "o.o")
    if os.path.exists(o):
        os.remove(o)
    env = dict(os.environ, MPW_MWCIncludes=",".join(si))
    cmd = [sys.executable, "-I", J(TOOLS, "mpwhost", "cwemu.py"), J(compdir, "MWC68K.data"), "--", *flags,
           *[a for u in ui + si for a in ("-i", u)], os.path.basename(src), "-o", "o.o"]
    try:
        r = subprocess.run(cmd, capture_output=True, cwd=w, env=env, timeout=900)
        msg = (r.stdout + r.stderr).decode("mac_roman").replace("\r", "\n")
    except subprocess.TimeoutExpired as e:
        msg = "mpw68: compile timed out after %ss" % e.timeout
    if not os.path.exists(o):
        sys.exit("COMPILE FAILED\n" + msg[-3000:])
    shutil.copy(o, obj)
    return obj

