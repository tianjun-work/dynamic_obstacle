#include "interface/InferencePipelineCallback.h"
#include "inference/OnnxInferenceEngine.h"
#include "postprocess/ArgmaxPostprocessor.h"
#include <chrono>
#include "core/LogMacros.h"
#include <opencv2/opencv.hpp>
#include <sstream>
#include <stdexcept>

namespace infer_api {

InferencePipelineCallback::InferencePipelineCallback(
    const std::string& model_path,
    const std::vector<int64_t>& input_shape,
    const std::string& postprocessor_type,
    size_t max_queue_size)
    : running_(false),
      input_shape_(input_shape),
      input_channels_(3),
      input_height_(224),
      input_width_(224),
      max_queue_size_(max_queue_size),
      last_status_(vision_algo::Status::OK()) {
    const auto shape_status = ValidateInputShape(input_shape);
    if (!shape_status.Ok()) {
        throw std::invalid_argument(shape_status.message);
    }
    if (max_queue_size_ == 0) {
        throw std::invalid_argument("max_queue_size must be greater than zero");
    }

    input_channels_ = static_cast<int>(input_shape_[1]);
    input_height_ = static_cast<int>(input_shape_[2]);
    input_width_ = static_cast<int>(input_shape_[3]);

    engine_ = std::make_unique<OnnxInferenceEngine>(model_path);
    if (postprocessor_type == "argmax") {
        postprocessor_ = std::make_unique<ArgmaxPostprocessor>();
    } else {
        throw std::invalid_argument("unsupported postprocessor_type: " + postprocessor_type);
    }

    LOG_INFO << "Pipeline initialized, input_shape=["
                     << input_shape_[0] << "," << input_shape_[1] << ","
                     << input_shape_[2] << "," << input_shape_[3] << "]"
                     << ", postprocessor_type=" << postprocessor_type
                     << ", max_queue_size=" << max_queue_size_;
}

InferencePipelineCallback::~InferencePipelineCallback() {
    (void)Stop();
}

void InferencePipelineCallback::RunWithCallback(const std::string& input, InferenceCallback cb) {
    if (input.empty()) {
        if (cb) {
            cb("error: empty input path");
        }
        return;
    }

    cv::Mat image = cv::imread(input);
    if (image.empty()) {
        if (cb) {
            cb("error: failed to read image at " + input);
        }
        return;
    }

    std::vector<float> preprocessed;
    const auto preprocess_status = ConvertToCHW(image, &preprocessed);
    if (!preprocess_status.Ok()) {
        if (cb) {
            cb(std::string("error: ") + preprocess_status.message);
        }
        return;
    }

    std::vector<float> output;
    const auto infer_status = engine_->Infer(preprocessed, input_shape_, &output);
    if (!infer_status.Ok()) {
        if (cb) {
            cb(std::string("error: ") + infer_status.message);
        }
        return;
    }

    const auto result = postprocessor_->Process(output);
    if (cb) {
        cb(result);
    }
}

vision_algo::Status InferencePipelineCallback::RegisterCallback(InferenceCallback cb) {
    if (!cb) {
        const auto status = vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "callback must not be null");
        UpdateStatus(status);
        return status;
    }
    callback_ = std::move(cb);
    const auto status = vision_algo::Status::OK();
    UpdateStatus(status);
    return status;
}

vision_algo::Status InferencePipelineCallback::FeedData(const cv::Mat& image) {
    if (image.empty()) {
        const auto status = vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "input image is empty");
        UpdateStatus(status);
        return status;
    }

    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (data_queue_.size() >= max_queue_size_) {
            const auto status = vision_algo::Status::Error(
                vision_algo::ErrorCode::kQueueError,
                "inference queue is full");
            UpdateStatus(status);
            return status;
        }
        data_queue_.push_back(image.clone());
    }
    queue_cv_.notify_one();

    const auto status = vision_algo::Status::OK();
    UpdateStatus(status);
    return status;
}

vision_algo::Status InferencePipelineCallback::Run() {
    bool expected = false;
    if (!running_.compare_exchange_strong(expected, true)) {
        const auto status = vision_algo::Status::Error(
            vision_algo::ErrorCode::kAlreadyRunning,
            "pipeline is already running");
        UpdateStatus(status);
        return status;
    }

    processing_thread_ = std::thread(&InferencePipelineCallback::ProcessLoop, this);
    const auto status = vision_algo::Status::OK();
    UpdateStatus(status);
    return status;
}

