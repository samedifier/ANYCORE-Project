#!/bin/bash
set -e

# ./compile.sh          -> build/anycore256.so  (Linux, gcc)
# ./compile.sh windows  -> build/anycore256.dll (Windows x64, cross-compiled with mingw-w64)
# ANYCORE_SPACE=2 ./compile.sh [windows] -> build/anycore256_2d.so / .dll (SPACE_2D: 2D transforms)

CORE_INCLUDE="ANYCORE256/include"
CORE_SRC="ANYCORE256/src"

EXTRA_INCLUDE="ANYCORE256/"

SUFFIX=""; SPACE_FLAGS=""
if [ "${ANYCORE_SPACE:-3}" = "2" ]; then SUFFIX="_2d"; SPACE_FLAGS="-DSPACE=SPACE_2D"; fi

if [ "$1" = "windows" ]; then
    CC=${CC:-x86_64-w64-mingw32-gcc}
    CORE_OUT="./build/anycore256$SUFFIX.dll"
    PLATFORM_FLAGS="-static-libgcc"
else
    CC=${CC:-gcc}
    CORE_OUT="./build/anycore256$SUFFIX.so"
    PLATFORM_FLAGS="-fPIC"
fi

mkdir -p build; rm -f "$CORE_OUT"   # only this output: the 2D / 3D and Linux / Windows builds sit side by side

$CC -shared $PLATFORM_FLAGS \
    $CORE_SRC/anycore.c \
    $CORE_SRC/anycore_scene_manager.c \
    $CORE_SRC/anycore_transform_manager.c \
    $CORE_SRC/anycore_vertex_manager.c \
    $CORE_SRC/anycore_app_manager.c \
    -I$CORE_INCLUDE \
    -I$EXTRA_INCLUDE \
    -Wall -O3 $SPACE_FLAGS \
    -o $CORE_OUT

echo "done"
