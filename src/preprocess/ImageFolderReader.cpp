#include "preprocess/ImageFolderReader.h"
#include <filesystem>

namespace infer_api {

ImageFolderReader::ImageFolderReader(const std::string& folder_path)
    : folder_path_(folder_path) {}

std::vector<std::string> ImageFolderReader::GetImagePaths() const {
    std::vector<std::string> paths;
    for (const auto& entry : std::filesystem::directory_iterator(folder_path_)) {
        if (entry.is_regular_file()) {
            auto ext = entry.path().extension().string();
            if (ext == ".jpg" || ext == ".png" || ext == ".jpeg" || ext == ".bmp") {
                paths.push_back(entry.path().string());
            }
        }
    }
    return paths;
}

} // namespace infer_api
