#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace nitrogen::renderer {

// A rectangular sub-region of a texture atlas.
struct TextureRegion {
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t w = 0;
    uint32_t h = 0;
    std::string name;
};

// Texture atlas container. The actual GPU upload is a stub pending SDL3 integration.
class TextureAtlas {
public:
    TextureAtlas() = default;
    ~TextureAtlas() = default;

    // Load a texture file from disk (stub: pretends success and records a 1024x1024 atlas).
    bool load(const std::string& path);

    // Register a named sub-rectangle inside the atlas.
    void addRegion(const std::string& name,
                   uint32_t x, uint32_t y, uint32_t w, uint32_t h);

    // Look up a named region; returns false if it does not exist.
    bool getRegion(const std::string& name, TextureRegion& out) const;

    uint32_t width()  const { return width_; }
    uint32_t height() const { return height_; }
    bool     loaded() const { return loaded_; }
    size_t   regionCount() const { return regions_.size(); }

private:
    uint32_t width_  = 0;
    uint32_t height_ = 0;
    bool     loaded_ = false;
    std::vector<TextureRegion> regions_;
    std::unordered_map<std::string, size_t> regionIndex_;
};

} // namespace nitrogen::renderer
