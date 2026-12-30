#!/usr/bin/env python3
"""Build the game from this repository's sources, and compare each version with the original.

    python3 buildkit/build.py [TARGET ...] [-j N]       every version whose downloads are there, or those named

A version's files go to buildkit/out/TARGET/: the data fork (the PowerPC program), .rsrc/ the resource fork (the 68k program) and
.finf/ the Finder info. Each gets a line

    RESULT TARGET IDENTICAL|DIFFERENT|FAILED SHA-256 PART

and the exit code is 0 when every line says IDENTICAL.
"""
import argparse
import hashlib
import shutil
import subprocess
import sys
import time
from pathlib import Path

KIT = Path(__file__).resolve().parent
sys.path.insert(0, str(KIT / "tools"))
import compiler  # noqa: E402
import version  # noqa: E402

NAME = version.TABLES["target"]["macro"].split("_")[0].lower() + "%s"
# part, the tool that makes it, its place in out/, what the tool wrote, its pin in decomp.toml [target]
PARTS = [("data fork, PowerPC", "link.py", "", ".pef", "data_fork_sha256"),
         ("resource fork, 68k", "link68.py", ".rsrc", ".rsrc", "resource_fork_sha256"),
         ("Finder info", None, ".finf", ".finf", "finder_info_sha256")]


def absent(cfg):
    """what the version is built with and the kit has not got"""
    names = compiler.inputs(cfg)
    return [n for n in names if not any(Path(version.path(n + end)).exists() for end in ("", ".data"))]


def build(number, jobs):
    """returns whether every part is the original's"""
    cfg, target = version.config(number), NAME % number
    app = Path(cfg["target"]["data_fork"]).name
    made = version.build_folder(number)
    out = KIT / "out" / target
    shutil.rmtree(out, ignore_errors=True)
    good, failed = True, False
    for part, tool, folder, end, pin in PARTS:
        if tool:
            r = subprocess.run([sys.executable, "-u", KIT / "tools" / tool, "--version", number, "-j", str(jobs)])
            failed = r.returncode != 0
        sha = "-"
        if not failed:
            (out / folder).mkdir(parents=True, exist_ok=True)
            data = Path(made, app + end).read_bytes()
            (out / folder / app).write_bytes(data)
            sha = hashlib.sha256(data).hexdigest()
        verdict = "FAILED" if failed else "IDENTICAL" if sha == cfg["target"][pin] else "DIFFERENT"
        good &= verdict == "IDENTICAL"
        print("RESULT %s %s %s %s" % (target, verdict, sha, part), flush=True)
    return good


def main():
    names = {NAME % n: n for n in version.VERSIONS}
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("targets", nargs="*", metavar="TARGET", help=", ".join(names))
    ap.add_argument("-j", type=int, default=4, metavar="N", help="compile N units at a time")
    a = ap.parse_args()
    good, bad, left = [], [], []
    for t in a.targets or names:
        if t not in names:
            ap.error("no target %s: %s" % (t, ", ".join(names)))
        t0 = time.time()
        gone = absent(version.config(names[t]))
        if gone:
            left.append(t)
            print("%s: not here: %s" % (t, ", ".join(gone)))
            continue
        print("== %s" % t, flush=True)
        (good if build(names[t], a.j) else bad).append(t)
        print("   %.0f s" % (time.time() - t0), flush=True)
    print("identical: %s%s%s" % (" ".join(good) or "none", "; NOT identical: " + " ".join(bad) if bad else "",
                                 "; not built, without their downloads: " + " ".join(left) if left else ""))
    return 0 if good and not bad and not (left and a.targets) else 1


if __name__ == "__main__":
    sys.exit(main())
