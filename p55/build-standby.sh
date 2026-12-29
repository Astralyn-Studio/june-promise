#!/bin/bash
set -eu
x86_64-w64-mingw32-g++-posix -DUNICODE -std=c++17 -O1 -Wall -Wextra -static -s -Wl,--no-insert-timestamp \
 p55/standby.cpp build/{rc,solar,zstd,atlas}.o -lwinhttp -lopengl32 -lgdi32 -lcomctl32 -lwinmm -lpsapi -lshell32 -lwtsapi32 -ladvapi32 -o build/StandbyTest.exe
