#pragma once

#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include <utility>

namespace infer_api {

struct Tensor {
    std::vector<float> data;
    std::vector<int64_t> shape;
    
    Tensor() = default;
    Tensor(const std::vector<float>& d, const std::vector<int64_t>& s) 
        : data(d), shape(s) {}
    
    size_t Size() const {
        size_t size = 1;
        for (auto dim : shape) size *= dim;
        return size;
    }
};

struct Image {
    int width;
    int height;
    int channels;
    std::vector<uint8_t> data;
    
    Image() : width(0), height(0), channels(0) {}
    Image(int w, int h, int c, const std::vector<uint8_t>& d)
        : width(w), height(h), channels(c), data(d) {}
};

struct InferenceResult {
    bool success;
    std::string error_msg;
    Tensor output;
    
    static InferenceResult Success(const Tensor& out) {
        return {true, "", out};
    }
    static InferenceResult Error(const std::string& msg) {
        return {false, msg, {}};
    }
};

} // namespace infer_api

namespace vision_algo {

enum class ErrorCode : int {
    kOk = 0,
    kInvalidArgument = 1,
    kConfigParseError = 2,
    kConfigValidationError = 3,
    kModelLoadError = 4,
    kRuntimeError = 5,
    kNotRunning = 6,
    kAlreadyRunning = 7,
    kQueueError = 8
};

inline const char* ToString(ErrorCode code) {
    switch (code) {
        case ErrorCode::kOk:
            return "OK";
        case ErrorCode::kInvalidArgument:
            return "INVALID_ARGUMENT";
        case ErrorCode::kConfigParseError:
            return "CONFIG_PARSE_ERROR";
        case ErrorCode::kConfigValidationError:
            return "CONFIG_VALIDATION_ERROR";
        case ErrorCode::kModelLoadError:
            return "MODEL_LOAD_ERROR";
        case ErrorCode::kRuntimeError:
            return "RUNTIME_ERROR";
        case ErrorCode::kNotRunning:
            return "NOT_RUNNING";
        case ErrorCode::kAlreadyRunning:
            return "ALREADY_RUNNING";
        case ErrorCode::kQueueError:
            return "QUEUE_ERROR";
    }
    return "UNKNOWN";
}

struct Status {
    ErrorCode code = ErrorCode::kOk;
    std::string message;

    bool Ok() const { return code == ErrorCode::kOk; }

    static Status OK() { return {ErrorCode::kOk, ""}; }

    static Status Error(ErrorCode c, std::string msg) {
        return {c, std::move(msg)};
    }
};

} // namespace vision_algo
