#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
"${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude -Itests src/main.cpp -o build/ride
./build/ride test
