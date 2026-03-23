#include "interface/InferencePipelineFactory.h"

#include "interface/IInferencePipelineCallback.h"
#include "interface/InferencePipelineCallback.h"

#include <exception>
#include <memory>
#include <string>

namespace infer_api {

vision_algo::Status CreateInferencePipelineCallback(
    const std::string& model_path,
    const std::vector<int64_t>& input_shape,
    const std::string& postprocessor_type,
    size_t max_queue_size,
    std::unique_ptr<IInferencePipelineCallback>* pipeline) {
    if (pipeline == nullptr) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "pipeline output pointer is null");
    }

    try {
        *pipeline = std::make_unique<InferencePipelineCallback>(
            model_path,
            input_shape,
            postprocessor_type,
            max_queue_size);
        return vision_algo::Status::OK();
    } catch (const std::exception& e) {
        pipeline->reset();
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kModelLoadError,
            std::string("failed to initialize inference pipeline: ") + e.what());
    }
}

}
