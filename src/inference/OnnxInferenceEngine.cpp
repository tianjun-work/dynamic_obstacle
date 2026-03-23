#include "inference/OnnxInferenceEngine.h"

#include "core/LogMacros.h"
#include <exception>
#include <stdexcept>

namespace infer_api {

OnnxInferenceEngine::OnnxInferenceEngine(const std::string& model_path)
    : env_(ORT_LOGGING_LEVEL_WARNING, "demonnx"), sess_opts_() {
    sess_opts_.SetIntraOpNumThreads(1);
    sess_opts_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
    OrtStatus* cuda_status = OrtSessionOptionsAppendExecutionProvider_CUDA(sess_opts_, 0);
    if (cuda_status != nullptr) {
        const char* message = Ort::GetApi().GetErrorMessage(cuda_status);
        const std::string error_message =
            message == nullptr ? "failed to enable CUDA execution provider" : message;
        Ort::GetApi().ReleaseStatus(cuda_status);
        LOG_WARNING << "CUDA execution provider unavailable, falling back to CPU: "
                            << error_message;
    }
    session_ = std::make_unique<Ort::Session>(env_, model_path.c_str(), sess_opts_);
}

vision_algo::Status OnnxInferenceEngine::Infer(
    const std::vector<float>& input,
    const std::vector<int64_t>& input_shape,
    std::vector<float>* output) {
    if (output == nullptr) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "output pointer must not be null");
    }

    if (input_shape.empty()) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "input shape is empty");
    }

    size_t expected_size = 1;
    for (const auto dim : input_shape) {
        if (dim <= 0) {
            return vision_algo::Status::Error(
                vision_algo::ErrorCode::kInvalidArgument,
                "input shape contains non-positive dimension");
        }
        expected_size *= static_cast<size_t>(dim);
    }

    if (input.size() != expected_size) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "input tensor size does not match shape");
    }

    try {
        Ort::MemoryInfo mem_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
            mem_info,
            const_cast<float*>(input.data()),
            input.size(),
            input_shape.data(),
            input_shape.size());

        const char* input_names[] = {"input"};
        const char* output_names[] = {"output"};

        auto output_tensors = session_->Run(
            Ort::RunOptions{nullptr},
            input_names,
            &input_tensor,
            1,
            output_names,
            1);
        if (output_tensors.empty()) {
            return vision_algo::Status::Error(
                vision_algo::ErrorCode::kRuntimeError,
                "no outputs from model");
        }

        Ort::Value& out = output_tensors[0];
        float* out_ptr = out.GetTensorMutableData<float>();
        Ort::TypeInfo type_info = out.GetTypeInfo();
        auto tensor_info = type_info.GetTensorTypeAndShapeInfo();
        std::vector<int64_t> out_shape = tensor_info.GetShape();
        size_t out_size = 1;
        for (const auto dim : out_shape) {
            out_size *= static_cast<size_t>(dim > 0 ? dim : 1);
        }

        output->assign(out_ptr, out_ptr + out_size);
        return vision_algo::Status::OK();
    } catch (const Ort::Exception& e) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kRuntimeError,
            std::string("onnxruntime inference failed: ") + e.what());
    } catch (const std::exception& e) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kRuntimeError,
            std::string("inference failed: ") + e.what());
    }
}

} // namespace infer_api
