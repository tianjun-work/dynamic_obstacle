#pragma once

#include <vector>
#include <string>
#include <memory>

namespace infer_api {

class IPostprocessor {
public:
    virtual ~IPostprocessor() = default;
    virtual std::string Process(const std::vector<float>& output) = 0;
};

} // namespace infer_api