vision_algo::Status InferencePipelineCallback::Stop() {
    bool expected = true;
    if (!running_.compare_exchange_strong(expected, false)) {
        const auto status = vision_algo::Status::OK();
        UpdateStatus(status);
        return status;
    }

    queue_cv_.notify_all();
    if (processing_thread_.joinable()) {
        processing_thread_.join();
    }

    const auto status = vision_algo::Status::OK();
    UpdateStatus(status);
    return status;
}

vision_algo::Status InferencePipelineCallback::GetLastStatus() const {
    std::lock_guard<std::mutex> lock(status_mutex_);
    return last_status_;
}

void InferencePipelineCallback::ProcessLoop() {
    while (running_.load()) {
        cv::Mat image;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            queue_cv_.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return !data_queue_.empty() || !running_.load();
            });

            if (!running_.load() && data_queue_.empty()) {
                break;
            }
            if (!data_queue_.empty()) {
                image = std::move(data_queue_.front());
                data_queue_.pop_front();
            }
        }

        if (image.empty()) {
            continue;
        }

        std::vector<float> data;
        const auto preprocess_status = ConvertToCHW(image, &data);
        if (!preprocess_status.Ok()) {
            UpdateStatus(preprocess_status);
            continue;
        }

        std::vector<float> output;
        const auto infer_status = engine_->Infer(data, input_shape_, &output);
        if (!infer_status.Ok()) {
            UpdateStatus(infer_status);
            continue;
        }

        const auto result = postprocessor_->Process(output);
        if (callback_) {
            callback_(result);
        }
        UpdateStatus(vision_algo::Status::OK());
    }
}

vision_algo::Status InferencePipelineCallback::ConvertToCHW(
    const cv::Mat& image,
    std::vector<float>* data) const {
    if (data == nullptr) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            "preprocess output pointer must not be null");
    }

    cv::Mat source = image;

    if (source.channels() == 4 && input_channels_ == 3) {
        cv::cvtColor(source, source, cv::COLOR_BGRA2BGR);
    } else if (source.channels() == 4 && input_channels_ == 1) {
        cv::cvtColor(source, source, cv::COLOR_BGRA2GRAY);
    } else if (source.channels() == 3 && input_channels_ == 1) {
        cv::cvtColor(source, source, cv::COLOR_BGR2GRAY);
    } else if (source.channels() == 1 && input_channels_ == 3) {
        cv::cvtColor(source, source, cv::COLOR_GRAY2BGR);
    }

    if (source.channels() != input_channels_) {
        std::ostringstream oss;
        oss << "input channel mismatch, expected " << input_channels_
            << ", got " << source.channels();
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kInvalidArgument,
            oss.str());
    }

    cv::Mat resized;
    cv::resize(source, resized, cv::Size(input_width_, input_height_));

    cv::Mat float_img;
    resized.convertTo(float_img, CV_32F, 1.0 / 255.0);

    std::vector<cv::Mat> planes;
    cv::split(float_img, planes);
    if (planes.size() != static_cast<size_t>(input_channels_)) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kRuntimeError,
            "failed to split channels during preprocessing");
    }

    data->clear();
    data->reserve(static_cast<size_t>(input_channels_) *
                  static_cast<size_t>(input_height_) *
                  static_cast<size_t>(input_width_));

    for (int c = 0; c < input_channels_; ++c) {
        for (int y = 0; y < input_height_; ++y) {
            const float* row_ptr = planes[c].ptr<float>(y);
            data->insert(data->end(), row_ptr, row_ptr + input_width_);
        }
    }

    return vision_algo::Status::OK();
}

vision_algo::Status InferencePipelineCallback::ValidateInputShape(const std::vector<int64_t>& input_shape) const {
    if (input_shape.size() != 4) {
        return vision_algo::Status::Error(
            vision_algo::ErrorCode::kConfigValidationError,
            "model.input_shape must contain exactly 4 dimensions [N,C,H,W]");
    }
    for (size_t i = 0; i < input_shape.size(); ++i) {
        if (input_shape[i] <= 0) {
            return vision_algo::Status::Error(
                vision_algo::ErrorCode::kConfigValidationError,
                "model.input_shape contains non-positive dimension at index " + std::to_string(i));
        }
    }
    return vision_algo::Status::OK();
}

void InferencePipelineCallback::UpdateStatus(const vision_algo::Status& status) {
    std::lock_guard<std::mutex> lock(status_mutex_);
    if (!status.Ok()) {
                LOG_ERROR << "[" << vision_algo::ToString(status.code) << "] "
                                  << status.message;
    }
    last_status_ = status;
}

} // namespace infer_api
