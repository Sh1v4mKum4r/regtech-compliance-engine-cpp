# Multi-stage build for RegTech Compliance Engine (C++)

# Stage 1: Build
FROM ubuntu:22.04 AS builder

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY . .

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release -DREGTECH_BUILD_TESTS=OFF -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    && cmake --build build --parallel $(nproc)

# Stage 2: Runtime (~80MB)
FROM ubuntu:22.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libstdc++6 \
    zlib1g \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

RUN useradd -m appuser

WORKDIR /app

COPY --from=builder /build/build/regtech /app/regtech
COPY --from=builder /build/rules.yaml /app/rules.yaml

RUN chown -R appuser:appuser /app
USER appuser

RUN mkdir -p .tmp

EXPOSE 8000

ENTRYPOINT ["/app/regtech"]
CMD ["serve", "--port", "8000"]
