"""The application inside Ambrosia's installers of the 1990s, read from the installer's data fork without running it.

Compact Pro self-installer (1996 to early 1998): the directory stands at the front, then each member's packed resource
and data fork, LZH over run-length, with a CRC-32 over both.
Installer VISE (from 1997, "SVCT", archive version 0x80010307): the file records (FVCT) stand uncompressed among the
data, the name at +186; each fork is a pair-swapped, substituted raw deflate stream (macfs.vise_fork)."""
import binascii
import re
import struct

import macfs


class Installer:
    """its members by name: read(name) gives (data fork, resource fork)"""

    def __init__(self, data):
        self.members = vise_entries(data) if data[:4] == b"SVCT" else compact_pro_entries(data)

    def read(self, name):
        return self.members[name]()


# -- Installer VISE ------------------------------------------------------------------------------------
def vise_entries(d):
    out = {}
    for m in re.finditer(b"FVCT", d):
        e = d[m.start():m.start() + 260]
        if len(e) < 260 or not 0 < e[122] < 64:
            continue
        dpack, dlen, rpack, rlen = struct.unpack(">4I", e[68:84])
        off = macfs.u32(e, 100)
        if off + dpack + rpack > len(d):
            continue

        def unpack(off=off, dpack=dpack, dlen=dlen, rpack=rpack, rlen=rlen):
            return (macfs.vise_fork(d[off:off + dpack], dlen),
                    macfs.vise_fork(d[off + dpack:off + dpack + rpack], rlen))
        out[e[186:186 + e[122]].decode("mac_roman")] = unpack
    return out


# -- Compact Pro ---------------------------------------------------------------------------------------
def compact_pro_entries(d):
    """the directory: from +10 per member its name (bit 7 of the length: a folder, then its count) and a 45-byte record"""
    out, o, left = {}, 10, macfs.u16(d, 4)
    while left:
        left -= 1
        n = d[o] & 127
        name, folder = d[o + 1:o + 1 + n].decode("mac_roman"), d[o] & 128
        o += 1 + n
        if folder:                                  # its members follow; the count includes them
            o += 2
            continue
        off, crc, packed = macfs.u32(d, o + 1), macfs.u32(d, o + 23), macfs.u16(d, o + 27)
        rlen, dlen, rpack, dpack = struct.unpack(">4I", d[o + 29:o + 45])
        o += 45

        def unpack(name=name, off=off, crc=crc, packed=packed, rlen=rlen, dlen=dlen, rpack=rpack, dpack=dpack):
            r, q = d[off:off + rpack], d[off + rpack:off + rpack + dpack]
            r = unrun(unlzh(r) if packed & 2 else r, rlen)
            q = unrun(unlzh(q) if packed & 4 else q, dlen)
            if binascii.crc32(r + q) ^ 0xFFFFFFFF != crc:
                raise ValueError("%s: the installer's CRC-32 does not match" % name)
            return q, r
        out[name] = unpack
    return out


class Bits:
    def __init__(self, b):
        self.b, self.p, self.v, self.n = b, 0, 0, 0

    def need(self, n):
        while self.n < n:
            self.v = self.v << 8 | (self.b[self.p] if self.p < len(self.b) else 0)
            self.p += 1
            self.n += 8

    def get(self, n):
        self.need(n)
        self.n -= n
        r = self.v >> self.n
        self.v &= (1 << self.n) - 1
        return r

    def symbol(self, table):
        self.need(15)
        s, n = table[self.v >> (self.n - 15)]
        self.get(n)
        return s

    def tell(self):
        """whole bytes read"""
        return self.p - self.n // 8


def huffman(bits, size):
    """a code's lengths, two in a byte, as a table over the next 15 bits"""
    lengths = []
    for _ in range(bits.get(8)):
        lengths += [bits.get(4), bits.get(4)]
    table, code = [None] * 32768, 0
    for n in range(1, 16):
        for s, have in enumerate(lengths[:size]):
            if have == n:
                a = code << (15 - n)
                table[a:a + (1 << (15 - n))] = [(s, n)] * (1 << (15 - n))
                code += 1
        code <<= 1
    return table


def unlzh(b):
    """blocks of 0x1FFF0 cost units (a literal 2, a match 3), each with three codes: literals, lengths, distances"""
    bits, out = Bits(b), bytearray()
    while bits.tell() < len(b):
        literals, lengths, distances = huffman(bits, 256), huffman(bits, 64), huffman(bits, 128)
        start, cost = bits.tell(), 0
        while cost < 0x1FFF0:
            if bits.tell() >= len(b):
                return bytes(out)
            try:
                if bits.get(1):
                    out.append(bits.symbol(literals))
                    cost += 2
                else:
                    n = bits.symbol(lengths)
                    far = bits.symbol(distances) << 6 | bits.get(6) or 8192
                    for _ in range(n):              # what lies before the start is zero
                        out.append(out[-far] if far <= len(out) else 0)
                    cost += 3
            except TypeError:                       # the last bits are padding
                return bytes(out)
        bits.get(bits.n % 8)
        bits.get(24 if (bits.tell() - start) & 1 else 16)
    return bytes(out)


def unrun(b, want):
    """81 82 N: the byte before, N times in all; 81 82 00: these two bytes themselves"""
    out, i, last, half = bytearray(), 0, 0, False
    while len(out) < want and (half or i < len(b)):
        if half:
            c, half = 0x81, False
        else:
            c = b[i]
            i += 1
        if c != 0x81 or i >= len(b):
            out.append(c)
            last = c
            continue
        c = b[i]
        i += 1
        if c == 0x82:
            n = b[i]
            i += 1
            if n:
                out += bytes([last]) * (n - 1)
            else:
                out += b"\x81\x82"
                last = 0x82
        elif c == 0x81:                             # the second 81 may begin a run of its own
            out.append(0x81)
            last, half = 0x81, True
        else:
            out += bytes([0x81, c])
            last = c
    if len(out) < want:
        raise ValueError("short fork")
    return bytes(out[:want])
