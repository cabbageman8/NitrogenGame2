#include <gtest/gtest.h>
#include "texture_atlas/texture_atlas.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace nitrogen::renderer;

namespace {
// The CMake source dir (nitrogen_cpp/), injected via -DNITROGEN_SOURCE_DIR.
// data/ now lives inside this directory, so assets are resolved as
// NITROGEN_SOURCE_DIR/data/<name>.png — independent of the test's CWD.
#ifndef NITROGEN_SOURCE_DIR
#define NITROGEN_SOURCE_DIR "."
#endif

// The game requires these textures at startup (see src/main.cpp). If any of
// them is missing the game silently falls back to a solid-color quad and the
// world renders incorrectly. These tests lock that in.
const std::vector<std::string> kRequiredTextures = {
    "grass.png",
    "dirt.png",
    "freshwater.png",
};

// Resolve an asset by name against the source-dir data/ folder.
std::string assetPath(const std::string& name) {
    return std::filesystem::path(NITROGEN_SOURCE_DIR) / "data" / name;
}

// ── Minimal PNG writer (1x1 RGBA, red pixel) ──────────────────────────────
// We generate a spec-valid PNG at test time so the success path of
// TextureAtlas::load can be exercised without shipping a binary asset.

static uint32_t crc32(const unsigned char* buf, size_t len) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        init = true;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i)
        crc = table[(crc ^ buf[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static void append_u32(std::vector<unsigned char>& v, uint32_t n) {
    v.push_back((n >> 24) & 0xFF);
    v.push_back((n >> 16) & 0xFF);
    v.push_back((n >> 8) & 0xFF);
    v.push_back(n & 0xFF);
}

static void append_chunk(std::vector<unsigned char>& png, const char* type,
                         const unsigned char* data, size_t len) {
    append_u32(png, static_cast<uint32_t>(len));
    png.insert(png.end(), type, type + 4);
    if (data && len > 0) png.insert(png.end(), data, data + len);
    // CRC over type + data
    std::vector<unsigned char> crc_input;
    crc_input.insert(crc_input.end(), type, type + 4);
    if (data && len > 0) crc_input.insert(crc_input.end(), data, data + len);
    append_u32(png, crc32(crc_input.data(), crc_input.size()));
}

// Build a valid 1x1 RGBA PNG (red pixel).
static std::vector<unsigned char> makeTinyPng() {
    std::vector<unsigned char> png;
    static const unsigned char sig[] = {0x89,0x50,0x4E,0x47,0x0D,0x0A,0x1A,0x0A};
    png.insert(png.end(), sig, sig + 8);

    // IHDR: width=1, height=1, bitdepth=8, colortype=6 (RGBA), comp=0, filt=0, interlace=0
    unsigned char ihdr[13] = {0x00,0x00,0x00,0x01, 0x00,0x00,0x00,0x01,
                              0x08, 0x06, 0x00, 0x00, 0x00};
    append_chunk(png, "IHDR", ihdr, 13);

    // IDAT: zlib-compressed raw scanline = [filter=0][R,G,B,A] = 00 FF 00 00 FF
    // We use a trivial stored (uncompressed) deflate block to avoid needing a
    // full zlib encoder. Format: BFINAL=1, BTYPE=00 (stored), LEN, NLEN, data.
    unsigned char raw[] = {0x00, 0xFF, 0x00, 0x00, 0xFF}; // filter + RGBA
    const uint16_t dlen = sizeof(raw);
    std::vector<unsigned char> idat;
    idat.push_back(0x78); // CMF: deflate, 32K window
    idat.push_back(0x01); // FLG: no dict, check bits zero (0x7801 % 31 == 0)
    idat.push_back(0x01); // BFINAL=1, BTYPE=00 (stored)
    idat.push_back(dlen & 0xFF);
    idat.push_back((dlen >> 8) & 0xFF);
    idat.push_back(~dlen & 0xFF);
    idat.push_back((~dlen >> 8) & 0xFF);
    idat.insert(idat.end(), raw, raw + sizeof(raw));
    // Adler-32 over the raw data (must cover the uncompressed bytes)
    uint32_t a = 1, b = 0;
    for (auto byte : raw) { a = (a + byte) % 65521; b = (b + a) % 65521; }
    uint32_t adler = (b << 16) | a;
    idat.push_back((adler >> 24) & 0xFF);
    idat.push_back((adler >> 16) & 0xFF);
    idat.push_back((adler >> 8) & 0xFF);
    idat.push_back(adler & 0xFF);

    append_chunk(png, "IDAT", idat.data(), idat.size());

    append_chunk(png, "IEND", nullptr, 0);
    return png;
}
} // namespace

// ── Error path: the exact failure mode from the runtime log ────────────────
// Loading a file that does not exist must return false (and log an ERROR)
// rather than crash or be treated as success. This is the regression the
// missing data/grass.png | dirt.png | freshwater.png assets triggered.
TEST(TextureAtlasTest, LoadMissingFileReturnsFalse) {
    TextureAtlas atlas;
    const std::string missing = "data/does_not_exist_test.png";
    ASSERT_FALSE(std::filesystem::exists(missing));

    EXPECT_FALSE(atlas.load("missing", missing));
    EXPECT_FALSE(atlas.has("missing"));
    EXPECT_EQ(atlas.count(), 0u);
}

// The single-argument overload derives the name from the base file name; it
// must fail identically for a missing file.
TEST(TextureAtlasTest, LoadMissingFileDerivedNameReturnsFalse) {
    TextureAtlas atlas;
    EXPECT_FALSE(atlas.load("data/does_not_exist_test.png"));
    EXPECT_EQ(atlas.count(), 0u);
}

// ── Success path: a valid PNG must load and be queryable ───────────────────
TEST(TextureAtlasTest, LoadValidTextureSucceeds) {
    // Write the tiny PNG to a temp file in CWD.
    const std::string tmp = "test_texture_atlas_tmp.png";
    {
        auto png = makeTinyPng();
        std::ofstream f(tmp, std::ios::binary);
        ASSERT_TRUE(f.good());
        f.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    }
    ASSERT_TRUE(std::filesystem::exists(tmp));

    TextureAtlas atlas;
    EXPECT_TRUE(atlas.load("tiny", tmp));
    if (atlas.has("tiny")) {
        const TextureInfo* info = atlas.get("tiny");
        ASSERT_NE(info, nullptr);
        EXPECT_EQ(info->width, 1u);
        EXPECT_EQ(info->height, 1u);
        // gl_id is only non-zero when a GL context is current (not in headless
        // CI). We assert load() succeeded and the texture is registered; the
        // GPU handle is validated by the game itself at runtime.
        (void)info->gl_id;
    }

    std::filesystem::remove(tmp);
}

// ── Asset presence: the required textures must exist in data/ ──────────────
// Resolved against the source dir (NITROGEN_SOURCE_DIR/data/) so this holds
// regardless of the test's CWD. Fails if any required asset is missing — the
// exact class of bug that made the game fall back to colored quads.
TEST(TextureAtlasTest, RequiredGameTexturesExistOnDisk) {
    for (const auto& name : kRequiredTextures) {
        const std::string path = assetPath(name);
        EXPECT_TRUE(std::filesystem::exists(path))
            << "Required texture asset is missing: " << path;
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
