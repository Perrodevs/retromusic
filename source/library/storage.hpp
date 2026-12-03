#pragma once
#include "../media/id3.hpp"
#include <map>
#include <vector>
using Strings = std::vector<std::string>;
using Records = std::map<std::string, Strings>;
// Snapshots contain length-prefixed UTF-8 fields. Keys never become filesystem paths.
bool saveRecords(const std::string &path, const Records &records);
Records loadRecords(const std::string &path);
std::vector<Track> indexTracks(const Strings &paths, const std::string &cache, bool rebuild = false);
