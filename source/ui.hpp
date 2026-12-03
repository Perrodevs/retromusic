#pragma once
#include "media/texture.hpp"
#include "media/id3.hpp"
#include <vector>
namespace ui {
using Color = u32;
constexpr unsigned paper = 0xf4f3fa, soft = 0xacabc0, bg = 0x0b0b13, card = 0x191a26, lav = 0xb7a6ef;
Color ink(unsigned c, int alpha = 255);
unsigned mix(unsigned a, unsigned b, float k);
void rect(float x, float y, float w, float h, unsigned color, int alpha = 255);
void line(float x, float y, float xx, float yy, unsigned color, float weight = 1);
void disc(float x, float y, float r, unsigned color);
void round(float x, float y, float w, float h, float r, unsigned color);
void icon(int id, float x, float y, unsigned c);
class Design {
    Texture fonts[2], missing;
    unsigned char spacing[2][224]{};
    struct Cover {
        int track = -1;
        unsigned used = 0;
        Texture image;
    } cache[6];
    unsigned tick = 0;

  public:
    Texture record;
    Design();
    unsigned textureBytes() const;
    void text(const std::string &s, float x, float y, float size, unsigned color = paper,
              float width = 400, u64 elapsedMs = 0);
    Texture &art(int i, const std::vector<Track> &info, const std::vector<std::string> &paths);
};
} // namespace ui
