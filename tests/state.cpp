#include "audio/queue.hpp"
#include "library/storage.hpp"
#include "library/library.hpp"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
int main(int argc, char **argv) {
    assert(argc == 3);
    fs::path root = argv[1];
    auto file = (root / "state.bin").string();
    Records lists{{"Música de noche", {"a.mp3", "b.mp3"}}, {"empty", {}}};
    assert(saveRecords(file, lists) && loadRecords(file) == lists);
    auto reordered = lists;
    std::reverse(reordered.begin()->second.begin(), reordered.begin()->second.end());
    reordered["Renamed"] = reordered["Música de noche"];
    reordered.erase("Música de noche");
    reordered.erase("empty");
    assert(saveRecords(file, reordered) && loadRecords(file) == reordered);
    {
        std::ofstream broken(file, std::ios::binary);
        broken << "RMS1xxxx";
    }
    assert(loadRecords(file) == lists);
    assert(!saveRecords(file, {{"oversize", {std::string(8193, 'x')}}}));
    assert(loadRecords(file) == lists);
    assert(saveRecords(file, reordered));
    std::ofstream(file, std::ios::binary) << "bad";
    assert(loadRecords(file) == lists);
    TrackQueue q(404);
    assert(q.current() == -1 && q.step(1, true, 0) == -1);
    q.set({2, 4, 0}, 4);
    assert(q.current() == 4 && q.step(1, true, 1) == 4 && q.step(1, true, 0) == 0);
    assert(q.step(1, true, 0) == -1 && q.step(1, true, 2) == 2 && q.step(-1, false, 0) == 0);
    q.append(3);
    assert(q.step(1, true, 0) == 3);
    q.shuffle(true, 4);
    assert(q.current() == 4);
    auto sequence = q.sequence();
    std::sort(sequence.begin(), sequence.end());
    assert(sequence == std::vector<int>({0, 2, 3, 4}));
    q.shuffle(false, 4);
    assert(q.sequence() == std::vector<int>({2, 4, 0, 3}));
    auto music = root / "Music";
    fs::create_directories(music / "...And The Sky Fell");
    assert(scanMusic(music.string()).empty());
    auto cache = (root / "index.bin").string();
    int previous = 0;
    for (int n : {1, 10, 100, 500, 1000}) {
        for (int i = previous; i < n; ++i)
            fs::copy_file(argv[2], music / "...And The Sky Fell" / (std::to_string(i) + ".MP3"));
        previous = n;
        auto paths = scanMusic(music.string());
        assert(int(paths.size()) == n);
        auto cold = indexTracks(paths, cache, true), warm = indexTracks(paths, cache);
        assert(int(cold.size()) == n && warm.size() == cold.size());
        for (auto &tag : warm)
            assert(tag.title == "Same title" && tag.genre == "Ambient" && tag.artist == "RetroMusic");
    }
    auto paths = scanMusic(music.string());
    {
        std::ofstream bad(paths[0], std::ios::binary);
        bad << "broken";
    }
    assert(indexTracks(paths, cache)[0].title == trackTitle(paths[0]));
    puts("OK: playlist snapshots, backup recovery, queue order, shuffle, repeat, empty library, genre, "
         "cache invalidation, 10/100/500/1000 distinct paths");
}
