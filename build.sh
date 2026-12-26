#!/bin/bash
set -euo pipefail
mkdir -p build portable
if [ ! -e build/solar.jpf ] && [ -e assets/prebuilt/solar.jpf ]; then cp assets/prebuilt/solar.jpf build/; fi
if [ ! -f build/solar.jpf ]; then bash bake.sh; fi
CROSS=x86_64-w64-mingw32
CC=${CC_WIN:-$CROSS-gcc-posix}
CXX=${CXX_WIN:-$CROSS-g++-posix}
if [ ! -e build/zstd.o ] || [ vendor/zstddeclib.c -nt build/zstd.o ]; then "$CC" -O3 -c vendor/zstddeclib.c -o build/zstd.o; fi
if [ ! -e build/solar.o ] || [ src/data.S -nt build/solar.o ] || [ build/solar.jpf -nt build/solar.o ]; then "$CC" -c src/data.S -o build/solar.o; fi
"$CC" -c src/atlas.S -o build/atlas.o
"$CROSS"-windres --preprocessor="$CC" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED -c 65001 src/app.rc -O coff -o build/rc.o
"$CXX" -std=c++17 -O3 -ffast-math -Wall -Wextra -municode -mwindows -static -s -Wl,--no-insert-timestamp src/app.cpp build/{rc,solar,zstd,atlas}.o -lopengl32 -lgdi32 -lcomctl32 -lwinmm -lpsapi -lshell32 -o build/JunePromise.exe
ln -f build/JunePromise.exe portable/JunePromise.exe || cp build/JunePromise.exe portable/JunePromise.exe
"$CROSS"-objdump -p portable/JunePromise.exe | grep -E 'DLL Name|Subsystem|Magic' > build/imports.txt
