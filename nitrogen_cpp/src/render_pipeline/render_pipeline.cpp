#include "render_pipeline/render_pipeline.hpp"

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

void RenderPipeline::setupCamera(float cx, float cy, int win_w, int win_h) {
    glViewport(0, 0, win_w, win_h);

    // Top-down orthographic view centred on (cx, cy) in world pixel units.
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const float left   = cx - win_w * 0.5f;
    const float right  = cx + win_w * 0.5f;
    const float bottom = cy - win_h * 0.5f;
    const float top    = cy + win_h * 0.5f;
    glOrtho(left, right, bottom, top, -1.0f, 1.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void RenderPipeline::drawTexturedQuad(float x, float y, float w, float h,
                                      uint32_t gl_texture) {
    glBindTexture(GL_TEXTURE_2D, gl_texture);

    const float x0 = x - w * 0.5f;
    const float x1 = x + w * 0.5f;
    const float y0 = y - h * 0.5f;
    const float y1 = y + h * 0.5f;

    glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(x0, y0);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(x1, y0);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(x1, y1);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(x0, y1);
    glEnd();
}

void RenderPipeline::drawColorQuad(float x, float y, float w, float h,
                                   float r, float g, float b, float a) {
    glBindTexture(GL_TEXTURE_2D, 0);
    glColor4f(r, g, b, a);

    const float x0 = x - w * 0.5f;
    const float x1 = x + w * 0.5f;
    const float y0 = y - h * 0.5f;
    const float y1 = y + h * 0.5f;

    glBegin(GL_QUADS);
        glVertex2f(x0, y0);
        glVertex2f(x1, y0);
        glVertex2f(x1, y1);
        glVertex2f(x0, y1);
    glEnd();
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

} // namespace nitrogen::renderer
