#include "texture.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_MAX_DIMENSIONS 2048
#include "../../third_party/stb/stb_image.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

void Texture::clear() {
    if (valid)
        C3D_TexDelete(&tex);
    valid = false;
}
bool Texture::allocate(int w, int h, GPU_TEXCOLOR format) {
    clear();
    if (!C3D_TexInit(&tex, w, h, format))
        return false;
    C3D_TexSetFilter(&tex, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetWrap(&tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    valid = true;
    width = w;
    height = h;
    return true;
}
bool Texture::load(const std::string &path, long offset, unsigned bytes, int limit) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    if (!bytes) {
        fseek(f, 0, SEEK_END);
        long end = ftell(f);
        if (end > 0 && end <= 2 << 20)
            bytes = end;
    }
    if (!bytes || bytes > (2u << 20) || fseek(f, offset, SEEK_SET)) {
        fclose(f);
        return false;
    }
    std::vector<u8> raw(bytes);
    bool ok = fread(raw.data(), 1, bytes, f) == bytes;
    fclose(f);
    int w, h, c;
    if (!ok || !stbi_info_from_memory(raw.data(), bytes, &w, &h, &c) || w < 1 || h < 1 || w > 2048 ||
        h > 2048 || w * h > 1024 * 1024)
        return false;
    u8 *pixels = stbi_load_from_memory(raw.data(), bytes, &w, &h, &c, 4);
    if (!pixels)
        return false;
    float scale = std::min(1.f, (float)limit / std::max(w, h));
    int dw = std::max(1, (int)(w * scale)), dh = std::max(1, (int)(h * scale));
    int tw = 8, th = 8;
    while (tw < dw)
        tw *= 2;
    while (th < dh)
        th *= 2;
    if (!allocate(tw, th)) {
        stbi_image_free(pixels);
        return false;
    }
    width = dw;
    height = dh;
    std::array<int, 512> hist{};
    auto *dst = (u32 *)tex.data;
    for (int y = 0; y < th; ++y)
        for (int x = 0; x < tw; ++x) {
            int ix = std::min(x, dw - 1) * w / dw, iy = std::min(y, dh - 1) * h / dh;
            auto *p = pixels + 4 * (iy * w + ix);
            unsigned tile = ((y / 8) * (tw / 8) + (x / 8)) * 64;
            unsigned pos = (x & 1) + 2 * (y & 1) + 2 * (x & 2) + 4 * (y & 2) + 4 * (x & 4) + 8 * (y & 4);
            dst[tile + pos] = (u32(p[0]) << 24) | (u32(p[1]) << 16) | (u32(p[2]) << 8) | p[3];
            if (x < dw && y < dh && p[3] > 127)
                hist[(p[0] >> 5) * 64 + (p[1] >> 5) * 8 + (p[2] >> 5)]++;
        }
    // Give visible chromatic clusters a chance against black borders and white lettering.
    dominant = 0xb7a6ef;
    int bestScore = -1;
    for (unsigned bin = 0; bin < hist.size(); ++bin) {
        if (!hist[bin])
            continue;
        int red = (bin >> 6) * 32 + 16, green = ((bin >> 3) & 7) * 32 + 16, blue = (bin & 7) * 32 + 16;
        int high = std::max({red, green, blue}), chroma = high - std::min({red, green, blue});
        int score = hist[bin] * (32 + chroma) * (high < 55 ? 1 : 4);
        if (score > bestScore) {
            bestScore = score;
            dominant = (red << 16) | (green << 8) | blue;
        }
    }
    secondary = dominant;
    int bestDistance = 0;
    for (unsigned bin = 0; bin < hist.size(); ++bin) {
        if (hist[bin] < std::max(1, dw * dh / 150))
            continue;
        int r = (bin >> 6) * 32 + 16, g = ((bin >> 3) & 7) * 32 + 16, b = (bin & 7) * 32 + 16;
        int distance = abs(r - int(dominant >> 16)) + abs(g - int((dominant >> 8) & 255)) +
                       abs(b - int(dominant & 255));
        if (distance > bestDistance) {
            bestDistance = distance;
            secondary = (r << 16) | (g << 8) | b;
        }
    }
    C3D_TexFlush(&tex);
    stbi_image_free(pixels);
    return true;
}
void Texture::draw(int sx, int sy, int sw, int sh, float x, float y, float w, float h,
                   const C2D_ImageTint *tint) {
    if (!valid)
        return;
    float tw = tex.width, th = tex.height;
    Tex3DS_SubTexture sub = {(u16)sw, (u16)sh, sx / tw, 1 - sy / th, (sx + sw) / tw, 1 - (sy + sh) / th};
    C2D_DrawImageAt({&tex, &sub}, x, y, 0, tint, w / sw, h / sh);
}
void Texture::fit(float x, float y, float w, float h) {
    if (!valid)
        return;
    float k = std::min(w / width, h / height);
    draw(0, 0, width, height, x + (w - width * k) / 2, y + (h - height * k) / 2, width * k, height * k);
}
