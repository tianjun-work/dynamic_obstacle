# demonnx - VisionAlgo Shared Library

该项目提供一个对外共享库 `vision_algo.so`，用于图像推理流水线。对外仅安装三份头文件：

- `include/interface/Callback.h`
- `include/vision_algo/vision_algo.h`
- `include/common/Types.h`

## 构建

```bash
mkdir -p build_ubuntu
cd build_ubuntu
cmake ..
cmake --build . --config Release
```

产物：

- 共享库：`build_ubuntu/libvision_algo.so`

## 安装

```bash
cd build_ubuntu
cmake --install .
```

安装目录：`build_ubuntu/output`

- `lib/libvision_algo.so`
- `include/Callback.h`
- `include/vision_algo.h`
- `include/Types.h`

## 运行示例

```bash
./run_inference <path-to-model.onnx> [image-folder] [config-path]
```

- `image-folder` 可选，传入目录时按图片文件推理。
- 不传 `image-folder` 时默认打开摄像头推理。
- `config-path` 可选，默认 `config.json`。

## 配置文件

### 示例

```json
{
  "log": {
    "name": "demonnx",
    "path": "./logs",
    "level": "info",
    "max_log_size_mb": 10,
    "max_log_files": 5
  },
  "model": {
    "input_shape": [1, 3, 224, 224]
  },
  "runtime": {
    "postprocessor_type": "argmax",
    "max_queue_size": 8
  }
}
```

### 字段说明

- `model.input_shape`: 必填/推荐，格式 `[N,C,H,W]`，均为正整数。
- `runtime.postprocessor_type`: 当前支持 `argmax`。
- `runtime.max_queue_size`: 输入队列上限，需大于 0。
- `log.*`: 日志配置，供主程序初始化 spdlog。
- `log.level`: 日志级别，支持 `trace` / `debug` / `info` / `warn` / `warning` / `error` / `critical` / `off`。

## 对外接口设计

`VisionAlgo`（见 `include/vision_algo/vision_algo.h`）提供：

- 生命周期：`Run` / `Stop`
- 数据输入：`FeedData(const cv::Mat&)`
- 回调注册：`RegisterCallback`
- 状态查询：`GetLastStatus`
- 版本查询：`Version`

所有关键接口返回 `vision_algo::Status`，通过 `ErrorCode` 提供统一错误语义。

## 错误码

定义位于 `include/common/Types.h`：

- `kOk`
- `kInvalidArgument`
- `kConfigParseError`
- `kConfigValidationError`
- `kModelLoadError`
- `kRuntimeError`
- `kNotRunning`
- `kAlreadyRunning`
- `kQueueError`

## 行业化改造点

- 统一错误模型（`Status + ErrorCode`），替代仅日志报错。
- 配置中心化并支持扩展（`model`、`runtime`、`log`）。
- 推理入口统一通过 `VisionAlgo`，隔离内部流水线实现。
- 运行时诊断增强：初始化参数、错误码与失败原因都有日志记录。
- 对外安装面最小化：仅共享库 + 三个公共头。
