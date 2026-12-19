#!/bin/bash

# This build script is used for off-target development only. The Yocto recipe
# at linux/meta-finitecore/recipes-compositor independently builds a target
# binary.

CORE_DISP_SDL2_SCALE=2

while [[ $# -gt 0 ]]; do
    case "$1" in
        --clean)
            rm -rf build
            shift
            ;;

        --disp-sdl2-scale)
            CORE_DISP_SDL2_SCALE=$2
            shift
            shift
            ;;

        *)
            echo "Unknown argument: $1" >&2
            exit 1
            ;;
    esac
done

echo "CORE_DISP_SDL2_SCALE=${CORE_DISP_SDL2_SCALE}"

cmake -S . -B build \
    -DCORE_SIM=1 \
    -DCORE_DISP_SDL2=1 \
    -DCORE_DISP_SDL2_SCALE=${CORE_DISP_SDL2_SCALE}

cmake --build build