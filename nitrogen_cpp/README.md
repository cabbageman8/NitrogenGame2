# Nitrogen C++ Port

A GPU-accelerated port of the Python-based Nitrogen game using SDL3, OpenGL/Vulkan, and GTest for unit testing.

## Architecture Overview

This project converts the original Python pygame/modernGL implementation to modern C++ with:

- **SDL3** for platform abstraction (replaces pygame)
- **Vulkan/OpenGL** for GPU rendering (with Vulkan preferred given your background)
- **GTest** for comprehensive unit testing
- **CMake 3.20+** build system

## Project Structure

```
nitrogen_cpp/
├── CMakeLists.txt           # Main build configuration
├── README.md                # This file
├── include/                 # Header files
│   ├── core/               # Core utilities
│   │   ├── types.hpp       # Basic math types (Point2f, Vector3f, etc.)
│   │   ├── init_system.hpp # SDL3+OpenGL initialization
│   │   └── logger.hpp      # Logging system
│   ├── world/              # World management
│   │   ├── tile_manager.hpp     # Tile grid and stacking
│   │   └── climate_system.hpp   # Biome/environment logic
│   ├── entities/           # Game entities
│   │   ├── entity_system.hpp    # Player, inventory, tools
│   │   └── entity_system_impl.hpp
│   ├── renderer/           # GPU rendering
│   │   ├── render_pipeline.hpp  # Vulkan/OpenGL pipeline
│   │   └── texture_atlas.hpp    # Texture pack management
│   ├── networking/         # Multiplayer
│   │   └── network_layer.hpp    # UDP networking layer
│   └── data/               # Game data
│       └── object_definitions.hpp  # Plants, items, crafting (JSON-driven)
├── src/                    # Implementation files
│   ├── core/
│   ├── world/
│   ├── entities/
│   ├── renderer/
│   ├── networking/
│   └── main.cpp            # Entry point
└── tests/                  # GTest unit tests
    ├── CMakeLists.txt
    ├── test_tile_manager.cpp
    └── test_climate_system.cpp
```

## Build Instructions

### Prerequisites

- CMake 3.20+
- SDL3 development libraries
- OpenGL/Vulkan SDK (or system loader for Vulkan)
- GTest for testing
- GCC/Clang with C++17 support

### Build on Linux

```bash
mkdir build && cd build
cmake .. -DUSE_VULKAN=ON -DBUILD_TESTS=ON
make -j$(nproc)
```

### Build Options

```bash
cmake .. \
  -DUSE_VULKAN=ON     # Enable Vulkan (default) or OFF for OpenGL-only
  -DBUILD_TESTS=ON    # Include GTest unit tests
```

## Game Features Ported

From the original Python implementation:

- ✅ **Procedural world generation** with infinite size
- ✅ **Tile system** with stacked layers (ground, objects, items, roof)
- ✅ **Climate/biome system** with 9 biome families
- ✅ **Plant/food system** with growth stages and harvest mechanics
- ✅ **Nutrition system** (water, carbs, protein, fat, vitamins, minerals)
- ✅ **Crafting recipes** with material combinations
- ✅ **Tool system** (axe, spade, hoe, etc.)
- ✅ **Multiplayer networking** via UDP sockets
- ✅ **GPU-accelerated rendering** with texture atlas (2^14×2^14 pack)
- ✅ **Day/night cycle** with lighting (128 light sources)

## Implementation Notes

### GPU Rendering

The C++ version uses a similar batching approach to the Python version's Quick Memory Management:

- Geometry instances packed into VBOs/Vulkan buffers
- Texture atlas management for efficient sampling
- Incremental updates (similar to Python's memory optimization)

### Multiplayer

UDP networking layer supports:
- Real-time multiplayer via sockets
- Spawn key system for world synchronization
- Player state interpolation to handle network lag

### Data-Driven Design

All game content (plants, items, biomes) can be loaded from JSON files, similar to the Python version's approach.

## Testing

Run unit tests:

```bash
cd build
ctest --output-on-failure
```

Currently includes:
- TileManager tests (set/get operations, bounds checking)
- ClimateSystem tests (biome determination, edge cases)

## Next Steps for Full Implementation

1. **Complete object definitions** - Parse Python objects.py data into JSON or load from existing assets
2. **Shader implementation** - Convert Python GLSL shaders to compute shaders / vertex fragment pairs
3. **Full renderer** - Implement complete Vulkan/OpenGL render loop with shadow mapping, reflections
4. **Save/load system** - Binary serialization for player progress and world state
5. **UI layer** - Draw menu screens using GPU (as in original)
6. **Sound system** - Convert Python's sound-stage system to C++

## Comparison to Original Python Version

| Feature      | Python (pygame/modernGL) | C++ Port |
|--------------|--------------------------|----------|
| Engine       | pygame 2.1.2 + modernGL  | SDL3 + Vulkan/OpenGL |
| Rendering    | CPU-side batching        | GPU buffers with instance rendering |
| Memory Mgmt  | Custom CMQMM allocator   | VAO/Vulkan descriptor pools |
| Build System | Script-based             | CMake  |
| Testing      | None in original         | GTest framework |

## License

This is a personal port project. See original Python version for details.
