# nlohmann/json

- Recommended Version: v3.11.2 or later
- Download: https://github.com/nlohmann/json/releases/tag/v3.11.2
- Install: Header-only, just copy `json.hpp` to your project or use CMake:

```
# CMakeLists.txt
find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE nlohmann_json::nlohmann_json)
```

- Usage: `#include <nlohmann/json.hpp>`
