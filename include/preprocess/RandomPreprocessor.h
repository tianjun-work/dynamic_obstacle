#pragma once

#include "IPreprocessor.h"
#include <random>

namespace infer_api {

class RandomPreprocessor : public IPreprocessor {
public:
    std::vector<float> Process(const std::string& input) override {
        std::vector<float> data(224*224*3);
        std::mt19937 gen(0);
        std::uniform_real_distribution<float> dist(0.0f, 1.0f);
        for (auto& v : data) v = dist(gen);
        return data;
    }
};

} // namespace infer_api
