"""Escape Velocity 1.0.5, the user's copy (input-files/README.md): EV_Installer_1.0.5.bin, the Macintosh Garden
download, a MacBinary Installer VISE application (archive version 0x80010307) whose data fork is the archive; the
application is its member "Escape Velocity". This version keeps its file records (FVCT) uncompressed in the data
fork, the name at +186; each fork is a pair-swapped, substituted raw deflate stream (macfs.vise_fork). The record's
FInfo (+44, 16 bytes) is the Finder info; the extended half (FXInfo) is zero, as in the copy decomp.toml pins.

The forks are checked against layout.tsv's SHA-256s, so only the original application passes."""
import re
import struct
from pathlib import Path

import macfs

BIN = "EV_Installer_1.0.5.bin"
BIN_SHA256 = "5c6b8ed5ee1efb67f3f7cbe62b051f36d26753337f18a238febbdc023ef0a5a2"
APP = "Escape Velocity"


class Source:
    def __init__(self, forks):
        self.forks_ = forks

    def read(self, member, fork):
        if member != APP or fork not in self.forks_:
            raise KeyError("Escape Velocity 1.0.5: no %s fork of %s" % (fork, member))
        return self.forks_[fork]


def open_source(src):
    data, _rsrc = macfs.macbinary(Path(src) / BIN)
    for m in re.finditer(b"FVCT", data):
        e = data[m.start():m.start() + 260]
        if e[186:186 + e[122]] != APP.encode("mac_roman"):
            continue
        dpack, dlen, rpack, rlen = struct.unpack(">4I", e[68:84])
        off = struct.unpack(">I", e[100:104])[0]
        return Source({"data": macfs.vise_fork(data[off:off + dpack], dlen),
                       "rsrc": macfs.vise_fork(data[off + dpack:off + dpack + rpack], rlen),
                       "finf": bytes(e[44:60]) + bytes(16)})
    raise ValueError("%s: no %s in the installer's archive" % (BIN, APP))
