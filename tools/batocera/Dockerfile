FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ make cmake pkg-config libsdl2-dev libsdl2-ttf-dev libpng-dev libfreetype-dev \
    libbz2-dev libbrotli-dev zlib1g-dev libsdl2-2.0-0 && rm -rf /var/lib/apt/lists/*
WORKDIR /work
