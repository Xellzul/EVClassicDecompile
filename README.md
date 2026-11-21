# Escape Velocity

Byte-matching decompilation of **Escape Velocity 1.0.5f** for PowerPC Mac

You need:
 - Provide files from **input-files/README.md**
 - **Docker**

Prepare build environment:
 - `docker build --platform linux/amd64 --build-context inputs=input-files -t evc-buildkit buildkit`

Run build:
 - `docker run --rm --platform linux/amd64 -v "$PWD":/repo evc-buildkit`

Outputs file to: buildkit/out/

Verify the image (every tool, library, header and game file by size and SHA-256):

`docker run --rm --platform linux/amd64 -v "$PWD":/repo evc-buildkit python3 /repo/buildkit/build.py check`

Options for `build.py`:
 - `--config FILE` - use another build.ini (default: buildkit/build.ini)
 - `--keep` - keep the build root (/var/tmp/evc-kit/classic) to look at the objects and link maps
