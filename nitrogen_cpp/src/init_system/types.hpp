#pragma once

#include <string>
#include <vector>
#include <memory>

namespace nitrogen {


// Core types and utilities

// The type for representing the data within a specific tile in the world grid.
// The tile is an 2d discrete position in the world, however it may contain multiple things.
// The things within the tile are stored in order of height, with the ground at 0.
// This means two things cant exist in the same tile at the same height, which prevents zfighting in the render.
// It also means that the objects can easily be ordered back to front for rendering with correct alpha blending.
typedef TileData std::map<int64_t, std::string>;

struct Point2f {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Point2f() = default;
    constexpr Point2f(float _x, float _y) : x(_x), y(_y) {}
};

// Static constexpr members for Point2f (moved outside struct to avoid non-literal type issue)
constexpr Point2f ZERO{0.0f, 0.0f};
constexpr Point2f ONE{1.0f, 1.0f};

struct Size2f {
    float w = 0.0f;
    float h = 0.0f;
};

struct Vector3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    
    constexpr Vector3f() {}
    constexpr Vector3f(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
    
    constexpr Color() {}
    constexpr Color(float _r, float _g, float _b, float _a = 1.0f) 
        : r(_r), g(_g), b(_b), a(_a) {}
};

// Basic string utilities
inline std::string Trim(const std::string& str) {
    auto start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    auto end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

// JSON parser utility class
class JsonParser {
public:
    static void ParseFile(const std::string& filepath, std::string& out) {
        // Simple file reading implementation
        FILE* f = fopen(filepath.c_str(), "r");
        if (f) {
            fseek(f, 0, SEEK_END);
            long size = ftell(f);
            fseek(f, 0, SEEK_SET);
            char* buffer = new char[size + 1];
            fread(buffer, 1, size, f);
            buffer[size] = '\0';
            fclose(f);
            out = buffer;
            delete[] buffer;
        } else {
            out = "";
        }
    }
};

// Game configuration constants
constexpr float TILE_SIZE_DEFAULT = 75.0f;  // Matches Python version
constexpr float SCREEN_W = 1920.0f;
constexpr float SCREEN_H = 1080.0f;
constexpr int MAX_LIGHTS = 128;
constexpr float TEX_PACK_WIDTH = 16384.0f;   // 2^14 as per Python version

} // namespace nitrogen
