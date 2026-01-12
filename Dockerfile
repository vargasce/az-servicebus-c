FROM ubuntu:24.04 AS builder

RUN apt-get update && \
    apt-get install -y \
        gcc \
        make \
        libcjson-dev \ pkg-config \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .
RUN make

# Imagen final mínima
FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y libcjson1 ca-certificates && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app
# Copiar librería y futuros binarios
COPY --from=builder /app/libazsbus.a .
# connection.json se montará en runtime

CMD ["echo", "Librería compilada. Agrega main.c para probar."]
