# OpenCV

- Recommended Version: 4.8.0 or later
- Download: https://github.com/opencv/opencv/releases/tag/4.8.0
- Install: https://docs.opencv.org/master/d7/d9f/tutorial_linux_install.html
- CMake usage:
```
find_package(OpenCV REQUIRED)
target_link_libraries(your_target PRIVATE ${OpenCV_LIBS})
target_include_directories(your_target PRIVATE ${OpenCV_INCLUDE_DIRS})
```
