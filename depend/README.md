# Dependencies

## ONNX Runtime
- Download: https://github.com/microsoft/onnxruntime/releases
- Install: Follow official guide for your platform (Linux/Windows/macOS)

## spdlog
- Download: https://github.com/gabime/spdlog
- Install: See https://github.com/gabime/spdlog#install

## OpenCV (optional, for image input)
- Download: https://opencv.org/releases/
- Install: https://docs.opencv.org/master/d7/d9f/tutorial_linux_install.html

### Cross-platform build
- All dependencies support Linux/Windows/macOS.
- Use CMake for cross-platform compilation.
- Set include/library paths in CMakeLists.txt or via environment variables.

### Example CMake usage
- For ONNX Runtime: set CMAKE_PREFIX_PATH or -DONNXRUNTIME_DIR
- For spdlog/OpenCV: use find_package or set paths manually
