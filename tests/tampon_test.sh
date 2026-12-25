#!/usr/bin/env bash
# Deneme programı src dışında tutulur. Böylece simulator tek main ile derlenir.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -g -pthread \
    -Isrc tests/tampon_test.c src/buffer.c src/producer.c src/consumer.c \
    src/worker.c src/config.c src/common/utils.c -o build/tampon_test
# Hatalı bekleme varsa test süresiz asılı kalmak yerine sonlandırılır.
timeout 20s ./build/tampon_test
