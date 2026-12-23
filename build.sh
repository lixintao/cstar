#!/bin/sh
# Build the C* compiler and simulator (cstar) on macOS or Linux without CMake.
#
#   ./build.sh          release build: build/cstar
#   ./build.sh asan     AddressSanitizer build (finds memory errors): build/asan/cstar
#
# Needs a C++17 compiler: clang++ (macOS: xcode-select --install) or g++.
cd "$(dirname "$0")" || exit 1
CXX=${CXX:-$(command -v clang++ || command -v g++)}
if [ -z "$CXX" ]; then
    echo "No C++ compiler found (install clang++ or g++)."
    exit 1
fi
INC="-Isrc/common -Isrc/compiler -Isrc/interpreter"
SRC="src/common/*.cpp src/compiler/*.cpp src/interpreter/*.cpp"
if [ "$1" = "asan" ]; then
    OUTDIR=build/asan
    FLAGS="-std=c++17 -g -O1 -fsanitize=address -fno-omit-frame-pointer -pthread"
else
    OUTDIR=build
    FLAGS="-std=c++17 -O2 -pthread"
fi
mkdir -p "$OUTDIR"
# shellcheck disable=SC2086
if $CXX $FLAGS -w $INC -o "$OUTDIR/cstar" $SRC > "$OUTDIR/build.log" 2>&1; then
    echo "build OK: $OUTDIR/cstar"
else
    echo "BUILD FAILED, see $OUTDIR/build.log"
    grep -E "error" "$OUTDIR/build.log" | head -20
    exit 1
fi
