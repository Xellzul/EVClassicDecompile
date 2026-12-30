# Escape Velocity build kit

Builds every released version of Escape Velocity, the PowerPC and the 68k program of each, byte for byte identical to the originals.
`input-files/README.md` says how to run it.

| target | version | SAT | compilers and linkers |
|---|---|---|---|
| `ev100` | 1.0.0 (1996-05-05) | 2.3b4 | CodeWarrior 7 Gold |
| `ev101` | 1.0.1 (1996-05-29) | 2.3b4 | CodeWarrior 7 Gold |
| `ev102` | 1.0.2 (1996-06-27) | 2.3b4 | CodeWarrior 7 Gold |
| `ev103` | 1.0.3 (1996-10-18) | 2.3.8 | CodeWarrior 7 Gold |
| `ev104` | 1.0.4 (1996-12-10) | 2.3.8 | CodeWarrior 7 Gold |
| `ev105` | 1.0.5 (1997-05-06) | 2.3.8 | CodeWarrior 11 Gold |

Each gives, in `out/<target>/`, `Escape Velocity` (data fork, PowerPC), `.rsrc/Escape Velocity` (resource fork, 68k) and `.finf/Escape Velocity`
(Finder info).

## How it works

- `unpack/` runs while the image is made: `layout.tsv` lists, download by download, every file and folder the builds read, each
  with its SHA-256; `unpack.py` puts them into `/opt/kit/toolchain` and `/opt/kit/game`. A download that is absent is
  taken from its cover disc (the lines `on`) when the disc's image is in `input-files/`.
- `decomp.toml` says with what each version is built: compilers, flags, headers, libraries, link order, and the SHA-256 of the
  original's three parts.
- `build.py` runs `tools/link.py` (data fork) and `tools/link68.py` (resource fork); both compile first (`tools/compiler.py`).
  Every tool is the Mac program itself, run by `tools/mpwhost/` (MPW tools) and `tools/machost/` (plugins of the CodeWarrior IDE,
  THINK C) under Unicorn.
- `resources/N.txt` lists the resource fork's resources in their order and says of each whether a linker makes it, a published
  library or `decomp.toml` gives it, or your copy; `tools/forkbuild.py` puts them together and stops when one is missing, empty
  or not in the list.

## What is copied

From your copy come 51,822 bytes in 1.0.0, 70,727 in 1.0.1, 71,119 in 1.0.2, 82,615 in 1.0.3, 83,368 in 1.0.4 and 84,178 in 1.0.5: pictures, texts, dialogs, a font, and the bytes of the fork's head and map that nobody
set (the repository's README has the table). `decomp.toml` holds what no source gives: the PowerPC program's
time stamp (4 bytes), leftovers of the old linker's memory (14 to 26 bytes, 1.0.0 to 1.0.4), and in `[app]` the settings of
`SIZE` and the Finder info.
