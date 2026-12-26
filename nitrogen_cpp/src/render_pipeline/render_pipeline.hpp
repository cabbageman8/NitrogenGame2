#pragma once

#include <string>
#include "init_system/types.hpp"
#include "texture_atlas/texture_atlas.hpp"

// Takes in world data from the game loop, and uses it to render the correct textues to the screen.
// The world data is in world coordinates and stored on the gpu for use in vertex shaders.
// This means a correction is needed to transform the world positions into screen positions while accounting for the players position.
// This also means that the player/camera position can be smoothly updated evvery frame without needing to update the world geometry every frame.
// The data should be rendered in semi 3d as paralax and alpha blending are very important to the look of the game.
class RenderPipeline {
public:
    RenderPipeline() = default;
    ~RenderPipeline() = default;

    // Set up the top-down camera projection centred on (cx, cy) in world
    // (pixel) units for a window of width x height pixels.
    void setCamera(float cx, float cy, int win_w, int win_h);

    // Whenever the game loop is done processing chunks, this method is called to send them to the GPU VRAM.
    void updateWorldGeometry(WorldSection world_section);

    // Used to trigger OpenGL to draw the screen using the current camera position and world geometry.
    void renderFrame();

private:

    // Draw a single textured quad with its centre at (x, y) and size w x h.
    void drawTexturedQuad(float x, float y, float w, float h, uint32_t gl_texture);
};
