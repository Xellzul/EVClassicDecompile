"""The version the tools build: `--version N` on their command line. N is the number the sources compare theirs with.

The tables of decomp.toml are one version's, [target] number; [version.N.*] holds what is different in N, and `like` names
the version that N differs from instead. The first is built in build/, N in build/vN/."""
import copy
import os
import re
import sys
import tomllib

TOOLS = os.path.dirname(os.path.abspath(__file__))                   # buildkit/tools
ROOT = os.path.dirname(os.path.dirname(TOOLS))                        # the repository
HELD = next((d for d in ("/opt/kit",) if os.path.isdir(d)), ROOT)     # what has toolchain/ and game/: the image, or the checkout

with open(os.path.join(os.path.dirname(TOOLS), "decomp.toml"), "rb") as f:
    TABLES = tomllib.load(f)
DEFAULT = TABLES["target"]["number"]
VERSIONS = sorted([DEFAULT, *TABLES["version"]])


def path(name):
    """a file of decomp.toml"""
    return os.path.join(HELD if name.startswith(("toolchain/", "game/")) else ROOT, *name.split("/"))


def _over(base, table):
    for k, v in table.items():
        if v and isinstance(v, dict) and isinstance(base.get(k), dict):
            _over(base[k], v)
        else:
            base[k] = v


def config(number=None):
    """decomp.toml as a version has it"""
    cfg = copy.deepcopy(TABLES)
    own = cfg.pop("version")
    number, steps = number or VERSION, []
    while number in own:
        steps.append(own[number])
        number = own[number].pop("like", None)
    for tables in reversed(steps):
        _over(cfg, tables)
    return cfg


def build_folder(number):
    return os.path.join(ROOT, "build", *([] if number == DEFAULT else ["v" + number]))


def panels(table):
    """{panel: its bytes in hexadecimal}, of texts such as "00 04 9x00": 9x00 is nine zero bytes"""
    return {n: re.sub(r"(\d+)x00", lambda m: "00" * int(m[1]), h).replace(" ", "") for n, h in table.items()}


def source(unit):
    """The text of a unit: what sources/game/ has, for an older version with its number defined and the functions of [moved]
    where they stood then. A unit dummyN is empty: it keeps a segment of the 68k program that has nothing else."""
    if unit.startswith("dummy"):
        return b"void %s(void) { }\n" % unit.encode()

    def read(u):
        with open(path("sources/game/%s.c" % u), "rb") as f:
            return f.read()
    text = read(unit)
    if VERSION == DEFAULT:
        return text
    for name, (home, was, before) in config().get("moved", {}).items():
        if unit in (home, was):
            other = read(home)
            a, z = _function(other, name)
            if unit == home:
                text = text.replace(other[a:z], b"", 1)
            if unit == was:
                k = _function(text, before)[0]
                text = text[:k] + other[a:z] + text[k:]
    return b"#define %s %s\n" % (TABLES["target"]["macro"].encode(), VERSION.encode()) + text


def _function(text, name):
    """where NAME's part of a source is: from its own `// FUNCTION:` line to the next"""
    at = [m.start() for m in re.finditer(rb"^// FUNCTION: ", text, re.M)] + [len(text)]
    for a, z in zip(at, at[1:]):
        if re.match(rb"// FUNCTION: [^\n]*\n[^\n;(]*\b%s\(" % name.encode(), text[a:z]):
            return a, z
    sys.exit("no function " + name)


VERSION = DEFAULT
if "--version" in sys.argv[1:-1]:
    _i = sys.argv.index("--version")
    VERSION = sys.argv[_i + 1]
    del sys.argv[_i:_i + 2]
    if VERSION not in VERSIONS:
        sys.exit("no version %s: %s" % (VERSION, ", ".join(VERSIONS)))
BUILD = build_folder(VERSION)
