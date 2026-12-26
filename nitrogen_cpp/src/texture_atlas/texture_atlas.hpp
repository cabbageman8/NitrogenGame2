#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// A GPU texture backed by a loaded image file (PNG via SDL3_image).
// gl_id is the OpenGL texture handle (stored as uint32_t to avoid pulling
// GL headers into this shared header).
struct TextureInfo {
    uint32_t  gl_id = 0;
    uint32_t  width  = 0;
    uint32_t  height = 0;
    std::string path;
};

// Loads image files from disk with SDL3_image and uploads them as OpenGL
// textures. Each named texture covers a whole source image (one material per
// PNG in the data/ folder), which matches how the Python version stores ground
// materials.
// Each texture is always assumed to be a square, or a vertical stack of squares.
// In the case of a stack of square textues, they need to be split up into seperate square textues before going to the GPU VRAM.
// A stacked texture can be used as frames in an animation for a given material, or just as alternate textures to avoid repetition.
class TextureAtlas {
public:
    TextureAtlas() = default;
    ~TextureAtlas();

    // Non-copyable: owns GPU resources.
    TextureAtlas(const TextureAtlas&) = delete;
    TextureAtlas& operator=(const TextureAtlas&) = delete;

    // Load a texture file from disk and upload it to the GPU under `name`.
    bool load(const std::string& name, const std::string& path);

    // Convenience overload: derive the name from the file's base name.
    bool load(const std::string& path);

    // Look up a named texture; returns nullptr if it does not exist.
    const TextureInfo* get(const std::string& name) const;
    bool has(const std::string& name) const;

    size_t count() const { return textures_.size(); }
    void   clear();

private:
    std::unordered_map<std::string, TextureInfo> textures_;
};
