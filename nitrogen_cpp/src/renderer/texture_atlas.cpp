#include "renderer/texture_atlas.hpp"
#include "core/logger.hpp"
#include <algorithm>

namespace nitrogen::renderer {

TextureAtlas::TextureAtlas() = default;
TextureAtlas::~TextureAtlas() = default;

bool TextureAtlas::load(const std::string& path) {
    // Placeholder: real texture loading will come with the SDL3 renderer integration
    LOG_INFO("TextureAtlas::load(" + path + ") [stub]");
    width_ = 1024;
    height_ = 1024;
    loaded_ = true;
    return true;
}

void TextureAtlas::addRegion(const std::string& name,
                             uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
    TextureRegion r{ x, y, w, h, name };
    regionIndex_[name] = regions_.size();
    regions_.push_back(r);
}

bool TextureAtlas::getRegion(const std::string& name, TextureRegion& out) const {
    auto it = regionIndex_.find(name);
    if (it == regionIndex_.end()) return false;
    out = regions_[it->second];
    return true;
}

} // namespace nitrogen::renderer
