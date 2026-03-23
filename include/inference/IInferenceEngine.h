#pragma once

#include "common/Types.h"

#include <cstdint>
#include <vector>
#include <string>
#include <memory>

namespace infer_api {

class IInferenceEngine {
public:
    virtual ~IInferenceEngine() = default;
    virtual vision_algo::Status Infer(
        const std::vector<float>& input,
        const std::vector<int64_t>& input_shape,
        std::vector<float>* output) = 0;
};

} // namespace infer_api
