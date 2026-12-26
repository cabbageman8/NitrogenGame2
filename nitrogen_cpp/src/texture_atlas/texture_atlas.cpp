#include "texture_atlas/texture_atlas.hpp"
#include "logger/logger.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#ifdef _WIN32
#include <windows.h>
#endif
#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

namespace nitrogen::renderer {

namespace {
// Derive the base name (without directory or extension) from a file path.
std::string baseName(const std::string& path) {
    auto slash = path.find_last_of("/\\");
    std::string file = (slash == std::string::npos) ? path : path.substr(slash + 1);
    auto dot = file.find_last_of('.');
    if (dot != std::string::npos) {
        file.erase(dot);
    }
    return file;
}
} // namespace

TextureAtlas::~TextureAtlas() {
    clear();
}

void TextureAtlas::clear() {
    for (auto& [name, info] : textures_) {
        if (info.gl_id != 0) {
            glDeleteTextures(1, &info.gl_id);
        }
    }
    textures_.clear();
}

bool TextureAtlas::load(const std::string& name, const std::string& path) {
    if (textures_.count(name)) {
        return true; // already loaded
    }

    SDL_Surface* surface = IMG_Load(path.c_str());
    if (!surface) {
        LOG_ERROR("TextureAtlas: failed to load image '" + path + "': " + std::string(SDL_GetError()));
        return false;
    }

    // Normalise to a known RGBA8888 format so the GL upload is uniform.
    SDL_Surface* rgba = surface;
    if (surface->format != SDL_PIXELFORMAT_RGBA32 &&
        surface->format != SDL_PIXELFORMAT_ABGR8888) {
        rgba = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        if (!rgba) {
            LOG_ERROR("TextureAtlas: failed to convert surface for '" + path + "'");
            SDL_DestroySurface(surface);
            return false;
        }
    }

    const int w = rgba->w;
    const int h = rgba->h;
    const void* pixels = rgba->pixels;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (rgba != surface) {
        SDL_DestroySurface(rgba);
    }
    SDL_DestroySurface(surface);

    TextureInfo info;
    info.gl_id  = tex;
    info.width  = static_cast<uint32_t>(w);
    info.height = static_cast<uint32_t>(h);
    info.path   = path;
    textures_.emplace(name, std::move(info));

    LOG_INFO("TextureAtlas: loaded '" + name + "' from " + path + " (" +
             std::to_string(w) + "x" + std::to_string(h) + ")");
    return true;
}

bool TextureAtlas::load(const std::string& path) {
    return load(baseName(path), path);
}

const TextureInfo* TextureAtlas::get(const std::string& name) const {
    auto it = textures_.find(name);
    if (it == textures_.end()) return nullptr;
    return &it->second;
}

bool TextureAtlas::has(const std::string& name) const {
    return textures_.count(name) > 0;
}

} // namespace nitrogen::renderer
