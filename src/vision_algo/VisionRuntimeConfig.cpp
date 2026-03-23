#include "vision_algo/internal/VisionRuntimeConfig.h"

#include <exception>
#include <fstream>
#include <json.hpp>
#include <string>

namespace {

bool IsSupportedLogLevel(const std::string& level) {
    return level == "trace" || level == "debug" || level == "info" ||
           level == "warn" || level == "warning" || level == "error" ||
           level == "critical" || level == "off";
}

}

namespace vision_algo::internal {

Status ValidateVisionRuntimeConfig(const VisionRuntimeConfig& config) {
    if (config.input_shape.size() != 4) {
        return Status::Error(
            ErrorCode::kConfigValidationError,
            "model.input_shape must contain exactly 4 dimensions [N,C,H,W]");
    }

    for (size_t i = 0; i < config.input_shape.size(); ++i) {
        if (config.input_shape[i] <= 0) {
            return Status::Error(
                ErrorCode::kConfigValidationError,
                "model.input_shape contains non-positive dimension at index " + std::to_string(i));
        }
    }

    if (config.max_queue_size == 0) {
        return Status::Error(
            ErrorCode::kConfigValidationError,
            "runtime.max_queue_size must be greater than zero");
    }

    if (config.postprocessor_type.empty()) {
        return Status::Error(
            ErrorCode::kConfigValidationError,
            "runtime.postprocessor_type must not be empty");
    }

    if (!IsSupportedLogLevel(config.logging.level)) {
        return Status::Error(
            ErrorCode::kConfigValidationError,
            "log.level must be one of: trace, debug, info, warn, warning, error, critical, off");
    }

    return Status::OK();
}

Status ParseVisionRuntimeConfigFile(const std::string& config_path, VisionRuntimeConfig* config) {
    if (config == nullptr) {
        return Status::Error(ErrorCode::kInvalidArgument, "config output pointer is null");
    }

    if (config_path.empty()) {
        return Status::OK();
    }

    std::ifstream config_file(config_path);
    if (!config_file.is_open()) {
        return Status::Error(
            ErrorCode::kConfigParseError,
            "failed to open config file: " + config_path);
    }

    nlohmann::json json_config;
    try {
        config_file >> json_config;
    } catch (const std::exception& e) {
        return Status::Error(
            ErrorCode::kConfigParseError,
            std::string("failed to parse json from ") + config_path + ": " + e.what());
    }

    try {
        if (json_config.contains("model") && json_config["model"].contains("input_shape")) {
            const auto& shape_json = json_config["model"]["input_shape"];
            if (!shape_json.is_array() || shape_json.size() != 4) {
                return Status::Error(
                    ErrorCode::kConfigValidationError,
                    "model.input_shape must be an array of 4 integers [N,C,H,W]");
            }

            config->input_shape.clear();
            for (const auto& dim : shape_json) {
                config->input_shape.push_back(dim.get<int64_t>());
            }
        }

        if (json_config.contains("runtime")) {
            const auto& runtime_cfg = json_config["runtime"];
            if (runtime_cfg.contains("postprocessor_type")) {
                config->postprocessor_type = runtime_cfg["postprocessor_type"].get<std::string>();
            }
            if (runtime_cfg.contains("max_queue_size")) {
                config->max_queue_size = runtime_cfg["max_queue_size"].get<size_t>();
            }
        }

        if (json_config.contains("log")) {
            const auto& log_cfg = json_config["log"];
            if (log_cfg.contains("name")) {
                config->logging.name = log_cfg["name"].get<std::string>();
            }
            if (log_cfg.contains("path")) {
                config->logging.path = log_cfg["path"].get<std::string>();
            }
            if (log_cfg.contains("level")) {
                config->logging.level = log_cfg["level"].get<std::string>();
            }
            if (log_cfg.contains("max_log_size_mb")) {
                config->logging.max_log_size_mb = log_cfg["max_log_size_mb"].get<int>();
            }
            if (log_cfg.contains("max_log_files")) {
                config->logging.max_log_files = log_cfg["max_log_files"].get<int>();
            }
        }
    } catch (const std::exception& e) {
        return Status::Error(
            ErrorCode::kConfigParseError,
            std::string("invalid config value in ") + config_path + ": " + e.what());
    }

    return ValidateVisionRuntimeConfig(*config);
}

}
