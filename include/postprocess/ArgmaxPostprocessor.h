#pragma once

#include "IPostprocessor.h"
#include <algorithm>

namespace infer_api {

class ArgmaxPostprocessor : public IPostprocessor {
public:
    std::string Process(const std::vector<float>& output) override {
        auto it = std::max_element(output.begin(), output.end());
        int idx = std::distance(output.begin(), it);
        return std::to_string(idx);
    }
};

} // namespace infer_api
