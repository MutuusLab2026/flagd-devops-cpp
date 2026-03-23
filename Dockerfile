FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY adas_demo /app/adas_demo
RUN chmod +x /app/adas_demo
EXPOSE 8080
CMD ["/app/adas_demo"]
