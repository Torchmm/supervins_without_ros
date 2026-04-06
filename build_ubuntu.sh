#!/bin/bash
# SuperVINS Ubuntu Build Script
# Usage: ./build_ubuntu.sh [ONNXRUNTIME_ROOTDIR]

set -e

echo "========================================"
echo "SuperVINS Ubuntu Build Script"
echo "========================================"
echo

# Check if ONNXRUNTIME_ROOTDIR is provided
if [ -z "$1" ]; then
    if [ -z "$ONNXRUNTIME_ROOTDIR" ]; then
        echo "ERROR: ONNXRUNTIME_ROOTDIR not set!"
        echo "Usage: ./build_ubuntu.sh <path_to_onnxruntime>"
        echo "Or set environment variable: export ONNXRUNTIME_ROOTDIR=<path>"
        exit 1
    fi
    ONNX_DIR=$ONNXRUNTIME_ROOTDIR
else
    ONNX_DIR=$1
fi

echo "ONNX Runtime: $ONNX_DIR"
echo

# Create build directory
mkdir -p build
cd build

echo "Configuring CMake..."
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DONNXRUNTIME_ROOTDIR="$ONNX_DIR"

if [ $? -ne 0 ]; then
    echo
    echo "ERROR: CMake configuration failed!"
    echo "Please ensure all dependencies are installed."
    echo "See BUILD.md for instructions."
    cd ..
    exit 1
fi

echo
echo "Building SuperVINS..."
make -j$(nproc)

if [ $? -ne 0 ]; then
    echo
    echo "ERROR: Build failed!"
    cd ..
    exit 1
fi

echo
echo "========================================"
echo "Build Successful!"
echo "========================================"
echo "Executable: build/supervins"
echo
echo "Usage:"
echo "  ./build/supervins <config_file> <data_directory>"
echo
echo "Example:"
echo "  ./build/supervins config/euroc/euroc_mono_imu_config.yaml /data/EUROC/V2_01_easy/mav0"
echo

cd ..
