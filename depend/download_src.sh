#!/bin/bash
set -e

DEPEND_SRC=$(dirname "$(readlink -f "$0")")/src
mkdir -p $DEPEND_SRC
cd $DEPEND_SRC

# spdlog
if [ ! -d "spdlog" ]; then
    git clone --branch v1.11.0 --depth 1 https://github.com/gabime/spdlog.git
fi

# nlohmann_json (header-only, download single file)
# if [ ! -f "nlohmann_json/json.hpp" ]; then
#     mkdir -p nlohmann_json
#     curl -L https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp -o nlohmann_json/json.hpp
# fi

# OpenCV
# if [ ! -d "opencv" ]; then
#     git clone --branch 4.8.0 --depth 1 --recursive https://gitcode.com/gh_mirrors/opencv31/opencv.git
# fi

# ONNX Runtime
if [ ! -d "onnxruntime" ]; then
    git clone --branch rel-1.16.3 --depth 1 --recursive https://atomgit.com/GitHub_Trending/on/onnxruntime.git
fi

echo "Dependencies downloaded to $DEPEND_SRC"
