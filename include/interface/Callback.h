#pragma once

#include <functional>
#include <string>

namespace infer_api {

using InferenceCallback = std::function<void(const std::string& result)>;

} // namespace infer_api
