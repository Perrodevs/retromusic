#include "audio/decoder.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>

int main(int argc, char **argv) {
    assert(argc == 5);
    Decoder decoder;
    bool opened = decoder.open(argv[1]);
    const int rate = std::atoi(argv[2]), channels = std::atoi(argv[3]);
    const double seconds = std::atof(argv[4]);
    if (!rate) {
        assert(!opened);
        return 0;
    }
    assert(opened && decoder.rate() == unsigned(rate) && decoder.channels() == unsigned(channels));
    std::array<int16_t, 4096> block{};
    uint64_t frames = 0;
    while (unsigned n = decoder.read(block.data(), 2048)) {
        frames += n;
        assert(frames <= rate * (seconds + 1));
    }
    assert(std::abs(double(frames) / rate - seconds) < .12);
    assert(decoder.seek(0) && decoder.read(block.data(), 256) == 256);
    auto middle = frames / 2;
    assert(decoder.seek(middle) && decoder.read(block.data(), 256) == 256);
    decoder.close();
    decoder.close();
}
