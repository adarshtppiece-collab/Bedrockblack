#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
g++ -O3 -ffast-math -fopenmp -shared -fPIC -std=c++17 space_render.cpp -o space_render.so
echo "Compiled allblack/engine/space_render.so"
