#!/bin/bash

OUT_NAME="gmsv_template_linux.dll"
OUT_DIR="build"

FLAGS="-shared -m32 -fPIC --std=c++23"
INCLUDE="-Isrc -Isrc/resolver -Isrc/helpers"
COMPILE="src/*.cpp src/resolver/*.cpp"

if [ $1 == "debug" ]; then
    mkdir -p "$OUT_DIR/debug"
    bear --output $OUT_DIR/debug/compile_commands.json -- g++ -g -O0 -fno-omit-frame-pointer $FLAGS $INCLUDE $COMPILE -o $OUT_DIR/debug/$OUT_NAME
    exit 0
elif [ $1 == "release" ]; then
    mkdir -p $OUT_DIR/release
    bear --output $OUT_DIR/release/compile_commands.json -- g++ -O3 $FLAGS $INCLUDE $COMPILE -o $OUT_DIR/release/$OUT_NAME
    exit 0
elif [ $1 == "releasewithsymbols" ]; then
    mkdir -p $OUT_DIR/releasewithsymbols
    bear --output $OUT_DIR/releasewithsymbols/compile_commands.json -- g++ -g -O2 -fno-omit-frame-pointer $FLAGS $INCLUDE $COMPILE -o $OUT_DIR/releasewithsymbols/$OUT_NAME
    exit 0
fi