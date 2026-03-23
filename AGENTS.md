# AGENTS.md

Repository guidance for coding agents in `demonnx`.
Prefer this file over generic defaults.

---

## 1) Project Overview

- Language: C++17
- Build system: CMake
- Targets:
  - `vision_algo` (shared library)
  - `run_inference` (executable)
- Core dependencies (under `depend/ubuntu`): spdlog, OpenCV, ONNX Runtime, nlohmann_json

---

## 2) Build / Install / Run / Test

Use repository root unless noted.

### 2.1 Build (recommended)

```bash
mkdir -p build_ubuntu
cd build_ubuntu
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
```

Equivalent style:

```bash
mkdir -p build_ubuntu
cd build_ubuntu
cmake ..
cmake --build . --config Release
```

### 2.2 Clean rebuild

```bash
rm -rf build_ubuntu
mkdir -p build_ubuntu
cd build_ubuntu
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j
```

### 2.3 Install

```bash
cd build_ubuntu
cmake --install .
```

Install output: `build_ubuntu/output`.

### 2.4 Run

```bash
cd build_ubuntu
./run_inference <path-to-model.onnx> [image-folder] [config-path]
```

### 2.5 Single test / smoke test (important)

No dedicated unit-test target exists currently. Use this as canonical single-test/smoke test:

```bash
cd build_ubuntu
./run_inference test_model.onnx test_images/ config.json
```

If those assets are unavailable, use any valid model + image folder.

### 2.6 Dependency bootstrap (if needed)

```bash
./depend/download_src.sh
./depend/build_ubuntu.sh
```

### 2.7 Lint / static analysis

```bash
clang-format -i src/**/*.cpp include/**/*.h
cppcheck src/**/*.cpp include/**/*.h
```

---

## 3) Code Style Guidelines

### 3.1 Includes and headers

- Use `#pragma once` in headers.
- Project headers use quotes, e.g. `"core/LogMacros.h"`.
- Stdlib/third-party headers use angle brackets.
- In `.cpp`, include project headers first, then stdlib/third-party.

### 3.2 Formatting

- 4-space indentation, no tabs.
- Opening brace on same line for functions/classes.
- Keep lines readable (~120 chars practical target).

### 3.3 Naming

- Types/classes/structs: `PascalCase`
- Functions/methods: follow local style (public APIs already use `PascalCase`)
- Variables: keep surrounding style; private members commonly end with `_`
- Macros/constants: `UPPER_CASE`
- Namespaces: lowercase (`vision_algo`, `infer_api`)

Keep consistency with the file you are editing; avoid global renames unless requested.

### 3.4 Types and ownership

- Prefer STL containers and RAII.
- Use `std::unique_ptr` for owning polymorphic resources.
- Use `const&` for non-trivial inputs.
- Use explicit casts (`static_cast`) where conversion intent matters.

### 3.5 Error handling

- Use `vision_algo::Status` + `ErrorCode` for runtime/public-path errors.
- Use `Status::OK()` and `Status::Error(...)` consistently.
- Avoid exceptions for normal API control flow.
- Convert boundary exceptions to `Status` with actionable messages.

### 3.6 Logging

Use `include/core/LogMacros.h` macros:

- `LOG_INIT(name, path, level, max_log_size_mb, max_log_files)`
- `LOG_TRACE`, `LOG_DEBUG`, `LOG_INFO`, `LOG_WARNING`, `LOG_ERROR`, `LOG_FATAL`

Notes:

- Logging is spdlog-backed and includes source location.
- `LOG_FATAL` terminates process; use only for unrecoverable failures.

### 3.7 Config and validation

- Runtime config parsing/validation lives in:
  - `src/vision_algo/internal/VisionRuntimeConfig.h`
  - `src/vision_algo/VisionRuntimeConfig.cpp`
- Keep validation errors specific and user-actionable.
- Supported `log.level`: `trace`, `debug`, `info`, `warn|warning`, `error`, `critical`, `off`.

---

## 4) Agent Workflow

- Read relevant existing files before editing.
- Prefer surgical changes; avoid broad refactors unless explicitly requested.
- After changes, run at least:
  1) build (`cmake` + `make`)
  2) one `run_inference` smoke run
- If config/runtime behavior changes, test both success and fallback paths.

---

## 5) Cursor / Copilot Rules

- `.github/copilot-instructions.md` exists and is currently empty.
- `.cursorrules` not found.
- `.cursor/rules/` not found.

If these files are added later, update this AGENTS.md accordingly.
