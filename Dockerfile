FROM ubuntu:22.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    curl g++ git python3 zip unzip ca-certificates && \
    rm -rf /var/lib/apt/lists/*

# Install bazelisk (multi-architecture)
RUN ARCH=$(dpkg --print-architecture) && \
    curl -Lo /usr/local/bin/bazel https://github.com/bazelbuild/bazelisk/releases/download/v1.25.0/bazelisk-linux-${ARCH} && \
    chmod +x /usr/local/bin/bazel

WORKDIR /build
COPY . .

RUN bazel build //src:log_demo --jobs=4

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=builder /build/bazel-bin/src/log_demo /app/log_demo
EXPOSE 8080
CMD ["/app/log_demo"]