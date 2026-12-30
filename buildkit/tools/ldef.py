"""Make the 68k list definition, a code resource that was a THINK C project of its own: compile sources/ldef/ with THINK C and
write build/ldef/EVLDEF.rsrc, as buildkit/decomp.toml [ldef] says.

    python buildkit/tools/ldef.py [--version N]
"""
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "machost")]
import forkbuild  # noqa: E402
import thinkc  # noqa: E402
import version  # noqa: E402

OUT = forkbuild.LDEF


def mac_text(path):
    with open(path, "rb") as f:
        return f.read().replace(b"\r\n", b"\r").replace(b"\n", b"\r")


def header(kind, i):
    """What the THINK Project Manager puts before a code resource: flags, type, ID, version, room for a long; A0 gets its address"""
    return struct.pack(">HH4shHI", 0x600E, 0, kind, i, 0, 0) + bytes.fromhex("41FAFFEE 4E71 4E71 60000002")


def build():
    cfg = version.config()["ldef"]
    source = version.path(cfg["source"])
    headers = version.path(cfg["headers"])
    names = {n.lower(): n for n in os.listdir(headers)}

    def find(name):
        if name == os.path.basename(source):
            return mac_text(source)
        return mac_text(os.path.join(headers, names[name.lower()])) if name.lower() in names else None

    if os.path.exists(OUT):
        os.remove(OUT)
    parts = thinkc.compile_c(version.path(cfg["compiler"]), os.path.basename(source),
                             cfg["prefix"].encode() + b"\r", find)
    if not parts.get("CODE") or any(parts.get(k) for k in ("CREL", "DATA", "DREL", "STRS")):
        sys.exit("%s: it has data or relocations, and there is no linker for them" % cfg["source"])
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    code = forkbuild.resource(cfg["type"], cfg["id"], header(cfg["type"].encode(), cfg["id"]) + parts["CODE"], cfg["name"],
                              cfg["attributes"])
    with open(OUT, "wb") as f:
        f.write(forkbuild.pack([(code, bytes(4))]))
    print("%s %d: %d bytes" % (cfg["type"], cfg["id"], len(code.data)))


if __name__ == "__main__":
    build()
