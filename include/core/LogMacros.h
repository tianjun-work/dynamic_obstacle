#pragma once

#include "core/SpdlogSingleton.h"
#include <cstdlib>
#include <sstream>
#include <utility>
#include <chrono>
#include <cmath>
#include <float.h>
#include <fstream>

namespace infer_api {

class LogStream final {
public:
    explicit LogStream(spdlog::level::level_enum level,
                       const char* file,
                       int line,
                       const char* function,
                       bool terminate)
        : level_(level), file_(file), line_(line), function_(function), terminate_(terminate) {}

    LogStream(LogStream&& other) noexcept
        : level_(other.level_), stream_(std::move(other.stream_)), active_(other.active_) {
        other.active_ = false;
    }

    LogStream(const LogStream&) = delete;
    LogStream& operator=(const LogStream&) = delete;
    LogStream& operator=(LogStream&&) = delete;

    ~LogStream() {
        if (!active_) {
            return;
        }
        spdlog::source_loc loc{file_, line_, function_};
        spdlog::log(loc, level_, "{}", stream_.str());
        if (terminate_) {
            spdlog::shutdown();
            std::abort();
        }
    }

    template <typename T>
    LogStream& operator<<(const T& value) {
        stream_ << value;
        return *this;
    }

private:
    spdlog::level::level_enum level_;
    const char* file_;
    int line_;
    const char* function_;
    bool terminate_ = false;
    std::ostringstream stream_;
    bool active_ = true;
};

}

#define LOG_INIT(name, path, level, max_log_size_mb, max_log_files) \
    ::infer_api::SpdlogSingleton::Instance().Init((name), (path), (level), (max_log_size_mb), (max_log_files))

#define LOG_TRACE ::infer_api::LogStream(spdlog::level::trace, __FILE__, __LINE__, __func__, false)
#define LOG_DEBUG ::infer_api::LogStream(spdlog::level::debug, __FILE__, __LINE__, __func__, false)
#define LOG_INFO ::infer_api::LogStream(spdlog::level::info, __FILE__, __LINE__, __func__, false)
#define LOG_WARNING ::infer_api::LogStream(spdlog::level::warn, __FILE__, __LINE__, __func__, false)
#define LOG_ERROR ::infer_api::LogStream(spdlog::level::err, __FILE__, __LINE__, __func__, false)
#define LOG_FATAL ::infer_api::LogStream(spdlog::level::critical, __FILE__, __LINE__, __func__, true)

typedef std::chrono::steady_clock::time_point Time;
typedef std::chrono::duration<u_int64_t, std::micro> Micro;

#define MODULE_PERF_START(name)                                                \
  static std::atomic<int> perf_count##name(0);                                 \
  int perf_local_cnt##name = perf_count##name.fetch_add(1);                    \
  struct timeval start_time##name;                                             \
  gettimeofday(&start_time##name, NULL);

/**
 * Record the end time in the function
 * print end_time - start_time
 */
#define MODULE_PERF_END(name)                                                  \
  struct timeval end_time##name;                                               \
  gettimeofday(&end_time##name, NULL);                                         \
  float time_elapsed##name =                                                   \
      ((end_time##name.tv_sec - start_time##name.tv_sec) * 1000000 +           \
       (end_time##name.tv_usec - start_time##name.tv_usec)) /                  \
      1000.0;                                                                  \
  if (perf_local_cnt##name % 1 == 0) {                                         \
    LOG_DEBUG("method name: %s  time: %f ms", #name, time_elapsed##name);   \
  }