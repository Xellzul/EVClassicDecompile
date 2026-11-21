"""The build root the kit's build tools run in. buildkit/tools/link.py and link68.py resolve every path from the
directory above buildkit/, so the kit gives them one on the container's own disk:

  sources/  buildkit/tools/  buildkit/decomp.toml   copied from the repository (read once, never written)
  toolchain/   a link to the image's /opt/evc/toolchain (unpack/layout.tsv lays it out as the tools expect it)
  game/        a link to the image's /opt/evc/game (your own copy)
  build/       what the tools write
"""
import shutil

from .host import REPO, BuildError, say

COPY = ["sources", "buildkit/tools", "buildkit/decomp.toml"]


def copy_repo(root):
    for rel in COPY:
        src, dst = REPO / rel, root / rel
        if not src.exists():
            raise BuildError("the repository has no %s" % rel)
        if src.is_dir():
            shutil.copytree(src, dst, ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
        else:
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)


def make(cfg, name):
    """A fresh build root for target NAME; returns its path."""
    root = cfg.path("paths", "work") / name
    if root.exists():
        shutil.rmtree(root)
    root.mkdir(parents=True)
    copy_repo(root)
    (root / "toolchain").symlink_to(cfg.path("paths", "toolchain"))
    (root / "game").symlink_to(cfg.path("paths", "game"))
    (root / "build").mkdir()
    say("  build root %s" % root)
    return root
