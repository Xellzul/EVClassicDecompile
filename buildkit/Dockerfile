# syntax=docker/dockerfile:1.4
# Escape Velocity 1.0.5 build kit. From the repository root:
#   docker build --platform linux/amd64 --build-context inputs=input-files -t evc-buildkit buildkit
# Unicorn runs the Mac-hosted Metrowerks compilers and linkers (tools/mpwhost, tools/machost); unpack/ lays out the
# tools, libraries and the game copy from the inputs folder.
# The image holds the Metrowerks tools and libraries and your game copies: keep it private.
FROM --platform=linux/amd64 ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends python3 python3-pip unar ca-certificates \
    && rm -rf /var/lib/apt/lists/*
RUN python3 -m pip install --no-cache-dir --break-system-packages unicorn==2.1.4

# the Metrowerks tools, libraries and headers, SAT and the game copies, unpacked from the inputs folder (unpack/)
COPY unpack/ /src/unpack/
RUN --mount=type=bind,from=inputs,target=/inputs python3 /src/unpack/unpack.py /inputs /opt/evc

WORKDIR /repo
CMD ["python3", "/repo/buildkit/build.py"]
