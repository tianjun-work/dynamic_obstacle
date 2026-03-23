#pragma once
#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <filesystem>
#include <vector>
#include <mutex>
#include <string>
#include <memory>
#include <algorithm>
#include <cctype>

namespace infer_api {

class SpdlogSingleton {
public:
    static SpdlogSingleton& Instance() {
        static SpdlogSingleton instance;
        return instance;
    }

    void Init(const std::string& log_name,
              const std::string& log_path,
              const std::string& log_level,
              int max_log_size_mb,
              int max_log_files) {
        std::lock_guard<std::mutex> lock(init_mutex_);
        if (initialized_) {
            return;
        }
        const std::string safe_name = NormalizeLogName(log_name);
        const std::string safe_log_dir = EnsureLogDirectory(log_path);
        const std::string log_filename = safe_log_dir + "/" + safe_name + ".log";
        size_t max_size_bytes = static_cast<size_t>(max_log_size_mb) * 1024 * 1024;
        try {
            auto rotating_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                log_filename, max_size_bytes, (std::max)(1, max_log_files));
            auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            std::vector<spdlog::sink_ptr> sinks{rotating_sink, console_sink};
            logger_ = std::make_shared<spdlog::logger>(safe_name, sinks.begin(), sinks.end());
            logger_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] [%s:%!:%#] %v");
            logger_->set_level(ParseLevel(log_level));
            logger_->flush_on(spdlog::level::info);
            spdlog::set_default_logger(logger_);
            initialized_ = true;
        } catch (const spdlog::spdlog_ex& ex) {
            auto fallback = spdlog::default_logger();
            fallback->set_level(ParseLevel(log_level));
            fallback->flush_on(spdlog::level::info);
        }
    }

private:
    SpdlogSingleton() = default;
    ~SpdlogSingleton() = default;
    SpdlogSingleton(const SpdlogSingleton&) = delete;
    SpdlogSingleton& operator=(const SpdlogSingleton&) = delete;

    static std::string NormalizeLogName(const std::string& log_name) {
        if (log_name.empty()) return "demonnx";
        std::string normalized;
        normalized.reserve(log_name.size());
        for (unsigned char ch : log_name) {
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')
                normalized.push_back(static_cast<char>(ch));
            else
                normalized.push_back('_');
        }
        return normalized.empty() ? "demonnx" : normalized;
    }

    static std::string EnsureLogDirectory(const std::string& log_path) {
        namespace fs = std::filesystem;
        const fs::path target = log_path.empty() ? fs::path("./logs") : fs::path(log_path);
        std::error_code ec;
        if (fs::exists(target, ec)) {
            if (!fs::is_directory(target, ec)) return ".";
            return target.string();
        }
        fs::create_directories(target, ec);
        if (ec) return ".";
        return target.string();
    }

    static spdlog::level::level_enum ParseLevel(const std::string& level) {
        std::string normalized(level);
        std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (normalized == "trace") {
            return spdlog::level::trace;
        }
        if (normalized == "debug") {
            return spdlog::level::debug;
        }
        if (normalized == "warn" || normalized == "warning") {
            return spdlog::level::warn;
        }
        if (normalized == "error") {
            return spdlog::level::err;
        }
        if (normalized == "critical") {
            return spdlog::level::critical;
        }
        if (normalized == "off") {
            return spdlog::level::off;
        }
        return spdlog::level::info;
    }

    std::mutex init_mutex_;
    bool initialized_ = false;
    std::shared_ptr<spdlog::logger> logger_;
};

} // namespace infer_api
