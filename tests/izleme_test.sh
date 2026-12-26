#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -g -pthread \
    -Isrc tests/izleme_test.c src/{monitor,logger,metrics,deadlock}.c \
    src/{buffer,worker,producer,consumer,config}.c src/common/utils.c -o build/izleme_test
timeout 20s ./build/izleme_test
