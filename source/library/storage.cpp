#include "storage.hpp"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sys/stat.h>
namespace {
constexpr size_t budget = 4 * 1024 * 1024;
bool exists(const std::string &p) {
    struct stat st{};
    return stat(p.c_str(), &st) == 0;
}
bool put(FILE *f, const std::string &s) {
    uint32_t n = s.size();
    return n <= 8192 && fwrite(&n, 4, 1, f) == 1 && fwrite(s.data(), 1, n, f) == n;
}
bool take(FILE *f, std::string &s) {
    uint32_t n;
    if (fread(&n, 4, 1, f) != 1 || n > 8192)
        return false;
    s.resize(n);
    return !n || fread(&s[0], 1, n, f) == n;
}
bool readFile(const std::string &path, Records &result) {
    struct stat st{};
    if (stat(path.c_str(), &st) || st.st_size < 8 || size_t(st.st_size) > budget)
        return false;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return false;
    char magic[4];
    uint32_t n;
    bool ok =
        fread(magic, 1, 4, f) == 4 && !memcmp(magic, "RMS1", 4) && fread(&n, 4, 1, f) == 1 && n <= 4096;
    Records data;
    size_t fields = 0;
    for (uint32_t i = 0; ok && i < n; ++i) {
        std::string k;
        uint32_t count;
        ok = take(f, k) && !data.count(k) && fread(&count, 4, 1, f) == 1 && count <= 4096;
        if (!ok)
            break;
        fields += count;
        if (fields > 32768) {
            ok = false;
            break;
        }
        auto &vals = data[k];
        for (uint32_t j = 0; ok && j < count; ++j) {
            std::string v;
            ok = take(f, v);
            if (ok)
                vals.push_back(std::move(v));
        }
    }
    ok = ok && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    if (ok)
        result.swap(data);
    return ok;
}
} // namespace
Records loadRecords(const std::string &p) {
    Records r;
    if (!readFile(p, r))
        readFile(p + ".bak", r);
    return r;
}
bool saveRecords(const std::string &path, const Records &records) {
    std::string tmp = path + ".tmp", bak = path + ".bak";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f)
        return false;
    uint32_t n = records.size();
    bool ok = n <= 4096 && fwrite("RMS1", 1, 4, f) == 4 && fwrite(&n, 4, 1, f) == 1;
    size_t fields = 0;
    for (auto &[k, vs] : records) {
        uint32_t count = vs.size();
        fields += count;
        ok = ok && fields <= 32768 && count <= 4096 && put(f, k) && fwrite(&count, 4, 1, f) == 1;
        for (auto &v : vs)
            ok = ok && put(f, v);
        if (!ok || ftell(f) > long(budget)) {
            ok = false;
            break;
        }
    }
    if (fclose(f))
        ok = false;
    if (!ok) {
        remove(tmp.c_str());
        return false;
    }
    if (exists(path)) {
        Records existing;
        if (!readFile(path, existing) && exists(bak)) {
            if (remove(path.c_str()))
                return false;
        } else {
            remove(bak.c_str());
            if (rename(path.c_str(), bak.c_str()))
                return false;
        }
    }
    if (!rename(tmp.c_str(), path.c_str()))
        return true;
    if (!exists(path))
        rename(bak.c_str(), path.c_str());
    return false;
}
std::vector<Track> indexTracks(const Strings &paths, const std::string &cache, bool rebuild) {
    Records previous = rebuild ? Records{} : loadRecords(cache), next;
    std::vector<Track> result;
    result.reserve(paths.size());
    for (auto &p : paths) {
        struct stat st{};
        stat(p.c_str(), &st);
        auto key = "2/" + std::to_string(st.st_size) + "/" + std::to_string(st.st_mtime);
        auto it = previous.find(p);
        Track t;
        if (it != previous.end() && it->second.size() == 7 && it->second[0] == key) {
            auto &v = it->second;
            t = {v[1],
                 v[2],
                 v[3],
                 strtol(v[4].c_str(), nullptr, 10),
                 unsigned(strtoul(v[5].c_str(), nullptr, 10)),
                 v[6]};
            if (t.picture < 0 || t.bytes > (2u << 20) || t.picture > st.st_size ||
                t.bytes > st.st_size - t.picture)
                t = readTags(p);
        } else
            t = readTags(p);
        next[p] = {
            key,    t.title, t.artist, t.album, std::to_string(t.picture), std::to_string(t.bytes),
            t.genre};
        result.push_back(std::move(t));
    }
    if (next != previous)
        saveRecords(cache, next);
    return result;
}
