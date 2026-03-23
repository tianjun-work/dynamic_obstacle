#pragma once

#include "IInferenceEngine.h"
#include <onnxruntime_cxx_api.h>
#include <memory>

namespace infer_api {

class OnnxInferenceEngine : public IInferenceEngine {
public:
    OnnxInferenceEngine(const std::string& model_path);
    vision_algo::Status Infer(
        const std::vector<float>& input,
        const std::vector<int64_t>& input_shape,
        std::vector<float>* output) override;
private:
    Ort::Env env_;
    Ort::SessionOptions sess_opts_;
    std::unique_ptr<Ort::Session> session_;
};

} // namespace infer_api
