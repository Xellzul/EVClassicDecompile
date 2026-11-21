"""The build kit's build path: buildkit/build.py is the entry point.

  host   build.ini, paths, processes, hashes
  work   the build root buildkit/tools runs in: the sources, the tools and their config, links to the image's
         toolchain and game copy
  check  `build.py check`: every file of unpack/layout.tsv in the image, by size and SHA-256, and the programs
"""
