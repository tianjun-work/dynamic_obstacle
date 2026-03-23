#include "preprocess/ImageQueuePreprocessor.h"
#include <opencv2/opencv.hpp>
#include <stdexcept>

namespace infer_api {

void ImageQueuePreprocessor::PushImage(const std::string& image_path) {
    std::lock_guard<std::mutex> lock(mutex_);
    image_queue_.push(image_path);
}

std::vector<float> ImageQueuePreprocessor::Process(const std::string& input) {
    std::string image_path;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (image_queue_.empty()) throw std::runtime_error("Image queue empty");
        image_path = image_queue_.front();
        image_queue_.pop();
    }
    cv::Mat img = cv::imread(image_path);
    if (img.empty()) throw std::runtime_error("Failed to load image: " + image_path);
    cv::Mat resized;
    cv::resize(img, resized, cv::Size(224, 224));
    cv::Mat floatImg;
    resized.convertTo(floatImg, CV_32F, 1.0/255.0);
    int C = floatImg.channels();
    int H = floatImg.rows;
    int W = floatImg.cols;
    std::vector<float> data;
    data.reserve(C * H * W);
    for (int c = 0; c < C; ++c) {
        for (int y = 0; y < H; ++y) {
            for (int x = 0; x < W; ++x) {
                data.push_back(floatImg.at<cv::Vec3f>(y,x)[c]);
            }
        }
    }
    return data;
}

} // namespace infer_api
