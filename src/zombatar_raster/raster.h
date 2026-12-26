// A small raster layer for the Zombatar: colours, RGBA images decoded with stb_image (public domain, third_party/stb),
// and a canvas with the few operations the creation screen needs. Written for this project (GPL-3.0); it replaces the
// PopCap framework in the Zombatar code, so no PopCap-licensed code is used there.
#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace zraster {

// Little-endian conversions (replace the framework's Common.h helpers).
inline uint32_t FromLE32(uint32_t v) { return v; }
inline uint32_t ToLE32(uint32_t v) { return v; }

struct Color {
    uint8_t r = 255, g = 255, b = 255, a = 255;
    constexpr Color() = default;
    constexpr Color(int r_, int g_, int b_, int a_ = 255)
        : r(static_cast<uint8_t>(r_)), g(static_cast<uint8_t>(g_)), b(static_cast<uint8_t>(b_)), a(static_cast<uint8_t>(a_)) {}
};

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    bool Contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// Pixels as 0xAARRGGBB, top row first.
class Image {
public:
    int width = 0, height = 0;
    std::vector<uint32_t> pixels;

    int Width() const { return width; }
    int Height() const { return height; }
    // Decodes a PNG or JPEG file. False when the file cannot be read or decoded.
    bool Load(const std::filesystem::path& file);
    // Decodes from memory (for example an entry of the pak, already decrypted).
    bool LoadMemory(const uint8_t* data, size_t size);
};

// A mask coloured as Canvas::BlitTinted does it, as an image of its own (so it can be scaled afterwards).
Image ColorizeMask(const Image& mask, Color c);

class Canvas {
public:
    Canvas(int w, int h) : width_(w), height_(h), pixels_(static_cast<size_t>(w) * static_cast<size_t>(h), 0xFF000000u) {}
    int Width() const { return width_; }
    int Height() const { return height_; }
    const uint32_t* Pixels() const { return pixels_.data(); }

    void Fill(const Rect& r, Color c);
    // Source-over blend of an image at (x, y).
    void Blit(const Image& img, int x, int y);
    // Source-over blend of an image scaled (nearest neighbour) into a rectangle.
    void BlitScaled(const Image& img, const Rect& dst);
    // A mask coloured: each pixel takes the colour c, its brightness is the mask's brightness, and its alpha is the
    // mask's alpha times c.a. Used for the parts that take the player's colour (the framework's colorize).
    void BlitTinted(const Image& mask, int x, int y, Color c);
    // Scaled blit multiplied by a tint: RGB and alpha are multiplied by the tint's (255 leaves the picture as it is).
    void BlitScaledTinted(const Image& img, const Rect& dst, Color tint);
    // Nine-slice: the source has a frame of the given widths (left, right, top, bottom) and the destination rectangle
    // is covered by its corners, sides and, when drawCentre is set, the stretched middle.
    void BlitNineSlice(const Image& src, const Rect& dst, int srcLeft, int srcRight, int srcTop, int srcBottom,
                       int dstLeft, int dstRight, int dstTop, int dstBottom, bool drawCentre);
    // Clips every later drawing to a rectangle (ClearClip restores the whole canvas).
    void SetClip(const Rect& r) { clip_ = r; clipped_ = true; }
    void ClearClip() { clipped_ = false; }

    bool WritePpm(const std::filesystem::path& file) const;

private:
    void Put(int x, int y, uint32_t src, uint8_t alphaScale);
    int width_, height_;
    std::vector<uint32_t> pixels_;
    Rect clip_;
    bool clipped_ = false;
};

}  // namespace zraster
