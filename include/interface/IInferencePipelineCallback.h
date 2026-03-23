#pragma once

#include "Callback.h"
#include "common/Types.h"

#include <opencv2/opencv.hpp>

#include <string>

namespace infer_api {

class IInferencePipelineCallback {
public:
    virtual ~IInferencePipelineCallback() = default;
    virtual void RunWithCallback(const std::string& input, InferenceCallback cb) = 0;
    virtual vision_algo::Status RegisterCallback(InferenceCallback cb) = 0;
    virtual vision_algo::Status FeedData(const cv::Mat& image) = 0;
    virtual vision_algo::Status Run() = 0;
    virtual vision_algo::Status Stop() = 0;
    virtual vision_algo::Status GetLastStatus() const = 0;
};

} // namespace infer_api
