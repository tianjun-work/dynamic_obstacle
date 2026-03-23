#!/bin/bash
set -e

SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
DEPEND_SRC=$SCRIPT_DIR/src
DEPEND_INSTALL=$SCRIPT_DIR/ubuntu
BUILD_DIR=$SCRIPT_DIR/build_ubuntu

mkdir -p $DEPEND_INSTALL

echo "=== Building spdlog ==="
cd $DEPEND_SRC/spdlog
mkdir -p build && cd build
cmake .. -DCMAKE_INSTALL_PREFIX=$DEPEND_INSTALL/spdlog -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON
make -j$(nproc)
make install

# nlohmann_json (header-only, copy to install dir)
echo "=== Installing nlohmann_json ==="
mkdir -p $DEPEND_INSTALL/nlohmann_json
cp $DEPEND_SRC/nlohmann_json/json.hpp $DEPEND_INSTALL/nlohmann_json/

# Create nlohmann_json config
cat > $DEPEND_INSTALL/nlohmann_json/nlohmann_json-config.cmake << 'EOF'
include("${CMAKE_CURRENT_LIST_DIR}/nlohmann_jsonTargets.cmake")
EOF

cat > $DEPEND_INSTALL/nlohmann_json/nlohmann_jsonTargets.cmake << 'EOF'
add_library(nlohmann_json::nlohmann_json INTERFACE IMPORTED)
set_target_properties(nlohmann_json::nlohmann_json PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}"
)
EOF

# OpenCV
echo "=== Building OpenCV ==="
cd $DEPEND_SRC/opencv
mkdir -p build && cd build
cmake .. \
    -DCMAKE_INSTALL_PREFIX=$DEPEND_INSTALL/opencv \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_EXAMPLES=OFF \
    -DBUILD_TESTS=OFF \
    -DBUILD_PERF_TESTS=OFF \
    -DBUILD_DOCS=OFF \
    -DBUILD_opencv_apps=OFF \
    -DBUILD_opencv_java=OFF \
    -DBUILD_opencv_python=OFF \
    -DWITH_CUDA=OFF \
    -DWITH_QT=OFF \
    -DWITH_OPENGL=OFF \
    -DWITH_FFMPEG=OFF \
    -DBUILD_LIST=core,imgproc,imgcodecs
make -j$(nproc)
make install

# ONNX Runtime
# echo "=== Building ONNX Runtime ==="
# cd $DEPEND_SRC/onnxruntime
# ./build.sh
# mkdir -p build && cd build
# cmake .. \
#     -DCMAKE_INSTALL_PREFIX=$DEPEND_INSTALL \
#     -DCMAKE_BUILD_TYPE=Release \
#     -Donnxruntime_ENABLE_PROFILING=OFF \
#     -Donnxruntime_ENABLE_EXTENSIONS=OFF \
#     -Donnxruntime_BUILD_SHARED_LIB=OFF \
#     -Donnxruntime_BUILD_UNIT_TESTS=OFF \
#     -Donnxruntime_USE_PREINSTALLED_OPENVINO=OFF \
#     -Donnxruntime_USE_NSYNC=OFF \
#     -Donnxruntime_CUDNN_USE_STATIC_CUDA_LIB=OFF \
#     -Donnxruntime_USE_DNNL=OFF \
#     -Donnxruntime_USE_OPENMP=OFF \
#     -Donnxruntime_USE_TVM=OFF \
#     -Donnxruntime_USE_LLVM=OFF \
#     -Donnxruntime_USE_MIMALLOC=OFF \
#     -Donnxruntime_USE_JEMALLOC=OFF \
#     -Donnxruntime_ENABLE_MEMLEAK_CHECK=OFF \
#     -Donnxruntime_USE_EIGMANAGER=OFF \
#     -Donnxruntime_USE_NCCL=OFF \
#     -Donnxruntime_USE_DISTRIBUTED=OFF \
#     -Donnxruntime_USE_MPI=OFF \
#     -Donnxruntime_GCOV_COVERAGE=OFF \
#     -Donnxruntime_USE_ROCM=OFF \
#     -Donnxruntime_USE_XWIN=OFF \
#     -Donnxruntime_USE_CUDA=OFF
# make -j$(nproc)
# make install

echo "=== All dependencies installed to $DEPEND_INSTALL ==="
