#pragma once
#include "texture.hpp"
#include <vector>
struct Buddy {
    std::string title, path;
    bool available;
};
class Buddies {
    struct Header {
        char magic[4];
        u32 w, h, fps, count, cols, rows, tw, th;
    } header{};
    struct Page {
        Texture image;
        int index = -1;
    } pages[2];
    FILE *file = nullptr;
    u64 started = 0;
    bool readPage(int index);

  public:
    std::vector<Buddy> list;
    int selected = -1;
    Buddies();
    ~Buddies() {
        if (file)
            fclose(file);
    }
    bool select(int idx);
    void randomize();
    void draw(float x, float y, float w, float h);
};
