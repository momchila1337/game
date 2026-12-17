FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    build-essential python3 pkg-config libsdl2-dev curl file xdotool python3-pil \
    && rm -rf /var/lib/apt/lists/*
