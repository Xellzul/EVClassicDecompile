"""The original downloads, opened the way their installers or disc images hold their files, without running any.

Each source is a set of members, each member a file with up to three forks:
  data, rsrc  its data and resource fork
  finf        its 32 bytes of Finder info (FInfo + FXInfo), where the container keeps them
A member of an HFS disc is named by its path below the volume with ':' between names (HFS names may hold '/');
a member of an extracted folder tree by its relative path with '/'.

SOURCES says how each input is opened. unpack.py copies the members layout.tsv names to their place in the toolchain
tree."""
import os
import shutil
import struct
import subprocess
import zipfile
from pathlib import Path

import macfs

WORK = Path("/var/tmp/evc-unpack")


def sh(*cmd, quiet=True, check=True):
    subprocess.run([str(c) for c in cmd], check=check, stdout=subprocess.DEVNULL if quiet else None,
                   stderr=subprocess.DEVNULL if not check else None)


def fresh(name):
    d = WORK / name
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    return d


# -- the members of a source ---------------------------------------------------------------------
class HfsSource:
    """an HFS disc image (CD, Toast, DiskCopy-less .cdr), read in place"""

    def __init__(self, image):
        self.hfs = macfs.Hfs(image)
        self.recs = {":".join(p.replace(":", "/") for p in parts): rec for parts, rec in self.hfs.files()}

    def members(self):
        return sorted(self.recs)

    def read(self, member, fork):
        rec = self.recs[member]
        if fork == "finf":
            return bytes(rec[4:20]) + bytes(rec[56:72])
        d, r = self.hfs.forks(rec)
        return d if fork == "data" else r

    def forks(self, member):
        rec = self.recs[member]
        return [f for f, n in (("data", macfs.u32(rec, 26)), ("rsrc", macfs.u32(rec, 36))) if n]


class TreeSource:
    """an extracted folder: a plain file is its data fork; `unar -k visible` keeps a Mac file's resource fork and Finder
    info in an AppleDouble file NAME.rsrc beside it"""

    def __init__(self, root, appledouble=False):
        self.root, self.ad = Path(root), appledouble
        self.files = {}
        for dp, _, fns in os.walk(self.root):
            for f in fns:
                rel = (Path(dp) / f).relative_to(self.root).as_posix()
                self.files[rel] = Path(dp) / f
        if appledouble:
            self.pairs = {m[:-5]: p for m, p in self.files.items() if m.endswith(".rsrc") and is_appledouble(p)}
            for m in self.pairs:
                self.files.pop(m + ".rsrc", None)
                self.files.setdefault(m, None)

    def members(self):
        return sorted(self.files)

    def read(self, member, fork):
        if fork == "data":
            p = self.files[member]
            return p.read_bytes() if p else b""
        ad = self.pairs.get(member) if self.ad else None
        if ad is None:
            return b""
        return appledouble_entry(ad.read_bytes(), 2 if fork == "rsrc" else 9)

    def forks(self, member):
        out = ["data"] if self.files[member] is not None else []
        if self.ad and member in self.pairs:
            b = self.pairs[member].read_bytes()
            out += [f for f, e in (("rsrc", 2), ("finf", 9)) if appledouble_entry(b, e)]
        return out


def is_appledouble(p):
    with open(p, "rb") as f:
        return f.read(4) in (b"\x00\x05\x16\x07", b"\x00\x05\x16\x00")


def appledouble_entry(b, eid):
    for i in range(struct.unpack_from(">H", b, 24)[0]):
        e, off, ln = struct.unpack_from(">III", b, 26 + 12 * i)
        if e == eid:
            return b[off:off + ln]
    return b""


# -- containers ----------------------------------------------------------------------------------
def unzip_member(zpath, suffixes, dest):
    """the one member of the zip whose name ends with one of SUFFIXES (no __MACOSX), extracted to DEST"""
    with zipfile.ZipFile(zpath) as z:
        names = [n for n in z.namelist() if n.lower().endswith(suffixes) and "__MACOSX" not in n]
        if len(names) != 1:
            raise ValueError("%s: expected one %s member, found %s" % (zpath, suffixes, names))
        out = dest / Path(names[0]).name
        with z.open(names[0]) as s, open(out, "wb") as d:
            shutil.copyfileobj(s, d, 1 << 22)
    return out


def unar(src, dest, check=True):
    """StuffIt, Compact Pro, BinHex, MacBinary: forks and Finder info kept in NAME.rsrc (AppleDouble)"""
    sh("unar", "-q", "-f", "-k", "visible", "-o", dest, src, check=check)


def unar_all(src, dest):
    """unar, then unar again on what it gave while that is another Mac archive (a .cpt or .sit inside a BinHex)"""
    unar(src, dest)
    for _ in range(3):
        nested = [p for p in dest.rglob("*") if p.is_file() and p.suffix.lower() in (".sit", ".cpt", ".sea", ".hqx", ".bin")
                  and not p.name.endswith(".rsrc")]
        if not nested:
            break
        for p in nested:
            sub = p.with_name(p.name + "_x")
            sub.mkdir()
            unar(p, sub)
            p.unlink()
            r = p.with_name(p.name + ".rsrc")
            if r.exists():
                r.unlink()


# -- the inputs ----------------------------------------------------------------------------------
def open_hfs_zip(path, w, wanted=None):
    return HfsSource(unzip_member(path, (".iso", ".cdr", ".toast", ".img"), w))


def open_mac_archive(path, w, wanted=None):
    unar_all(path, w)
    return TreeSource(w, appledouble=True)


# key: (file name in input-files/, SHA-256 of the original, opener)
SOURCES = {
    "cw7": ("CW7_Gold_Tools.iso_.zip", "10a227e08081805f0f548997c912f187bf79855706d3ff5070f7ec18c62f0258", open_hfs_zip),
    "cw11": ("CW11_Gold_Tools.iso_.zip", "77abc2f994afa30f40eec3548b8ed9fa41a948aec20e3f5e9fecfbbe9ff266c1", open_hfs_zip),
    "sat238": ("sprite-anim-toolkit-238.hqx", "3d9cdb4f5da21979e0cfcea1644324ddbb0560f6a14bdf021a5decf83a441046", open_mac_archive),
}


def open_source(key, inputs, wanted=None):
    """the source KEY of the inputs folder; WANTED: the members needed (None: all), so a big tree is not extracted whole"""
    name, _sha, opener = SOURCES[key]
    return opener(Path(inputs) / name, fresh(key), wanted)
