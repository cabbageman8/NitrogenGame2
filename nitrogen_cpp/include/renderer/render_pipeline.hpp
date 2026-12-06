#pragma once

#include <vector>
#include "core/types.hpp"

namespace nitrogen {

// Vertex buffer layout matching Python glrenderer.py structure
struct GeometryInstance {
    Vector3f pos;
    Size2f size;
    int texnum;
    int texlen;

    static const char* GetVulkanLayoutName() { return "geometry-instance"; }
};

// Render pipeline with GPU batching (similar to Python's Quick Memory Management)
class RenderPipeline {
public:
    RenderPipeline();
    ~RenderPipeline() = default;

private:
    struct GPUContext {
        bool use_vulkan_ = true;
    };

    GPUContext context_;
};

} // namespace nitrogen
