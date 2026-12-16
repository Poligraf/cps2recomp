# The Linux the Mac builder builds in (Docker Desktop, OrbStack or Colima): Ubuntu 24.04 for the Mac's own processor
# (arm64 on Apple silicon, amd64 on Intel), with Ubuntu's GCC 13.3 for ARM, the same compiler the Linux and Windows kits carry.
FROM ubuntu:24.04
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      build-essential cmake ninja-build python3 libsdl2-dev zlib1g-dev ccache g++-arm-linux-gnueabihf \
 && rm -rf /var/lib/apt/lists/*
ENV PANDORY_SYSTEM_GCC=1
