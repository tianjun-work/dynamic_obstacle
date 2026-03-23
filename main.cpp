#include "core/LogMacros.h"
#include "preprocess/ImageFolderReader.h"
#include "vision_algo/internal/VisionRuntimeConfig.h"
#include "vision_algo/vision_algo.h"
#include <atomic>
#include <chrono>
#include <csignal>
#include <opencv2/opencv.hpp>
#include <string>
#include <thread>

namespace {

bool InitLoggingFromConfig(const std::string& config_path) {
    vision_algo::internal::VisionRuntimeConfig config;
    const auto status = vision_algo::internal::ParseVisionRuntimeConfigFile(config_path, &config);
    if (!status.Ok()) {
        return false;
    }

    LOG_INIT(
        config.logging.name,
        config.logging.path,
        config.logging.level,
        config.logging.max_log_size_mb,
        config.logging.max_log_files);
    return true;
}

void LogStatus(const vision_algo::Status& status, const std::string& action) {
    if (!status.Ok()) {
        LOG_ERROR << action << " failed [" << vision_algo::ToString(status.code)
                          << "]: " << status.message;
    }
}

std::atomic<bool> g_running{true};
void SignalHandler(int) { g_running = false; }

}  // namespace

int main(int argc, char** argv) {
    const std::string config_path = (argc > 3) ? argv[3] : "config.json";
    if (!InitLoggingFromConfig(config_path)) {
        LOG_INIT("demonnx_fallback", "./logs", "info", 10, 5);
        LOG_WARNING << "Failed to initialize logging from config: " << config_path
                            << ", fallback to default spdlog settings";
    }

    if (argc < 2) {
        LOG_ERROR << "Usage: " << argv[0]
                          << " <path-to-model.onnx> [image-folder] [config-path]";
        return 1;
    }

    const std::string model_path = argv[1];
    const std::string folder_path = argc > 2 ? argv[2] : "";

    vision_algo::RuntimeOptions options;
    options.config_path = config_path;
    options.strict_config = true;
    vision_algo::VisionAlgo algo(model_path, options);
    LOG_INFO << "VisionAlgo version: " << vision_algo::VisionAlgo::Version();
    auto init_status = algo.GetLastStatus();
    if (!init_status.Ok()) {
        LogStatus(init_status, "VisionAlgo initialization");
        return 1;
    }

    const auto cb_status = algo.RegisterCallback([](const std::string& result) {
        LOG_INFO << "Inference result: " << result;
    });
    if (!cb_status.Ok()) {
        LogStatus(cb_status, "RegisterCallback");
        return 1;
    }

    const auto run_status = algo.Run();
    if (!run_status.Ok()) {
        LogStatus(run_status, "Run");
        return 1;
    }
    
    if (!folder_path.empty()) {
        infer_api::ImageFolderReader reader(folder_path);
        const auto image_paths = reader.GetImagePaths();
        if (image_paths.empty()) {
            LOG_ERROR << "No images found in folder: " << folder_path;
            LogStatus(algo.Stop(), "Stop");
            return 1;
        }
        std::signal(SIGINT, SignalHandler);
        while (g_running) {
            for (const auto& img_path : image_paths) {
                if (!g_running) break;
                LOG_INFO << "Processing image: " << img_path;
                cv::Mat frame = cv::imread(img_path);
                if (frame.empty()) {
                    LOG_WARNING << "Failed to read image: " << img_path;
                    continue;
                }
                const auto feed_status = algo.FeedData(frame);
                if (!feed_status.Ok()) {
                    LogStatus(feed_status, "FeedData");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(33));
            }
        }
    } else {
        LOG_ERROR << "No image folder provided. This build does not include OpenCV videoio. "
                          << "Please pass [image-folder] argument.";
        LogStatus(algo.Stop(), "Stop");
        return 1;
    }

    const auto stop_status = algo.Stop();
    if (!stop_status.Ok()) {
        LogStatus(stop_status, "Stop");
        return 1;
    }

    return 0;
}
