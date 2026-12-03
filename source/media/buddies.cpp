#include "buddies.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <cstring>
#include <cstdlib>

static const std::string root = "sdmc:/3ds/RetroMusic/buddies/";
Buddies::Buddies() {
    const char *ids[] = {"teclado",
                         "1108116163805986533",
                         "2600291139523033987",
                         "1047841227437985837",
                         "4119028543661935555",
                         "18390394343107465318"};
    const char *names[] = {"Turno de noche",         "Siesta sobre el teclado", "Después de medianoche",
                           "Audífonos en el jardín", "Diadema rosa · sí",       "Diadema rosa · no"};
    for (int i = 0; i < 6; i++) {
        std::string path = root + ids[i] + "/buddy.rmb";
        struct stat st{};
        list.push_back({names[i], path, stat(path.c_str(), &st) == 0});
    }
    DIR *dir = opendir(root.c_str());
    if (!dir)
        return;
    while (auto *e = readdir(dir)) {
        if (e->d_name[0] == '.' || list.size() >= 64)
            continue;
        std::string path = root + e->d_name + "/buddy.rmb";
        struct stat st{};
        if (stat(path.c_str(), &st) ||
            std::any_of(list.begin(), list.end(), [&](auto &b) { return b.path == path; }))
            continue;
        list.push_back({e->d_name, path, true});
    }
    closedir(dir);
}
bool Buddies::readPage(int index) {
    auto &p = pages[index % 2];
    if (p.index == index)
        return true;
    bool full = header.magic[3] == '2';
    unsigned bytes = header.tw * header.th * (full ? 4 : 2);
    if (!p.image.valid && !p.image.allocate(header.tw, header.th, full ? GPU_RGBA8 : GPU_RGBA4))
        return false;
    if (fseek(file, sizeof(Header) + (long)index * bytes, SEEK_SET) ||
        fread(p.image.tex.data, 1, bytes, file) != bytes)
        return false;
    C3D_TexFlush(&p.image.tex);
    p.index = index;
    return true;
}
bool Buddies::select(int idx) {
    if (idx >= 0 && (idx >= (int)list.size() || !list[idx].available))
        return false;
    if (file) {
        fclose(file);
        file = nullptr;
    }
    for (auto &p : pages) {
        p.image.clear();
        p.index = -1;
    }
    selected = -1;
    if (idx < 0)
        return true;
    file = fopen(list[idx].path.c_str(), "rb");
    if (!file)
        return false;
    auto power = [](unsigned n) { return n >= 8 && n <= 512 && !(n & (n - 1)); };
    bool valid = fread(&header, 1, sizeof(header), file) == sizeof(header) &&
                 (!memcmp(header.magic, "RMB1", 4) || !memcmp(header.magic, "RMB2", 4));
    auto &a = header;
    if (valid)
        valid = power(a.tw) && power(a.th) && a.w >= 8 && a.h >= 8 && a.w <= a.tw && a.h <= a.th &&
                a.fps && a.fps <= 30 && a.count && a.count <= 1800 && a.cols && a.rows &&
                a.cols <= a.tw / a.w && a.rows <= a.th / a.h;
    if (valid) {
        long expected = sizeof(header) + (long)((a.count + a.cols * a.rows - 1) / (a.cols * a.rows)) *
                                             a.tw * a.th * (a.magic[3] == '2' ? 4 : 2);
        valid = !fseek(file, 0, SEEK_END) && ftell(file) == expected && readPage(0);
    }
    if (!valid) {
        fclose(file);
        file = nullptr;
        list[idx].available = false;
        return false;
    }
    selected = idx;
    started = osGetTime();
    return true;
}
void Buddies::randomize() {
    std::vector<int> available;
    for (int i = 0; i < (int)list.size(); ++i)
        if (list[i].available && i != selected)
            available.push_back(i);
    if (!available.empty())
        select(available[rand() % available.size()]);
}
void Buddies::draw(float x, float y, float w, float h) {
    if (selected < 0)
        return;
    auto &a = header;
    unsigned frame = ((osGetTime() - started) * a.fps / 1000) % a.count;
    unsigned page = frame / (a.cols * a.rows);
    if (!readPage(page)) {
        select(-1);
        return;
    }
    unsigned local = frame % (a.cols * a.rows);
    float k = std::min(w / a.w, h / a.h);
    C2D_ImageTint tint;
    C2D_AlphaImageTint(&tint, std::min(1.f, (osGetTime() - started) / 200.f));
    pages[page % 2].image.draw((local % a.cols) * a.w, (local / a.cols) * a.h, a.w, a.h,
                               x + (w - a.w * k) / 2, y + (h - a.h * k) / 2, a.w * k, a.h * k, &tint);
}
