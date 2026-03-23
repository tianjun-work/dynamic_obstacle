#pragma once

#include <string>
#include <vector>
#include <memory>

namespace infer_api {

class IPreprocessor {
public:
    virtual ~IPreprocessor() = default;
    virtual std::vector<float> Process(const std::string& input) = 0;
};

} // namespace infer_api
