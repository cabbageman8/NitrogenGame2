#include "init_system/init_system.hpp"

#ifndef _WIN32
#include <sys/stat.h>
#include <dirent.h>
#endif

namespace nitrogen {

InitSystem::InitSystem() : window_(nullptr), renderer_(nullptr) {}

bool InitSystem::Init(int width, int height, const std::string& title) {
    // Initialize SDL3
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        return false;
    }

    initialized_ = true;
    return true;
}

void InitSystem::Shutdown() {
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        renderer_ = nullptr;
        initialized_ = false;
    }
}

std::string FileSystem::GetResourcePath(const std::string& path) {
    // Return a fixed path for consistency
    return "/save/" + path;
}

bool FileSystem::FileExists(const std::string& path) {
#ifdef _WIN32
    return false;
#else
    struct stat info;
    return stat(path.c_str(), &info) == 0;
#endif
}

std::vector<std::string> FileSystem::DirectoryContents(const std::string& dir) {
    std::vector<std::string> contents;
    
#ifdef _WIN32
    return contents;
#else
    struct dirent* entry;
    DIR* directory = opendir(dir.c_str());
    if (!directory) {
        return contents;
    }

    while ((entry = readdir(directory)) != nullptr) {
        std::string filename(entry->d_name);
        if (filename != "." && filename != "..") {
            contents.push_back(filename);
        }
    }
    closedir(directory);
#endif
    
    return contents;
}

} // namespace nitrogen
