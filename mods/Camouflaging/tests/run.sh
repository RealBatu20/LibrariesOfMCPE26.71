#!/bin/sh
# Builds and runs the host tests. Needs a C++20 compiler, zlib, Python 3 and Pillow.
set -eu
cd "$(dirname "$0")/.."
out="${1:-../../build/camouflaging-tests}"
mkdir -p "$out"
python3 tests/make_test_jar.py "$out/client-standin.jar"
${CXX:-clang++} -std=c++20 -O1 -g -Wall -Wextra -Wpedantic -Wconversion -Werror \
  -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc \
  tests/core_tests.cpp src/core/*.cpp src/effect/*.cpp src/ui/*.cpp -lz -o "$out/core_tests"
"$out/core_tests" "$out/client-standin.jar" "$out"
