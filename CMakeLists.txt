cmake_minimum_required(VERSION 3.14)
project(demonnx LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64" OR CMAKE_SYSTEM_NAME STREQUAL "ARM")
    set(DEPEND_DIR ${CMAKE_SOURCE_DIR}/depend/arm)
else()
    set(DEPEND_DIR ${CMAKE_SOURCE_DIR}/depend/ubuntu)
endif()

find_package(spdlog REQUIRED PATHS ${DEPEND_DIR}/spdlog)
find_package(nlohmann_json REQUIRED PATHS ${DEPEND_DIR}/nlohmann_json)
find_package(OpenCV REQUIRED PATHS ${DEPEND_DIR}/opencv NO_DEFAULT_PATH)

set(NLOHMANN_JSON_INCLUDE_DIR ${DEPEND_DIR}/nlohmann_json)
set(ONNXRUNTIME_INCLUDE_DIR ${DEPEND_DIR}/onnxruntime/include)
set(ONNXRUNTIME_LIB_DIR ${DEPEND_DIR}/onnxruntime/lib)

set(VISION_ALGO_PREPROCESS_SRCS
    src/preprocess/ImageFolderReader.cpp
    src/preprocess/ImageQueuePreprocessor.cpp
)

set(VISION_ALGO_INFERENCE_SRCS
    src/inference/OnnxInferenceEngine.cpp
)

set(VISION_ALGO_INTERFACE_SRCS
    src/interface/InferencePipelineCallback.cpp
    src/interface/InferencePipelineFactory.cpp
)

set(VISION_ALGO_RUNTIME_SRCS
    src/vision_algo/VisionRuntimeConfig.cpp
    src/vision_algo/vision_algo.cpp
)

add_library(vision_algo SHARED
    ${VISION_ALGO_PREPROCESS_SRCS}
    ${VISION_ALGO_INFERENCE_SRCS}
    ${VISION_ALGO_INTERFACE_SRCS}
    ${VISION_ALGO_RUNTIME_SRCS}
)
target_include_directories(vision_algo PUBLIC 
    ${CMAKE_SOURCE_DIR}/include
    PRIVATE ${CMAKE_SOURCE_DIR}/src
    ${ONNXRUNTIME_INCLUDE_DIR}
    ${NLOHMANN_JSON_INCLUDE_DIR}
)
target_link_libraries(vision_algo PUBLIC 
    spdlog::spdlog 
    opencv_core opencv_imgproc opencv_imgcodecs
    ${ONNXRUNTIME_LIB_DIR}/libonnxruntime.so.1.16.3
    pthread
)

add_executable(run_inference main.cpp)
target_include_directories(run_inference PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(run_inference PRIVATE vision_algo)

set(CMAKE_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/output)

install(TARGETS vision_algo LIBRARY DESTINATION lib)
install(FILES 
    ${CMAKE_SOURCE_DIR}/include/interface/Callback.h
    ${CMAKE_SOURCE_DIR}/include/vision_algo/vision_algo.h
    ${CMAKE_SOURCE_DIR}/include/common/Types.h
    DESTINATION include)
