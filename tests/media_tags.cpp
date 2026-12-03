#include "media/id3.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
int main(int argc, char **argv) {
    assert(argc == 5);
    for (int i = 1; i <= 2; ++i) {
        auto t = readTags(argv[i]);
        assert(t.title == "Canción");
        assert(t.artist == "Artista");
        assert(t.album == "Midnight");
        assert(t.bytes > 16 && t.picture >= 10);
        std::ifstream f(argv[i], std::ios::binary);
        f.seekg(t.picture);
        unsigned char sig[2];
        f.read((char *)sig, 2);
        assert(sig[0] == 0x89 && sig[1] == 'P');
    }
    auto multiple = readTags(argv[4]);
    assert(multiple.artist == "Ámbar / Luz" && multiple.title.size() == 384);
    auto t = readTags(argv[3]);
    assert(t.title == "broken" && !t.bytes);
    std::cout
        << "OK: ID3v2.3/v2.4, Unicode, artist, album, exact APIC offset, truncated header fallback\n";
}
