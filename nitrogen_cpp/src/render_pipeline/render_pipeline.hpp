#pragma once

#include <string>
#include "init_system/types.hpp"
#include "texture_atlas/texture_atlas.hpp"

namespace nitrogen::renderer {

// Draws textured quads using legacy fixed-function OpenGL (matches the
// existing core 1.x pipeline). World units are pixels: a tile of size S is an
// S x S quad. The camera is a top-down orthographic view centred on a world
// position, mirroring the Python version's overhead perspective.
class RenderPipeline {
public:
    RenderPipeline() = default;
    ~RenderPipeline() = default;

    // Set up the top-down orthographic projection centred on (cx, cy) in world
    // (pixel) units for a window of width x height pixels.
    void setupCamera(float cx, float cy, int win_w, int win_h);

    // Draw a single textured quad with its centre at (x, y) and size w x h.
    void drawTexturedQuad(float x, float y, float w, float h, uint32_t gl_texture);

    // Draw a solid-colour quad (used for fallbacks / debugging).
    void drawColorQuad(float x, float y, float w, float h,
                       float r, float g, float b, float a);
};

} // namespace nitrogen::renderer
