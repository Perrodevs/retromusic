#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_SIMD
#include "decoder.hpp"

bool Decoder::open(const char* path) {
    close();
    active = drmp3_init_file(&mp3, path, nullptr);
    return active;
}

void Decoder::close() {
    if (active) drmp3_uninit(&mp3);
    active = false;
}

