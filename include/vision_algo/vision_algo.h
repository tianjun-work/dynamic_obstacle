#pragma once
#include "common/Types.h"
#include <functional>
#include <memory>
#include <string>
#include <opencv2/opencv.hpp>

namespace vision_algo {

class VisionAlgoImpl;

struct RuntimeOptions {
    std::string config_path;
    size_t max_queue_size = 8;
    bool strict_config = true;
};

class VisionAlgo {
public:
    VisionAlgo(const std::string& model_path, const std::string& config_path = "");
    VisionAlgo(const std::string& model_path, const RuntimeOptions& options);
    ~VisionAlgo();

    Status RegisterCallback(std::function<void(const std::string&)> cb);
    Status FeedData(const cv::Mat& image);
    Status Run();
    Status Stop();
    Status GetLastStatus() const;

    static const char* Version();

private:
    std::unique_ptr<VisionAlgoImpl> impl_;
};

} // namespace vision_algo
