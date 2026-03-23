# ONNX Runtime

- Recommended Version: v1.16.3 or later
- Download: https://github.com/microsoft/onnxruntime/releases/tag/v1.16.3
- Install: Follow official guide for your platform
- CMake usage:
```
find_package(ONNXRuntime REQUIRED CONFIG)
target_link_libraries(your_target PRIVATE ONNXRuntime::onnxruntime)
```
