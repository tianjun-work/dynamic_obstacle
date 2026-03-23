#pragma once

#include "common/Types.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace infer_api {

class IInferencePipelineCallback;

vision_algo::Status CreateInferencePipelineCallback(
    const std::string& model_path,
    const std::vector<int64_t>& input_shape,
    const std::string& postprocessor_type,
    size_t max_queue_size,
    std::unique_ptr<IInferencePipelineCallback>* pipeline);

}
