#pragma once

#include <string>
#include <vector>
#include <memory>
#include "init_system/types.hpp"
#include <SDL3/SDL.h>

namespace nitrogen {

// Initialization system for SDL3 and OpenGL/Vulkan
class InitSystem {
public:
    InitSystem();
    ~InitSystem() = default;

    // Initialize all subsystems
    bool Init(int width, int height, const std::string& title);

    // Shutdown all subsystems
    void Shutdown();

private:
    bool initialized_ = false;
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
};

// Platform and filesystem utilities
class FileSystem {
public:
    static std::string GetResourcePath(const std::string& path);
    static bool FileExists(const std::string& path);
    static std::vector<std::string> DirectoryContents(const std::string& dir);

private:
};

} // namespace nitrogen
