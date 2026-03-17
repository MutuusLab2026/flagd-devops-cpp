FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY log_demo /app/log_demo
RUN chmod +x /app/log_demo
EXPOSE 8080
CMD ["/app/log_demo"]