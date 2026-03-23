#pragma once

#include "common/Types.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vision_algo::internal {

struct LoggingConfig {
    std::string name = "demonnx";
    std::string path = "./logs";
    std::string level = "info";
    int max_log_size_mb = 10;
    int max_log_files = 5;
};

struct VisionRuntimeConfig {
    std::vector<int64_t> input_shape = {1, 3, 224, 224};
    std::string postprocessor_type = "argmax";
    size_t max_queue_size = 8;
    LoggingConfig logging;
};

Status ValidateVisionRuntimeConfig(const VisionRuntimeConfig& config);
Status ParseVisionRuntimeConfigFile(const std::string& config_path, VisionRuntimeConfig* config);

}
