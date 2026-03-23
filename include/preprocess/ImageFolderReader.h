#pragma once

#include <string>
#include <vector>
#include <filesystem>

namespace infer_api {

class ImageFolderReader {
public:
    explicit ImageFolderReader(const std::string& folder_path);
    std::vector<std::string> GetImagePaths() const;
private:
    std::string folder_path_;
};

} // namespace infer_api
