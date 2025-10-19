#!/bin/bash

# Pixel-Well Build Script
# This script builds the project using CMake and Ninja

set -e  # Exit on any error

echo "Building Pixel-Well..."

# Create build directory if it doesn't exist
mkdir -p build
cd build

# Configure with CMake
echo "Configuring with CMake..."
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release ..

# Build the project
echo "Building with Ninja..."
ninja

echo "Build complete! Executable: ./build/pixelwell"
echo "Run with: ./build/pixelwell"
