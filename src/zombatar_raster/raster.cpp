#include "raster.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

#include "../../third_party/stb/stb_image.h"

namespace zraster {
namespace {

uint32_t Argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
{
    return (uint32_t(a) << 24) | (uint32_t(r) << 16) | (uint32_t(g) << 8) | uint32_t(b);
}

bool FromStb(unsigned char* px, int w, int h, Image& out)
{
    if (!px || w <= 0 || h <= 0) return false;
    out.width = w;
    out.height = h;
    out.pixels.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    for (size_t i = 0; i < out.pixels.size(); ++i) {
        const unsigned char* p = px + i * 4;
        out.pixels[i] = Argb(p[3], p[0], p[1], p[2]);
    }
    stbi_image_free(px);
    return true;
}

}  // namespace

bool Image::Load(const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return LoadMemory(bytes.data(), bytes.size());
}

bool Image::LoadMemory(const uint8_t* data, size_t size)
{
    int w = 0, h = 0, n = 0;
    unsigned char* px = stbi_load_from_memory(data, static_cast<int>(size), &w, &h, &n, 4);
    return FromStb(px, w, h, *this);
}

void Canvas::Put(int x, int y, uint32_t src, uint8_t alphaScale)
{
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
    if (clipped_ && !clip_.Contains(x, y)) return;
    const uint32_t d = pixels_[static_cast<size_t>(y) * width_ + x];
    const uint32_t sa = ((src >> 24) * alphaScale) / 255;
    if (sa == 0) return;
    const uint32_t ia = 255 - sa;
    const uint32_t r = (((src >> 16) & 255) * sa + ((d >> 16) & 255) * ia) / 255;
    const uint32_t g = (((src >> 8) & 255) * sa + ((d >> 8) & 255) * ia) / 255;
    const uint32_t b = ((src & 255) * sa + (d & 255) * ia) / 255;
    pixels_[static_cast<size_t>(y) * width_ + x] = Argb(255, r, g, b);
}

void Canvas::Fill(const Rect& r, Color c)
{
    const uint32_t px = Argb(255, c.r, c.g, c.b);
    for (int y = std::max(0, r.y); y < std::min(height_, r.y + r.h); ++y)
        for (int x = std::max(0, r.x); x < std::min(width_, r.x + r.w); ++x) Put(x, y, px, c.a);
}

void Canvas::Blit(const Image& img, int x, int y)
{
    for (int j = 0; j < img.height; ++j)
        for (int i = 0; i < img.width; ++i) Put(x + i, y + j, img.pixels[static_cast<size_t>(j) * img.width + i], 255);
}

void Canvas::BlitScaled(const Image& img, const Rect& dst)
{
    if (dst.w <= 0 || dst.h <= 0 || img.width <= 0 || img.height <= 0) return;
    for (int j = 0; j < dst.h; ++j) {
        const int sy = std::min(img.height - 1, j * img.height / dst.h);
        for (int i = 0; i < dst.w; ++i) {
            const int sx = std::min(img.width - 1, i * img.width / dst.w);
            Put(dst.x + i, dst.y + j, img.pixels[static_cast<size_t>(sy) * img.width + sx], 255);
        }
    }
}

void Canvas::BlitTinted(const Image& mask, int x, int y, Color c)
{
    for (int j = 0; j < mask.height; ++j) {
        for (int i = 0; i < mask.width; ++i) {
            const uint32_t m = mask.pixels[static_cast<size_t>(j) * mask.width + i];
            const uint32_t lum = (((m >> 16) & 255) + ((m >> 8) & 255) + (m & 255)) / 3;
            const uint32_t r = c.r * lum / 255, g = c.g * lum / 255, b = c.b * lum / 255;
            Put(x + i, y + j, Argb(255, r, g, b), static_cast<uint8_t>(((m >> 24) * c.a) / 255));
        }
    }
}

void Canvas::BlitScaledTinted(const Image& img, const Rect& dst, Color tint)
{
    if (dst.w <= 0 || dst.h <= 0 || img.width <= 0 || img.height <= 0) return;
    for (int j = 0; j < dst.h; ++j) {
        const int sy = std::min(img.height - 1, j * img.height / dst.h);
        for (int i = 0; i < dst.w; ++i) {
            const int sx = std::min(img.width - 1, i * img.width / dst.w);
            const uint32_t p = img.pixels[static_cast<size_t>(sy) * img.width + sx];
            const uint32_t r = ((p >> 16) & 255) * tint.r / 255;
            const uint32_t g = ((p >> 8) & 255) * tint.g / 255;
            const uint32_t b = (p & 255) * tint.b / 255;
            const uint32_t a = (p >> 24) * tint.a / 255;
            Put(dst.x + i, dst.y + j, Argb(static_cast<uint8_t>(a), static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b)), 255);
        }
    }
}

Image ColorizeMask(const Image& mask, Color c)
{
    Image out;
    out.width = mask.width;
    out.height = mask.height;
    out.pixels.resize(mask.pixels.size());
    for (size_t i = 0; i < mask.pixels.size(); ++i) {
        const uint32_t m = mask.pixels[i];
        const uint32_t lum = (((m >> 16) & 255) + ((m >> 8) & 255) + (m & 255)) / 3;
        const uint32_t a = ((m >> 24) * c.a) / 255;
        out.pixels[i] = Argb(static_cast<uint8_t>(a), static_cast<uint8_t>(c.r * lum / 255),
                             static_cast<uint8_t>(c.g * lum / 255), static_cast<uint8_t>(c.b * lum / 255));
    }
    return out;
}

void Canvas::BlitNineSlice(const Image& src, const Rect& dst, int srcLeft, int srcRight, int srcTop, int srcBottom,
                           int dstLeft, int dstRight, int dstTop, int dstBottom, bool drawCentre)
{
    const int sw = src.width, sh = src.height;
    const int xs[4] = {0, srcLeft, sw - srcRight, sw};
    const int ys[4] = {0, srcTop, sh - srcBottom, sh};
    const int xd[4] = {dst.x, dst.x + dstLeft, dst.x + dst.w - dstRight, dst.x + dst.w};
    const int yd[4] = {dst.y, dst.y + dstTop, dst.y + dst.h - dstBottom, dst.y + dst.h};
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            if (i == 1 && j == 1 && !drawCentre) continue;
            const int pw = xs[i + 1] - xs[i], ph = ys[j + 1] - ys[j];
            if (pw <= 0 || ph <= 0) continue;
            Image piece;
            piece.width = pw;
            piece.height = ph;
            piece.pixels.resize(static_cast<size_t>(pw) * ph);
            for (int y = 0; y < ph; ++y)
                for (int x = 0; x < pw; ++x)
                    piece.pixels[static_cast<size_t>(y) * pw + x] = src.pixels[static_cast<size_t>(ys[j] + y) * sw + xs[i] + x];
            BlitScaled(piece, Rect{xd[i], yd[j], xd[i + 1] - xd[i], yd[j + 1] - yd[j]});
        }
    }
}

bool Canvas::WritePpm(const std::filesystem::path& file) const
{
    std::FILE* f = std::fopen(file.string().c_str(), "wb");
    if (!f) return false;
    std::fprintf(f, "P6\n%d %d\n255\n", width_, height_);
    for (uint32_t p : pixels_) {
        const unsigned char rgb[3] = {uint8_t(p >> 16), uint8_t(p >> 8), uint8_t(p)};
        std::fwrite(rgb, 1, 3, f);
    }
    return std::fclose(f) == 0;
}

}  // namespace zraster
