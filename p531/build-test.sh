#!/bin/bash
set -euo pipefail
mkdir -p build
x86_64-w64-mingw32-g++-posix -std=c++17 -O1 -Wall -Wextra -static -s -Wl,--no-insert-timestamp \
  p531/desktop-test.cpp -o build/DesktopTest.exe -lopengl32 -lgdi32 -lshell32 -lwtsapi32 -ladvapi32
