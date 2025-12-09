#!/bin/bash
#
# Build script for standalone CORDIC and QR decomposition
#
# This builds a self-contained executable with no external dependencies
# beyond the C++ standard library.
#
# Usage:
#   ./build.sh           # Build release version
#   ./build.sh debug     # Build debug version
#   ./build.sh clean     # Clean build artifacts
#

set -e

# Detect OS for compiler flags
if [[ "$OSTYPE" == "darwin"* ]]; then
    CXX=${CXX:-clang++}
else
    CXX=${CXX:-g++}
fi

# Source files
SOURCES="main.cpp cordic.cpp qr2x2.cpp"
OUTPUT="qr_cordic_test"

# Compiler flags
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

