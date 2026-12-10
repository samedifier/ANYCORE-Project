#!/bin/bash
set -e

# ./compile.sh          -> build/anycore256.so  (Linux, gcc)
# ./compile.sh windows  -> build/anycore256.dll (Windows x64, cross-compiled with mingw-w64)

CORE_INCLUDE="ANYCORE256/include"
CORE_SRC="ANYCORE256/src"

EXTRA_INCLUDE="ANYCORE256/"

if [ "$1" = "windows" ]; then
    CC=${CC:-x86_64-w64-mingw32-gcc}
    CORE_OUT="./build/anycore256.dll"
    PLATFORM_FLAGS="-static-libgcc"
else
    CC=${CC:-gcc}
    CORE_OUT="./build/anycore256.so"
    PLATFORM_FLAGS="-fPIC"
fi

rm -rf build; mkdir build;

$CC -shared $PLATFORM_FLAGS \
    $CORE_SRC/anycore.c \
    $CORE_SRC/anycore_scene_manager.c \
    $CORE_SRC/anycore_transform_manager.c \
    $CORE_SRC/anycore_vertex_manager.c \
    $CORE_SRC/anycore_app_manager.c \
    -I$CORE_INCLUDE \
    -I$EXTRA_INCLUDE \
    -Wall -O3 \
    -o $CORE_OUT

echo "done"
