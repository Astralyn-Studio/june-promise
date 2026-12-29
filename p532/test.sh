#!/bin/bash
# Run from repository root after build.sh. Use a disposable working directory.
set -euo pipefail
x86_64-w64-mingw32-g++-posix -DUNICODE -std=c++17 -O2 -Wall -Wextra -static -s -Wl,--no-insert-timestamp \
 p532/integration.cpp build/{rc,solar,zstd,atlas}.o -lwinhttp -lopengl32 -lgdi32 -lcomctl32 -lwinmm -lpsapi -lshell32 -lwtsapi32 -ladvapi32 -o build/WeatherTest.exe
