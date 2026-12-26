// nitrogen main entry point
#include "logger/logger.hpp"
#include "tile_manager/tile_manager.hpp"
#include "climate_system/climate_system.hpp"
#include "render_pipeline/render_pipeline.hpp"
#include "texture_atlas/texture_atlas.hpp"
#include "quad_tree/quad_tree.hpp"

#include <SDL3/SDL.h>
#include <string>
#include <cmath>
#include <memory>
#include <filesystem>

#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES
#endif
#ifdef _WIN32
#include <windows.h>
#endif
#ifdef __APPLE__
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

// Game state structure
struct GameState {
    bool running = true;
    float camera_x = 0.0f;
    float camera_y = 0.0f;
    int window_width = 1920;
    int window_height = 1080;
};

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    using namespace nitrogen;

    Logger::SetLevel(Logger::Level::DEBUG);

    // ── SDL3 init ──────────────────────────────────────────────────────
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        LOG_ERROR("SDL_Init failed: " + std::string(SDL_GetError()));
        return 1;
    }

    // Try to set video driver explicitly for better compatibility
    const char* current_driver = SDL_GetCurrentVideoDriver();
    LOG_INFO("Current video driver: " + std::string(current_driver ? current_driver : "unknown"));

    // On Wayland, try to force the use of x11 backend as fallback
    if (current_driver && strcmp(current_driver, "wayland") == 0) {
        // Check if SDL_VIDEODRIVER is already set to x11
        const char* x11_driver = getenv("SDL_VIDEODRIVER");
        if (!x11_driver || strcmp(x11_driver, "x11") != 0) {
            LOG_INFO("Forcing X11 video driver for compatibility");
            // Set environment variable before re-initializing SDL
            setenv("SDL_VIDEODRIVER", "x11", 1);
            SDL_Quit();
            if (!SDL_Init(SDL_INIT_VIDEO)) {
                LOG_ERROR("SDL_Init failed after forcing X11: " + std::string(SDL_GetError()));
                return 1;
            }
        }
    }

    // ── Window ─────────────────────────────────────────────────────────
    const int WIN_W = static_cast<int>(SCREEN_W);   // 1920
    const int WIN_H = static_cast<int>(SCREEN_H);   // 1080

    SDL_Window* window = SDL_CreateWindow(
        "Nitrogen",
        WIN_W, WIN_H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);

    if (!window) {
        LOG_ERROR("SDL_CreateWindow failed: " + std::string(SDL_GetError()));
        // Try creating window without OpenGL flag as fallback
        window = SDL_CreateWindow(
            "Nitrogen",
            WIN_W, WIN_H,
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
        
        if (!window) {
            LOG_ERROR("SDL_CreateWindow failed even without OpenGL: " + std::string(SDL_GetError()));
            SDL_Quit();
            return 1;
        }
    }

    // ── OpenGL context ─────────────────────────────────────────────────
    SDL_GLContext glctx = SDL_GL_CreateContext(window);
    if (!glctx) {
        LOG_ERROR("SDL_GL_CreateContext failed: " + std::string(SDL_GetError()));
        // Try creating context without flags as fallback
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
        glctx = SDL_GL_CreateContext(window);
        if (!glctx) {
            LOG_ERROR("SDL_GL_CreateContext failed even with no flags: " + std::string(SDL_GetError()));
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
    }

    // Enable vertical synchronisation (set after context creation in SDL3)
    SDL_GL_SetSwapInterval(1);

    LOG_INFO(std::string("OpenGL context created. Renderer: ") + reinterpret_cast<const char*>(glGetString(GL_RENDERER))); // relink
    LOG_INFO(std::string("GL version: ") + reinterpret_cast<const char*>(glGetString(GL_VERSION)));

    // ── Initialize game systems ────────────────────────────────────────
    TileManager tm(TILE_SIZE_DEFAULT);
    
    // Generate initial world section for testing
    auto tiles = tm.GetAllTilesInViewport({100.0f, 100.0f});
    LOG_INFO("Tiles generated: " + std::to_string(tiles.size()));

    ClimateSystem climate;
    auto biome = climate.GetBiomeAt(100, 100);
    (void)biome;
    LOG_INFO("Climate: temp=" + std::to_string(climate.GetClimate(100, 100).temperature));

    // Initialize renderer
    renderer::RenderPipeline render_pipeline;
    renderer::TextureAtlas texture_atlas;

    // Load textures for the game (assuming we have some basic textures)
    // This would be extended based on actual game assets
    // Textures live in data/ (flat layout, matching the Python game assets).
    // Determine the correct base path for data files
    std::string base_path = "";
    
    // Try to find the data directory relative to where the executable is located
    // This should work when running from the build directory or when bundled properly
    if (std::filesystem::exists("data/grass.png")) {
        base_path = "";
    } else if (std::filesystem::exists("../nitrogen_cpp/data/grass.png")) {
        base_path = "../nitrogen_cpp/";
    } else if (std::filesystem::exists("../../nitrogen_cpp/data/grass.png")) {
        base_path = "../../nitrogen_cpp/";
    } else {
        // If we can't find the data directory, try to load from a fixed location
        LOG_INFO("Warning: Could not locate data directory. Trying fallback paths.");
    }
    
    if (!texture_atlas.load("grass", base_path + "data/grass.png")) {
        LOG_INFO("Failed to load grass texture");
    }
    if (!texture_atlas.load("dirt", base_path + "data/dirt.png")) {
        LOG_INFO("Failed to load dirt texture");
    }
    if (!texture_atlas.load("water", base_path + "data/freshwater.png")) {
        LOG_INFO("Failed to load water texture");
    }

    // ── Show window & start game loop ────────────────────────────────
    SDL_ShowWindow(window);
    LOG_INFO("Window visible – press ESC or close window to quit");

    GameState game_state;
    game_state.window_width = WIN_W;
    game_state.window_height = WIN_H;

    const Uint64 target_frame_time = 1000000 / 60; // ~60 fps cap in µs

    while (game_state.running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                game_state.running = false;
            } else if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                    game_state.running = false;
                }
            }
        }

        // ── Update phase ────────────────────────────────────────────────
        // In a full implementation, this would update game state, physics, etc.
        // For now, we'll just handle basic camera movement
        
        // Camera movement with arrow keys (for testing)
        // Skip for now to avoid compilation issues - will add proper input handling later

        // ── Render pass ────────────────────────────────────────────────
        glViewport(0, 0, game_state.window_width, game_state.window_height);

        // Clear to a dark blue (sky-ish) background
        glClearColor(0.05f, 0.08f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Setup camera for orthographic view
        render_pipeline.setupCamera(game_state.camera_x, game_state.camera_y, 
                                   game_state.window_width, game_state.window_height);

        // Render some test tiles using the texture atlas
        const float tile_size = TILE_SIZE_DEFAULT;
        
        // Generate world section around current camera position
        auto world_section = tm.GenerateWorldSection({game_state.camera_x, game_state.camera_y}, 500.0f);
        
        // Draw tiles from the quadtree
        for (const auto& [position, tile_data] : world_section) {
            std::string texture_name = "dirt";  // Default texture
            
            if (tile_data.find("material") != tile_data.end()) {
                texture_name = tile_data.at("material");
            }
            
            const auto* tex_info = texture_atlas.get(texture_name);
            if (tex_info && tex_info->gl_id != 0) {
                render_pipeline.drawTexturedQuad(position.x, position.y, tile_size, tile_size, 
                                                tex_info->gl_id);
            } else {
                // Fallback to colored quad if texture not available
                float r = 0.3f;
                float g = 0.6f;
                float b = 0.2f;
                render_pipeline.drawColorQuad(position.x, position.y, tile_size, tile_size, 
                                            r, g, b, 1.0f);
            }
        }

        SDL_GL_SwapWindow(window);

        // Frame-rate cap
        Uint64 frame_start = SDL_GetTicksNS() / 1000; // µs
        Uint64 elapsed = SDL_GetTicksNS() / 1000 - frame_start;
        if (elapsed < target_frame_time) {
            SDL_Delay((target_frame_time - elapsed) / 1000);
        }
    }

    LOG_INFO("Shutting down");

    // ── Cleanup ────────────────────────────────────────────────────────
    SDL_GL_DestroyContext(glctx);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}