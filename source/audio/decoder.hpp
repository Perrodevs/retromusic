#pragma once
#include "dr_mp3.h"
#include <cstdint>

class Decoder {
    drmp3 mp3{};
    bool active = false;
public:
    Decoder() = default;
    Decoder(const Decoder&) = delete;
    ~Decoder() { close(); }
    bool open(const char* path);
    void close();
    unsigned channels() const { return mp3.channels; }
    unsigned rate() const { return mp3.sampleRate; }
    uint64_t length() { return drmp3_get_pcm_frame_count(&mp3); }
    bool seek(uint64_t frame) { return drmp3_seek_to_pcm_frame(&mp3, frame); }
    unsigned read(int16_t* out, unsigned frames) {
        return drmp3_read_pcm_frames_s16(&mp3, frames, out);
    }
};

