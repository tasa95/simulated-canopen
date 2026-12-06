# Build and test environment for SimulatedCanOpen (used by CI, usable locally).
#
#   docker build -t simulated-canopen-ci -f docker/Dockerfile .
#   docker run --rm -v "$PWD":/src -w /src simulated-canopen-ci make
#
# End-to-end tests need a vcan interface inside the container:
#   - the host must have the vcan module loaded (sudo modprobe vcan)
#   - the container needs --cap-add=NET_ADMIN to create the interface
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates \
        cmake \
        ninja-build \
        make \
        g++ \
        clang \
        clang-tidy \
        can-utils \
        iproute2 \
        kmod \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
