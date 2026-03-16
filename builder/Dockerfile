FROM ubuntu:22.04

RUN apt-get update && apt-get install -y --no-install-recommends \
    curl g++ git python3 zip unzip ca-certificates && \
    rm -rf /var/lib/apt/lists/* && \
    ARCH=$(dpkg --print-architecture) && \
    curl -sLo /usr/local/bin/bazel \
        https://github.com/bazelbuild/bazelisk/releases/download/v1.25.0/bazelisk-linux-${ARCH} && \
    chmod +x /usr/local/bin/bazel

WORKDIR /build
