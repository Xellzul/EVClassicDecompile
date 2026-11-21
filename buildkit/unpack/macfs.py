"""Classic Mac containers, read without mounting or running anything: HFS volumes, MacBinary and the forks of an
Installer VISE archive (vise_ev.py)."""
import struct
import zlib


def u16(b, o):
    return struct.unpack_from(">H", b, o)[0]


def u32(b, o):
    return struct.unpack_from(">I", b, o)[0]


# -- classic HFS: a CD, a Toast, a floppy image ----------------------------------------------------
class Hfs:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.base = self.find_volume()
        mdb = self.read(self.base + 1024, 162)
        self.alblksiz, self.alblst = u32(mdb, 20), u16(mdb, 28)
        self.overflow = {}
        for key, data in self.leaves(self.fork(self.extents(mdb[134:146]), u32(mdb, 130))):
            ftype, fid, start = struct.unpack(">BIH", key[1:8])
            self.overflow.setdefault((fid, ftype), []).append((start, self.extents(data[:12])))
        self.ct = self.fork(self.extents(mdb[150:162]), u32(mdb, 146))

    def read(self, off, n):
        self.f.seek(off)
        return self.f.read(n)

    def find_volume(self):
        for off in (0, 0x800):
            if self.read(off + 1024, 2) == b"BD":
                return off
        for i in range(1, 64):                     # an Apple partition map: the first Apple_HFS partition
            e = self.read(512 * i, 512)
            if e[:2] != b"PM":
                break
            if e[48:80].split(b"\0")[0] == b"Apple_HFS":
                return 512 * u32(e, 8)
        raise ValueError("no HFS volume")

    @staticmethod
    def extents(b):
        return [struct.unpack(">HH", b[4 * i:4 * i + 4]) for i in range(3) if u16(b, 4 * i + 2)]

    def fork(self, ext, length, fid=None, ftype=0):
        ext = list(ext)
        if fid is not None:
            have = sum(c for _, c in ext)
            for start, more in sorted(self.overflow.get((fid, ftype), [])):
                if start >= have:
                    ext += more
                    have += sum(c for _, c in more)
        out = bytearray()
        for s, c in ext:
            out += self.read(self.base + self.alblst * 512 + s * self.alblksiz, c * self.alblksiz)
        if len(out) < length:
            raise ValueError("short fork of file %s" % fid)
        return bytes(out[:length])

    @staticmethod
    def leaves(tree):
        nsize, node = u16(tree, 32), u32(tree, 24)
        while node:
            n = tree[node * nsize:(node + 1) * nsize]
            for r in range(u16(n, 10)):
                off = u16(n, nsize - 2 * (r + 1))
                key = n[off:off + 1 + n[off]]
                d = off + 1 + n[off]
                yield key, n[d + (d & 1):]
            node = u32(n, 0)

    def files(self):
        """(path parts below the volume, catalog record) of every file"""
        dirs, files = {}, []
        for key, data in self.leaves(self.ct):
            parent, name = u32(key, 2), key[7:7 + key[6]].decode("mac_roman")
            if data[0] == 1:
                dirs[u32(data, 6)] = (parent, name)
            elif data[0] == 2:
                files.append((parent, name, data))
        for parent, name, data in files:
            parts = [name]
            while parent in dirs:
                parent, n = dirs[parent]
                parts.append(n)
            yield list(reversed(parts))[1:], data      # [0] was the volume name

    def forks(self, data):
        fid = u32(data, 20)
        return (self.fork(self.extents(data[74:86]), u32(data, 26), fid, 0x00),
                self.fork(self.extents(data[86:98]), u32(data, 36), fid, 0xFF))


# -- wrappers ----------------------------------------------------------------------------------------
def macbinary(path):
    d = open(path, "rb").read()
    dl, rl = struct.unpack(">II", d[83:91])
    ro = 128 + ((dl + 127) // 128) * 128
    return d[128:128 + dl], d[ro:ro + rl]


# -- Installer VISE: a member fork (pair-swapped, optionally substituted, raw deflate) ------------------
VISE_TABLE = bytes.fromhex(
    "6ab736ec15d9c873e8389adf2125d0ccfddc16d7e34305c58f48daf23f10236c777cf9a0a3e9ed468bd8ac54ce2d195e"
    "6d7d875dfa5b9be0c7ee9f52a9b90ad1fe78764a3d445a96901f269d581b8e5759c30b6bfc1de6a27f924f40b406724d"
    "f434aad249adef221ab5babf296889933e3204f5dee16ffb67e47e08aff0ab4182ea500f2ac635b3a8cae54c458a97ae"
    "d6662753c91c3c0399c1092e69378d2f60c2a6184e7ab8cfa73a17d59ef184510da464c41eb13098bb7901f6620eb263"
    "91cbff8071e7d400db752cbd393394bc8c3bb6208524882b70836e7b9cbe1447654b5681f8121128eb5574a131f7b013"
    "86dd5f42d30261950c5ca5cdc007e2f3")


def swap(s):
    t = bytearray(s)
    n = len(t) & ~1
    t[0:n:2], t[1:n:2] = t[1:n:2], t[0:n:2]
    return bytes(t)


def inflate(t, want):
    out, off = bytearray(), 0
    while off < len(t) and len(out) < want:
        d = zlib.decompressobj(-15)
        out += d.decompress(t[off:])
        off = (len(t) - len(d.unused_data) + 1) & ~1
        if not d.eof:
            break
    if len(out) < want:
        raise ValueError("short")
    return bytes(out[:want])


def vise_fork(packed, want):
    if not want:
        return b""
    s = swap(packed)
    for t in (s, s.translate(VISE_TABLE)):
        try:
            return inflate(t, want)
        except (ValueError, zlib.error):
            pass
    raise ValueError("VISE fork does not inflate")
