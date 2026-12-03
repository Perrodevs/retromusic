#pragma once
#include <citro2d.h>
#include <string>
struct Texture {
    C3D_Tex tex{};
    bool valid = false;
    int width = 0, height = 0;
    unsigned dominant = 0xb7a6ef, secondary = 0xdf95c8;
    Texture() = default;
    Texture(const Texture &) = delete;
    ~Texture() { clear(); }
    void clear();
    bool allocate(int w, int h, GPU_TEXCOLOR format = GPU_RGBA8);
    bool load(const std::string &path, long offset = 0, unsigned bytes = 0, int limit = 512);
    void draw(int sx, int sy, int sw, int sh, float x, float y, float w, float h,
              const C2D_ImageTint *tint = nullptr);
    void fit(float x, float y, float w, float h);
};
