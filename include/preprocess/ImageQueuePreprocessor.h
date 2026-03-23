#pragma once

#include "IPreprocessor.h"
#include <queue>
#include <mutex>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>

namespace infer_api {

class ImageQueuePreprocessor : public IPreprocessor {
public:
    void PushImage(const std::string& image_path);
    std::vector<float> Process(const std::string& input) override;
private:
    std::queue<std::string> image_queue_;
    std::mutex mutex_;
};

} // namespace infer_api
