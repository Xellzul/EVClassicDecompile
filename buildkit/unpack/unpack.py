#!/usr/bin/env python3
"""Take what the builds read out of the downloads, without running any of them.

    unpack.py INPUTS DEST

INPUTS has the downloads and SHA256SUMS (input-files/); DEST gets toolchain/ and game/. layout.tsv lists it. A line
`[FILE] how` begins a download: `how` is the steps to its contents.

  zip         the largest file in it
  unar        StuffIt, Compact Pro, BinHex or MacBinary: the files in it; the largest, if a step follows
  disc        an HFS volume: its files, folder:folder:file
  installer   one of Ambrosia's (installers.py): its files
  file        the file itself

A line `on`, a disc image, data or rsrc, a file of the disc: where the download is not in INPUTS but the image is, that fork
is the download. The lines after it are places in DEST, what goes there, its SHA-256, and the member it is:

  data, rsrc  a fork of it
  both        both forks, as PLACE.data and PLACE.rsrc
  game        both forks, the resource fork in .rsrc/ beside the other
  headers     every .h of a folder, and what has no ending: <cstdlib>

A download that is not there is left out; what is there has to be the file it should be.
"""
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

import installers
import macfs

HERE = Path(__file__).resolve().parent


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def file_sha(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


# -- what a download holds: names, and read(name) gives (data fork, resource fork) ---------------------------------
class Folder:
    """what unar wrote: a file's resource fork is in NAME.rsrc, an AppleDouble file"""

    def __init__(self, archive, folder):
        self.folder = folder
        unar(archive, folder)
        self.names = [f.relative_to(folder).as_posix() for f in folder.rglob("*") if f.is_file() and f.suffix != ".rsrc"]

    def read(self, name):
        data, rsrc = self.folder / name, self.folder / (name + ".rsrc")
        return (data.read_bytes() if data.exists() else b"",
                macfs.appledouble_rsrc(rsrc.read_bytes()) if rsrc.exists() else b"")


class Disc:
    def __init__(self, image):
        self.hfs = macfs.Hfs(image)
        self.records = {":".join(parts): record for parts, record in self.hfs.files()}
        self.names = list(self.records)

    def read(self, name):
        return self.hfs.forks(self.records[name])


class File:
    def __init__(self, path):
        self.path, self.names = path, [path.name]

    def read(self, _name):
        return self.path.read_bytes(), b""


def unar(archive, folder):
    return subprocess.run(["unar", "-q", "-f", "-k", "visible", "-o", folder, archive], stdout=subprocess.DEVNULL).returncode


def contents(path, how, work):
    """follow the steps HOW"""
    *before, last = how.split()
    for step in before:
        work = Path(tempfile.mkdtemp(dir=work))
        if step == "zip":
            with zipfile.ZipFile(path) as z:
                path = Path(z.extract(max(z.infolist(), key=lambda i: i.file_size), work))
        else:
            unar(path, work)
            path = max((f for f in work.rglob("*") if f.is_file()), key=lambda f: f.stat().st_size)
    if last == "unar":
        return Folder(path, Path(tempfile.mkdtemp(dir=work)))
    if last == "installer":
        return installers.Installer(path.read_bytes())
    return {"disc": Disc, "file": File}[last](path)


def pieces(source, place, what, member):
    """[(place, bytes)] of a line of layout.tsv"""
    if what == "headers":
        names = [n.rpartition(":")[2] for n in source.names if n.rpartition(":")[0] == member]
        return sorted((place + "/" + n, source.read(member + ":" + n)[0]) for n in names if n.endswith(".h") or n.isalnum())
    data, rsrc = source.read(member)
    folder, _, name = place.rpartition("/")
    return {"data": [(place, data)], "rsrc": [(place, rsrc)], "both": [(place + ".data", data), (place + ".rsrc", rsrc)],
            "game": [(place, data), (folder + "/.rsrc/" + name, rsrc)]}[what]


def off_disc(image, fork, member, to):
    """write a fork of a disc's file to TO; returns whether the disc has it"""
    try:
        data, rsrc = Disc(image).read(member)
    except (KeyError, ValueError, IndexError, struct.error):      # another disc, or not all of it
        return False
    to.write_bytes({"data": data, "rsrc": rsrc}[fork])
    return True


def layout():
    """[(download, how, (image, fork, member) or None, [(place, what, SHA-256, member)])]"""
    out = []
    for line in (HERE / "layout.tsv").read_text(encoding="utf-8").splitlines():
        if line.startswith("["):
            name, how = line[1:].split("] ")
            out.append([name, how, None, []])
        elif line.startswith("on\t"):
            out[-1][2] = line.split("\t")[1:]
        elif line and not line.startswith("#"):
            out[-1][3].append(line.split("\t"))
    return out


def main(inputs, dest):
    inputs, dest, bad = Path(inputs), Path(dest), []
    sums = {n: s for s, n in (line.split(maxsplit=1) for line in (inputs / "SHA256SUMS").read_text().splitlines())}
    for name, how, disc, rows in layout():
        with tempfile.TemporaryDirectory() as work:
            path, origin = inputs / name, name
            if not path.is_file() and disc and (inputs / disc[0]).is_file():
                path, origin = Path(work, path.name), "%s, from %s" % (name, disc[0])
                print("from %s: " % disc[0], end="")
                if not off_disc(inputs / disc[0], *disc[1:], path):
                    print("no %s" % name, flush=True)
                    bad.append(origin)
                    continue
            if not path.is_file():
                print("not there: %s" % name, flush=True)
                continue
            print(name, flush=True)
            if file_sha(path) != sums[name]:
                bad.append(origin)
                continue
            source = contents(path, how, work)
            for place, what, sha, member in rows:
                files = pieces(source, place, what, member)
                have = sha256(b"".join(os.path.basename(p).encode() + data for p, data in files) if what == "headers" else
                              b"".join(data for _, data in files))
                if have != sha:
                    bad.append("%s, %s: %s" % (name, member, have))
                for p, data in files:
                    (dest / p).parent.mkdir(parents=True, exist_ok=True)
                    (dest / p).write_bytes(data)
            del source
    if bad:
        sys.exit("not the expected file:\n  " + "\n  ".join(bad))


if __name__ == "__main__":
    main(*sys.argv[1:3])
