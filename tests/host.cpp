#include "audio/decoder.hpp"
#include "library/library.hpp"
#include <cassert>
#include <cmath>
#include <array>
#include <cstdio>

int main(int argc, char** argv) {
    assert(argc == 2);
    std::string root=argv[1];
    auto tracks=scanMusic(root);
    assert(tracks.size()==3);
    assert(trackTitle(tracks.front())=="A");
    assert(trackTitle(tracks.back())=="Ámbar");
    Decoder d;
    assert(!d.open((root+"/bad.mp3").c_str()));
    for (auto path : {tracks.front(),tracks.back()}) {
        assert(d.open(path.c_str()));
        unsigned channels=d.channels(), rate=d.rate();
        assert(channels==(path==tracks.front()?1u:2u));
        auto length=d.length();
        assert(std::abs((double)length/rate-2.0)<.09);
        std::array<int16_t,2048> samples{};
        unsigned got;
        uint64_t total=0,energy=0;
        while ((got=d.read(samples.data(),1024))!=0) {
            total+=got;
            for(unsigned i=0;i<got*channels;++i) energy+=std::abs((int)samples[i]);
        }
        assert(energy>100000 && total==length);
        assert(d.seek(rate) && d.read(samples.data(),512)==512);
        assert(d.seek(0) && d.read(samples.data(),512)==512);
        d.close(); d.close();
    }
    puts("OK: recursive library, extension case, Unicode, invalid MP3, mono/stereo, PCM energy, EOF, seek and reopen");
}

