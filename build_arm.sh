#!/bin/bash
set -e
BUILD_DIR=build_arm
mkdir -p $BUILD_DIR
cd $BUILD_DIR
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../denpend/arm_toolchain.cmake
make -j$(nproc)
