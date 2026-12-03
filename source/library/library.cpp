#include "library.hpp"
#include <algorithm>
#include <dirent.h>
#include <sys/stat.h>
#include <strings.h>

std::vector<std::string> scanMusic(const std::string &root) {
    std::vector<std::string> folders{root}, music;
    while (!folders.empty() && music.size() < 2048) {
        std::string folder = folders.back();
        folders.pop_back();
        DIR *dir = opendir(folder.c_str());
        if (!dir)
            continue;
        while (auto *e = readdir(dir)) {
            std::string name = e->d_name;
            if (name.empty() || (name.front() == '.' && name.compare(0, 3, "...") != 0))
                continue;
            std::string path = folder + "/" + name;
            if (path.size() >= 768)
                continue;
            int type = e->d_type;
            if (type == DT_UNKNOWN) {
                struct stat info{};
                if (lstat(path.c_str(), &info))
                    continue;
                type = S_ISDIR(info.st_mode) ? DT_DIR : S_ISREG(info.st_mode) ? DT_REG : DT_UNKNOWN;
            }
            if (type == DT_DIR)
                folders.push_back(path);
            else if (type == DT_REG && name.size() > 4 &&
                     !strcasecmp(name.c_str() + name.size() - 4, ".mp3")) {
                music.push_back(path);
                if (music.size() == 2048)
                    break;
            }
        }
        closedir(dir);
    }
    std::sort(music.begin(), music.end());
    return music;
}

std::string trackTitle(const std::string &path) {
    auto name = path.substr(path.find_last_of('/') + 1);
    return name.substr(0, name.find_last_of('.'));
}
