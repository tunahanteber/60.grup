#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror -g -pthread \
    -Isrc tests/izleme_birim_test.c src/{monitor,logger,metrics,deadlock}.c \
    -o build/izleme_birim_test
./build/izleme_birim_test
