#include "vision_algo/vision_algo.h"
#include "interface/InferencePipelineFactory.h"
#include "interface/IInferencePipelineCallback.h"
#include "vision_algo/internal/VisionRuntimeConfig.h"
#include "core/LogMacros.h"
#include <memory>
#include <string>
#include <utility>

namespace vision_algo {

class VisionAlgoImpl {
public:
    VisionAlgoImpl(const std::string& model_path, RuntimeOptions options)
        : model_path_(model_path),
          options_(std::move(options)),
          last_status_(Status::OK()) {
        last_status_ = Initialize();
    }

    Status RegisterCallback(std::function<void(const std::string&)> cb) {
        if (!pipeline_) {
            const auto status = Status::Error(ErrorCode::kRuntimeError, "pipeline is not initialized");
            UpdateStatus(status);
            return status;
        }
        const auto status = pipeline_->RegisterCallback(std::move(cb));
        UpdateStatus(status);
        return status;
    }

    Status FeedData(const cv::Mat& image) {
        if (!pipeline_) {
            const auto status = Status::Error(ErrorCode::kRuntimeError, "pipeline is not initialized");
            UpdateStatus(status);
            return status;
        }
        const auto status = pipeline_->FeedData(image);
        UpdateStatus(status);
        return status;
    }

    Status Run() {
        if (!pipeline_) {
            const auto status = Status::Error(ErrorCode::kRuntimeError, "pipeline is not initialized");
            UpdateStatus(status);
            return status;
        }
        const auto status = pipeline_->Run();
        UpdateStatus(status);
        return status;
    }

    Status Stop() {
        if (!pipeline_) {
            const auto status = Status::Error(ErrorCode::kRuntimeError, "pipeline is not initialized");
            UpdateStatus(status);
            return status;
        }
        const auto status = pipeline_->Stop();
        UpdateStatus(status);
        return status;
    }

    Status GetLastStatus() const {
        return last_status_;
    }

private:
    Status Initialize() {
        if (model_path_.empty()) {
            return Status::Error(ErrorCode::kInvalidArgument, "model_path must not be empty");
        }

        internal::VisionRuntimeConfig parsed_config;
        const auto parse_status = internal::ParseVisionRuntimeConfigFile(options_.config_path, &parsed_config);
        if (!parse_status.Ok()) {
            if (options_.strict_config) {
                return parse_status;
            }
            LOG_WARNING << "Config parse failed, fallback to defaults: " << parse_status.message;
        }

        if (options_.max_queue_size > 0) {
            parsed_config.max_queue_size = options_.max_queue_size;
        }

        const auto validate_status = internal::ValidateVisionRuntimeConfig(parsed_config);
        if (!validate_status.Ok()) {
            return validate_status;
        }

        const auto pipeline_status = infer_api::CreateInferencePipelineCallback(
            model_path_,
            parsed_config.input_shape,
            parsed_config.postprocessor_type,
            parsed_config.max_queue_size,
            &pipeline_);
        if (!pipeline_status.Ok()) {
            return pipeline_status;
        }

        LOG_INFO << "VisionAlgo initialized, version=" << VisionAlgo::Version()
                         << ", input_shape=[" << parsed_config.input_shape[0] << ","
                         << parsed_config.input_shape[1] << ","
                         << parsed_config.input_shape[2] << ","
                         << parsed_config.input_shape[3] << "]"
                         << ", postprocessor_type=" << parsed_config.postprocessor_type
                         << ", max_queue_size=" << parsed_config.max_queue_size;

        return Status::OK();
    }

    void UpdateStatus(const Status& status) {
        if (!status.Ok()) {
            LOG_ERROR << "[" << ToString(status.code) << "] " << status.message;
        }
        last_status_ = status;
    }

    std::string model_path_;
    RuntimeOptions options_;
    std::unique_ptr<infer_api::IInferencePipelineCallback> pipeline_;
    Status last_status_;
};

VisionAlgo::VisionAlgo(const std::string& model_path, const std::string& config_path)
    : impl_(std::make_unique<VisionAlgoImpl>(model_path, RuntimeOptions{config_path, 8, true})) {}

VisionAlgo::VisionAlgo(const std::string& model_path, const RuntimeOptions& options)
    : impl_(std::make_unique<VisionAlgoImpl>(model_path, options)) {}

VisionAlgo::~VisionAlgo() = default;

Status VisionAlgo::RegisterCallback(std::function<void(const std::string&)> cb) {
    return impl_->RegisterCallback(std::move(cb));
}

Status VisionAlgo::FeedData(const cv::Mat& image) {
    return impl_->FeedData(image);
}

Status VisionAlgo::Run() {
    return impl_->Run();
}

Status VisionAlgo::Stop() {
    return impl_->Stop();
}

Status VisionAlgo::GetLastStatus() const {
    return impl_->GetLastStatus();
}

const char* VisionAlgo::Version() {
    return "1.1.0";
}

}  // namespace vision_algo
