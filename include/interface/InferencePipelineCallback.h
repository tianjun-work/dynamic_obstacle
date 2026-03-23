#pragma once

#include "IInferencePipelineCallback.h"
#include "common/Types.h"
#include "inference/IInferenceEngine.h"
#include "postprocess/IPostprocessor.h"
#include <opencv2/opencv.hpp>
#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <condition_variable>

namespace infer_api {

class InferencePipelineCallback : public IInferencePipelineCallback {
public:
    InferencePipelineCallback(
        const std::string& model_path,
        const std::vector<int64_t>& input_shape,
        const std::string& postprocessor_type = "argmax",
        size_t max_queue_size = 8);
    ~InferencePipelineCallback() override;

    void RunWithCallback(const std::string& input, InferenceCallback cb) override;

    vision_algo::Status RegisterCallback(InferenceCallback cb) override;
    vision_algo::Status FeedData(const cv::Mat& image) override;
    vision_algo::Status Run() override;
    vision_algo::Status Stop() override;

    vision_algo::Status GetLastStatus() const override;

private:
    void ProcessLoop();
    vision_algo::Status ConvertToCHW(const cv::Mat& image, std::vector<float>* data) const;
    vision_algo::Status ValidateInputShape(const std::vector<int64_t>& input_shape) const;
    void UpdateStatus(const vision_algo::Status& status);

    std::unique_ptr<IInferenceEngine> engine_;
    std::unique_ptr<IPostprocessor> postprocessor_;
    std::deque<cv::Mat> data_queue_;
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    std::thread processing_thread_;
    std::atomic<bool> running_;
    InferenceCallback callback_;
    std::vector<int64_t> input_shape_;
    int input_channels_;
    int input_height_;
    int input_width_;
    size_t max_queue_size_;
    mutable std::mutex status_mutex_;
    vision_algo::Status last_status_;
};

} // namespace infer_api
