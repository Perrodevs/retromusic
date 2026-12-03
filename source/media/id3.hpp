#pragma once
#include <string>
struct Track {
    std::string title, artist, album;
    long picture = 0;
    unsigned bytes = 0;
};
Track readTags(const std::string& path);
