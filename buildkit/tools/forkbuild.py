"""The application's resource fork and Finder info, put together from what buildkit/resources/N.txt lists.

A line of the list is a place, a resource type and its IDs; the lines stand in the file's order, which is also the order
of the map and of the names. The places:

  link68   the 68k linker's output (link68.py): the program
  link     the PowerPC linker's output (link.py): what says where the PowerPC program is
  ldef     the list definition's own project (ldef.py)
  app      decomp.toml [app]: what the authors set in the project and in ResEdit
  sat, windoid   another author's published file, decomp.toml [resources]
  copy     your copy of the game: name, attributes and bytes

What the list does not call a copy is never taken from your copy: a resource that is missing, empty, or in neither the list nor
the other side is an error, and no fork is written. Your copy also gives the bytes no tool sets: the head's 240 reserved
ones, the map's handle and file number, and a handle for each resource.
"""
import dataclasses
import hashlib
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rsrc  # noqa: E402
import version  # noqa: E402

KIT = os.path.dirname(version.TOOLS)
APPLICATION = os.path.basename(version.config()["target"]["data_fork"])
MODULE = version.config()["target"]["module"]
HEAD = 256          # the data starts here
LINK = os.path.join(version.BUILD, "link", MODULE + ".rsrc")
LDEF = os.path.join(version.BUILD, "ldef", "EVLDEF.rsrc")
OURS = ("link68", "link", "ldef", "app")       # of these every resource must be in the list


def ids(text):
    a, b = re.fullmatch(r"(-?\d+)(?:-(\d+))?", text).groups()
    return range(int(a), int(b or a) + 1)


def plan(ver=version.VERSION):
    """[(place, type, ID)] in the file's order"""
    out = []
    with open(os.path.join(KIT, "resources", ver + ".txt"), encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                place, kind, *runs = line.split()
                out += [(place, kind, i) for run in runs for i in ids(run)]
    return out


def load(path, what):
    if not os.path.isfile(path) or os.path.getsize(path) < HEAD:
        sys.exit("no resource fork: %s is missing or empty (%s)" % (what, path))
    return rsrc.load(path)


def build(copy, places, made):
    """The fork's bytes. COPY: the original; PLACES: plan(); MADE: {place: {(type, ID): resource}}, all that our tools made"""
    theirs = {(r.type, r.id): r for r in copy.resources}
    listed = {(t, i): place for place, t, i in places}
    bad = ["your copy has no %s %d" % k for k in listed if k not in theirs]
    bad += ["your copy has %s %d, which the list lacks" % k for k in theirs if k not in listed]
    for place in OURS:
        bad += ["%s made %s %d, which is not its own in the list" % (place, *k) for k in made[place] if listed.get(k) != place]
    for k, place in listed.items():
        if place != "copy" and not (k in made.get(place, {}) and made[place][k].data):
            bad.append("%s did not make %s %d" % (place, *k))
    if bad or len(listed) != len(places):
        sys.exit("the resource fork is not built:\n  " + "\n  ".join(bad or ["a resource stands in the list twice"]))

    raw, rows = copy.raw[copy.map_start:], []
    for place, kind, i in places:
        old = theirs[kind, i]
        at = copy.type_list_off + struct.unpack_from(">H", raw, copy.type_list_off + 8 + 8 * old.type_order)[0] + 12 * old.ref_order
        rows.append((old if place == "copy" else made[place][kind, i], raw[at + 8:at + 12]))
    return pack(rows, copy.raw[16:HEAD], raw[16:22])


def pack(rows, head_rest=bytes(HEAD - 16), map_rest=bytes(6)):
    """A resource fork of ROWS, (resource, its handle in the map), in their order"""
    data, names, refs = bytearray(), bytearray(), {}
    for r, handle in rows:
        name = -1
        if r.name is not None:
            name = len(names)
            text = r.name.encode("mac-roman")
            names += bytes([len(text)]) + text
        refs.setdefault(r.type, []).append(struct.pack(">hhI", r.id, name, r.attrs << 24 | len(data)) + handle)
        data += struct.pack(">I", len(r.data)) + r.data
    types, lists = struct.pack(">h", len(refs) - 1), b""
    for kind, rs in refs.items():
        types += kind.encode("mac-roman") + struct.pack(">hH", len(rs) - 1, 2 + 8 * len(refs) + len(lists))
        lists += b"".join(rs)
    size = 28 + len(types) + len(lists)
    head = struct.pack(">4I", HEAD, HEAD + len(data), len(data), size + len(names))
    return head + head_rest + data + head + map_rest + struct.pack(">3H", 0, 28, size) + types + lists + names


def made(link68, link, ldef, places):
    """{place: its resources} for each of PLACES (plan()) but the copies, from the linkers' output and decomp.toml"""
    cfg = version.config()
    out = {}
    # the 68k linker's own SIZE is not used: the fork has the PowerPC project's
    out["link68"] = [r for r in load(link68, "the 68k linker's output").resources if r.type != "SIZE"]
    out["link"] = load(link, "the PowerPC linker's output, link.py's").resources
    out["ldef"] = load(ldef, "the list definition, ldef.py's").resources
    if "segment_attributes" in cfg["link68"]:
        out["link68"] = [dataclasses.replace(r, attrs=cfg["link68"]["segment_attributes"]) for r in out["link68"]]
    for place in sorted({p for p, _, _ in places} & set(cfg["resources"])):
        spec = cfg["resources"][place]
        rs = load(version.path(spec["file"]), "an input").resources
        out[place] = [dataclasses.replace(r, type=spec["type"], name=spec["name"], attrs=spec["attributes"])
                      for r in rs] if "type" in spec else rs
    out["app"] = [resource("SIZE", i, struct.pack(">HII", cfg["app"]["size_flags"], memory(most), memory(least)))
                  for i, most, least in cfg["app"]["memory"]]
    return {place: {(r.type, r.id): r for r in rs} for place, rs in out.items()}


def resource(kind, i, data, name=None, attributes=0):
    return rsrc.Resource(kind, i, name, attributes, 0, data, 0, 0, 0)


def memory(text):
    """a number of bytes, or of kilobytes with a K"""
    return int(text[:-1]) * 1024 if text.endswith("K") else int(text)


def finder_info():
    """The 32 bytes the Finder keeps of the application, from decomp.toml [app]"""
    app = version.config()["app"]
    return (app["type"].encode("mac-roman") + app["creator"].encode("mac-roman")
            + struct.pack(">H2hh8xB7x", app["finder_flags"], *app["icon_place"], 0, app.get("finder_script", 0)))


def assemble(link68, original, out, link=LINK, ldef=LDEF):
    """Write the resource fork OUT and the Finder info beside it; returns the fork's SHA-256"""
    info = os.path.splitext(out)[0] + ".finf"
    for f in out, info:
        if os.path.exists(f):
            os.remove(f)
    fork = build(load(original, "your copy of the game"), plan(), made(link68, link, ldef, plan()))
    for f, b in (out, fork), (info, finder_info()):
        with open(f, "wb") as fh:
            fh.write(b)
    return hashlib.sha256(fork).hexdigest()
