#include "media/id3.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

// Property test for valid tags from many different music libraries.
static std::string sizeField(size_t n, bool syncsafe) {
    std::string result(4, 0);
    for (int i = 3; i >= 0; --i) {
        result[i] = static_cast<char>(n & (syncsafe ? 127 : 255));
        n >>= syncsafe ? 7 : 8;
    }
    return result;
}

int main(int argc, char **argv) {
    assert(argc == 2);
    std::mt19937 rng(20261203);
    const std::array<std::string, 8> words = {"Noche", "星", "Música", "été", "Ø", "Radio", "月", "Gris"};
    for (int iteration = 0; iteration < 500; ++iteration) {
        const bool v4 = iteration % 2 == 0;
        std::string frames;
        std::array<std::string, 4> fields;
        const char *ids[] = {"TIT2", "TPE1", "TALB", "TCON"};
        for (int i = 0; i < 4; ++i) {
            int count = 1 + rng() % 24;
            for (int j = 0; j < count; ++j)
                fields[i] += words[rng() % words.size()];
            std::string data = char(3) + fields[i];
            frames += ids[i] + sizeField(data.size(), v4) + std::string(2, 0) + data;
        }
        std::ofstream file(argv[1], std::ios::binary);
        file << "ID3" << char(v4 ? 4 : 3) << std::string(2, 0) << sizeField(frames.size(), true) << frames;
        file.close();
        auto tag = readTags(argv[1]);
        assert(tag.title == fields[0] && tag.artist == fields[1] && tag.album == fields[2] && tag.genre == fields[3]);
    }
    std::puts("OK: 500 deterministic multilingual ID3 round trips");
}
