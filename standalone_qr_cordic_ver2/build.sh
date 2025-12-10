#!/bin/bash
#
# Build script for qr_fx18_14.cpp (standalone fixed-point QR demo)
#
# Usage:
#   ./build.sh           # Build release version
#   ./build.sh debug     # Build debug version (asan+ubsan)
#   ./build.sh clean     # Remove build artifacts
#

set -e

# Select compiler
if [[ "$OSTYPE" == "darwin"* ]]; then
    CXX=${CXX:-clang++}
else
    CXX=${CXX:-g++}
fi

SOURCES="qr_fx18_14.cpp"
OUTPUT="qr_fx18_14"

CXXFLAGS_COMMON="-std=c++17 -Wall -Wextra"
CXXFLAGS_RELEASE="-O3 -DNDEBUG"
CXXFLAGS_DEBUG="-g -O0 -fsanitize=address,undefined"

build_release() {
    echo "Building release version..."
    $CXX $CXXFLAGS_COMMON $CXXFLAGS_RELEASE $SOURCES -o $OUTPUT
    echo "Built: $OUTPUT"
}

build_debug() {
    echo "Building debug version..."
    $CXX $CXXFLAGS_COMMON $CXXFLAGS_DEBUG $SOURCES -o ${OUTPUT}_debug
    echo "Built: ${OUTPUT}_debug"
}

clean() {
    echo "Cleaning..."
    rm -f $OUTPUT ${OUTPUT}_debug
    echo "Cleaned."
}

case "${1:-release}" in
    release)
        build_release
        ;;
    debug)
        build_debug
        ;;
    clean)
        clean
        ;;
    *)
        echo "Usage: $0 [release|debug|clean]"
        exit 1
        ;;
esac


