# Escape Velocity

Byte-matching decompilation of **Escape Velocity** versions 1.0.0, 1.0.1, 1.0.2, 1.0.3, 1.0.4, 1.0.5 for PowerPC Mac

You need:
 - Provide files from **input-files/README.md**
 - **Docker**

Prepare build environment:
 - `docker build --platform linux/amd64 --build-context inputs=input-files -t evc-buildkit buildkit`

Run build:
 - `docker run --rm --platform linux/amd64 -v "$PWD":/repo evc-buildkit`

# Code:

Version swtich:

| `EV_VER` | release |
|---|---|
| 100 | 1.0.0 (5 May 1996) |
| 101 | 1.0.1 (29 May 1996) |
| 102 | 1.0.2 (27 June 1996) |
| 103 | 1.0.3 (18 October 1996) |
| 104 | 1.0.4 (10 December 1996) |
| 105 | 1.0.5 (6 May 1997) |

Possbile mistakes of the original are kept and marked `/* BUG: what goes wrong */`.