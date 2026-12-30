# syntax=docker/dockerfile:1.4
# The image: Python with unicorn, which runs the Mac tools, and what the builds read of the downloads. It holds those tools and
# parts of your game copies: keep it private.
FROM --platform=linux/amd64 ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends python3-pip unar \
    && rm -rf /var/lib/apt/lists/*
RUN pip install --no-cache-dir --break-system-packages unicorn==2.1.4
COPY unpack/ /unpack/
RUN --mount=type=bind,from=inputs,target=/inputs python3 /unpack/unpack.py /inputs /opt/kit
CMD ["python3", "/repo/buildkit/build.py"]
