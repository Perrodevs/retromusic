#include "ui.hpp"
#include <cmath>
#include <algorithm>
namespace ui {
Color ink(unsigned c, int a) { return C2D_Color32(c >> 16, c >> 8, c, a); }
unsigned mix(unsigned a, unsigned b, float k) {
    unsigned c = 0;
    for (int shift : {16, 8, 0})
        c |= (unsigned)(((a >> shift) & 255) * (1 - k) + ((b >> shift) & 255) * k) << shift;
    return c;
}
void rect(float x, float y, float w, float h, unsigned c, int a) {
    if (w > 0 && h > 0)
        C2D_DrawRectSolid(x, y, 0, w, h, ink(c, a));
}
void line(float x, float y, float xx, float yy, unsigned c, float weight) {
    C2D_DrawLine(x, y, ink(c), xx, yy, ink(c), weight, 0);
}
static void tri(float x, float y, float xx, float yy, float xxx, float yyy, unsigned c) {
    auto v = ink(c);
    C2D_DrawTriangle(x, y, v, xx, yy, v, xxx, yyy, v, 0);
}
static void arc(float x, float y, float r, float from, float span, int count, unsigned c) {
    float dx = r * cosf(from), dy = r * sinf(from);
    const float cs = cosf(span / count), sn = sinf(span / count);
    for (int i = 0; i < count; ++i) {
        float nx = dx * cs - dy * sn, ny = dx * sn + dy * cs;
        tri(x, y, x + dx, y + dy, x + nx, y + ny, c);
        dx = nx;
        dy = ny;
    }
}
void disc(float x, float y, float r, unsigned c) { arc(x, y, r, 0, 6.283185f, r > 40 ? 64 : 20, c); }
void round(float x, float y, float w, float h, float r, unsigned c) {
    r = std::min(r, std::min(w, h) * .5f);
    if (r <= 0)
        return;
    rect(x + r, y, w - 2 * r, h, c);
    rect(x, y + r, r, h - 2 * r, c);
    rect(x + w - r, y + r, r, h - 2 * r, c);
    arc(x + r, y + r, r, 3.14159f, 1.5708f, 5, c);
    arc(x + w - r, y + r, r, 4.71239f, 1.5708f, 5, c);
    arc(x + r, y + h - r, r, 1.5708f, 1.5708f, 5, c);
    arc(x + w - r, y + h - r, r, 0, 1.5708f, 5, c);
}
void icon(int id, float x, float y, unsigned c) {
    switch (id) {
    case 0:
        line(x - 6, y, x, y - 5, c, 2);
        line(x, y - 5, x + 6, y, c, 2);
        rect(x - 4, y, 8, 6, c);
        break;
    case 1:
        arc(x - 1, y - 1, 4, 0, 6.283f, 16, c);
        disc(x - 1, y - 1, 2, bg);
        line(x + 2, y + 2, x + 6, y + 6, c, 2);
        break;
    case 2:
        for (int i = 0; i < 3; i++)
            rect(x - 6 + i * 4, y - 5, 2, 11, c);
        break;
    case 3:
        for (int i = 0; i < 3; ++i) {
            float yy = y - 4 + 4 * i;
            line(x - 6, yy, x + 6, yy, c, 1);
            disc(x + (i == 1 ? 3 : -2), yy, 2, c);
        }
        break;
    case 4:
        tri(x - 3, y - 6, x + 6, y, x - 3, y + 6, c);
        break;
    case 5:
        rect(x - 4, y - 5, 3, 10, c);
        rect(x + 1, y - 5, 3, 10, c);
        break;
    case 6:
        disc(x - 3, y - 1, 3, c);
        disc(x + 2, y - 1, 3, c);
        tri(x - 6, y - 1, x + 5, y - 1, x, y + 6, c);
        break;
    case 7:
        tri(x - 5, y - 5, x + 3, y, x - 5, y + 5, c);
        rect(x + 4, y - 5, 2, 10, c);
        break;
    }
}
Design::Design() {
    record.load("romfs:/record.png");
    for (int i = 0; i < 2; ++i) {
        std::string base = i ? "romfs:/heading" : "romfs:/body";
        fonts[i].load(base + ".png");
        FILE *f = fopen((base + ".metrics").c_str(), "rb");
        if (f) {
            fread(spacing[i], 1, sizeof spacing[i], f);
            fclose(f);
        }
    }
}
unsigned Design::textureBytes() const {
    auto bytes = [](const Texture &t) {
        return t.valid ? unsigned(t.tex.width) * t.tex.height * 4u : 0u;
    };
    unsigned total = bytes(record) + bytes(fonts[0]) + bytes(fonts[1]);
    for (auto &item : cache)
        total += bytes(item.image);
    return total;
}
void Design::text(const std::string &s, float x, float y, float size, unsigned color, float width, u64 elapsedMs) {
    const int face = size >= 16, cell = face ? 32 : 16;
    const float k = size / (face ? 24.f : 12.f);
    const float left = x, right = x + width;
    auto glyph = [&](size_t &i) -> unsigned {
        unsigned c = (unsigned char)s[i++];
        if (c >= 128) {
            unsigned n = c >= 240 ? 3 : c >= 224 ? 2 : c >= 192 ? 1 : 0;
            c &= n == 3 ? 7 : n == 2 ? 15 : 31;
            while (n-- && i < s.size() && ((unsigned char)s[i] & 192) == 128)
                c = c * 64 + ((unsigned char)s[i++] & 63);
        }
        if (c < 32 || c > 255)
            c = '?';
        return c - 32;
    };
    if (elapsedMs > 1200) {
        float length = 0;
        for (size_t i = 0; i < s.size();)
            length += spacing[face][glyph(i)] * k;
        float overflow = length - width;
        if (overflow > 0) {
            float phase = fmodf(float(elapsedMs) / 1000.f, 2.8f + overflow / 22.f);
            x -= std::clamp((phase - 1.2f) * 22.f, 0.f, overflow);
        }
    }
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, ink(color), 1);
    for (size_t i = 0; i < s.size() && x < right;) {
        unsigned g = glyph(i);
        float origin = roundf(x - k);
        int first = std::clamp(int(ceilf((left - origin) / k)), 0, cell);
        int end = std::clamp(int(floorf((right - origin) / k)), 0, cell);
        if (first < end)
            fonts[face].draw((g % 16) * cell + first, (g / 16) * cell, end - first, cell,
                             origin + first * k, roundf(y), (end - first) * k, cell * k, &tint);
        x += spacing[face][g] * k;
    }
}
Texture &Design::art(int i, const std::vector<Track> &info, const std::vector<std::string> &paths) {
    if (i < 0)
        return missing;
    ++tick;
    Cover *slot = &cache[0];
    for (auto &e : cache) {
        if (e.track == i) {
            e.used = tick;
            return e.image.valid ? e.image : missing;
        }
        if (e.used < slot->used)
            slot = &e;
    }
    slot->image.clear();
    slot->track = i;
    slot->used = tick;
    const Track &tag = info[i];
    const std::string &path = paths[i];
    if (tag.bytes && slot->image.load(path, tag.picture, tag.bytes, 192))
        return slot->image;
    const std::string base = path.substr(0, path.find_last_of('.'));
    for (const char *ext : {".jpg", ".png", ".jpeg"}) {
        if (slot->image.load(base + ext, 0, 0, 192))
            return slot->image;
    }
    return missing;
}
} // namespace ui
