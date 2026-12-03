#pragma once
#include <string>
struct Track {
    std::string title, artist, album;
    long picture = 0;
    unsigned bytes = 0;
    std::string genre;
};
Track readTags(const std::string &path);
