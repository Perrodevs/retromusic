#include "audio/player.hpp"
#include "library/library.hpp"
#include "media/buddies.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <fstream>
#include <malloc.h>
#include <set>
#include <sys/stat.h>

using namespace ui;
namespace {
const char *tabs[] = {"Inicio", "Buscar", "Biblioteca", "Buddy"};
const char *modes[] = {"Álbum", "Buddy", "Vinilo", "Visualizador"};
const char *filters[] = {"Todas", "Favoritas", "Artista"};
const std::string config = "sdmc:/3ds/RetroMusic/";
std::string timecode(float s) {
    char b[20];
    int n = std::max(0, (int)s);
    snprintf(b, sizeof b, "%d:%02d", n / 60, n % 60);
    return b;
}
std::string lower(std::string s) {
    for (auto &c : s)
        c = std::tolower((unsigned char)c);
    return s;
}
std::string status(Status s) {
    switch (s) {
    case Status::Playing:
        return "Reproduciendo";
    case Status::Paused:
        return "En pausa";
    case Status::Ended:
        return "Fin de la cola";
    case Status::NoDSP:
        return "Revisa tu DSP";
    case Status::Invalid:
        return "MP3 ilegible";
    case Status::NoMemory:
        return "Memoria insuficiente";
    default:
        return "Listo";
    }
}
struct App {
    std::vector<std::string> paths = scanMusic("sdmc:/Music");
    std::vector<Track> info;
    Player player{paths};
    Design d;
    Buddies buddies;
    std::set<std::string> fav;
    std::vector<int> rows;
    std::vector<std::string> artists;
    size_t artistIndex = 0;
    int tab = 0, mode = 0, filter = 0, cursor = 0, first = 0, buddyFirst = 0, previousTrack = -1;
    bool choosing = false, typing = false, shuffle = false;
    std::string query, notice;
    u64 transition = 0, noticeUntil = 0, last = osGetTime();
    float angle = 0, speed = 0;
    Playback s;
    unsigned accent = lav, theme = lav, startColor = lav, targetColor = lav;
    u64 colorStart = 0;
    unsigned surface = card, ground = bg;
    App() {
        mkdir("sdmc:/3ds", 0777);
        mkdir(config.c_str(), 0777);
        std::set<std::string> artistNames;
        for (auto &p : paths) {
            info.push_back(readTags(p));
            artistNames.insert(info.back().artist);
        }
        artists.assign(artistNames.begin(), artistNames.end());
        std::ifstream f(config + "favorites.txt");
        std::string p;
        while (std::getline(f, p))
            fav.insert(p);
        srand(osGetTime());
        refresh();
    }
    void message(std::string msg) {
        notice = msg;
        noticeUntil = osGetTime() + 1800;
    }
    void favorite() {
        if (s.track < 0)
            return;
        auto key = paths[s.track];
        if (fav.count(key))
            fav.erase(key);
        else
            fav.insert(key);
        std::string tmp = config + "favorites.tmp";
        std::ofstream out(tmp);
        for (auto &p : fav)
            out << p << '\n';
        out.close();
        if (!out || rename(tmp.c_str(), (config + "favorites.txt").c_str()))
            message("No se pudo guardar");
        refresh();
    }
    void refresh() {
        rows.clear();
        auto q = lower(query);
        for (int i = 0; i < (int)paths.size(); ++i) {
            auto &t = info[i];
            if (tab == 2 && filter == 1 && !fav.count(paths[i]))
                continue;
            if (tab == 2 && filter == 2 && !artists.empty() && t.artist != artists[artistIndex])
                continue;
            if (tab == 1 && lower(t.title + " " + t.artist + " " + t.album).find(q) == std::string::npos)
                continue;
            rows.push_back(i);
        }
        cursor = std::clamp(cursor, 0, std::max(0, (int)rows.size() - 1));
        first = cursor / 3 * 3;
    }
    void openTab(int n) {
        tab = n;
        cursor = first = 0;
        typing = choosing = false;
        refresh();
    }
    void setMode(int n) {
        mode = n;
        choosing = false;
        transition = osGetTime();
    }
    void play(int i) { player.send(i == s.track ? Action::Toggle : Action::Play, i); }
    void choose(int i) {
        if (!buddies.select(i))
            message("Importa el archivo autorizado");
        else {
            setMode(1);
            shuffle = false;
        }
    }
    void touch(int x, int y) {
        if (y >= 208) {
            openTab(std::min(3, x / 80));
            return;
        }
        if (y >= 169) {
            if (x >= 281)
                player.send(Action::Next);
            else if (x >= 248)
                player.send(Action::Toggle);
            else if (x >= 215)
                favorite();
            else
                choosing = !choosing;
            return;
        }
        if (choosing && y >= 140 && y < 169) {
            player.send(Action::Volume, x < 160 ? -10 : 10);
            return;
        }
        if (choosing) {
            if (y >= 39 && y < 139)
                setMode(std::min(3, (y - 39) / 25));
            else
                choosing = false;
            return;
        }
        if (x >= 245 && y < 33) {
            choosing = true;
            typing = false;
            return;
        }
        if (typing) {
            if (y < 50) {
                typing = false;
                return;
            }
            const char *keys[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
            int row = (y - 50) / 27;
            if (row < 3) {
                int col = (x - 5) / 31;
                if (col >= 0 && col < (int)strlen(keys[row]) && query.size() < 60)
                    query += keys[row][col];
            } else if (x < 100) {
                if (!query.empty())
                    query.pop_back();
            } else if (x < 211) {
                if (query.size() < 60)
                    query += ' ';
            } else
                typing = false;
            cursor = 0;
            refresh();
            return;
        }
        if (tab == 3) {
            if (y >= 34 && y < 62) {
                if (x < 95) {
                    choose(-1);
                } else if (x < 205) {
                    shuffle = !shuffle;
                    if (shuffle) {
                        buddies.randomize();
                        setMode(1);
                    }
                } else
                    buddyFirst = (buddyFirst + 3 >= (int)buddies.list.size() ? 0 : buddyFirst + 3);
                return;
            }
            if (y >= 65 && y < 158) {
                int i = buddyFirst + (y - 65) / 31;
                if (i < (int)buddies.list.size())
                    choose(i);
            }
            return;
        }
        if (tab == 0) {
            if (y >= 36 && y < 110 && !paths.empty())
                play(s.track < 0 ? 0 : s.track);
            else if (y >= 119) {
                if (x < 156) {
                    openTab(2);
                    filter = 1;
                    refresh();
                } else
                    openTab(3);
            }
            return;
        }
        if (y >= 34 && y < 61) {
            if (tab == 1) {
                typing = true;
                return;
            }
            int next = std::min(2, x / 106);
            if (next == 2 && filter == 2 && !artists.empty())
                artistIndex = (artistIndex + 1) % artists.size();
            filter = next;
            cursor = 0;
            refresh();
            return;
        }
        if (y >= 63 && y < 157) {
            int pos = first + (y - 63) / 31;
            if (pos < (int)rows.size()) {
                cursor = pos;
                play(rows[pos]);
            }
        }
        if (y >= 157 && rows.size() > 3) {
            cursor = x < 160 ? std::max(0, first - 3) : std::min((int)rows.size() - 1, first + 3);
            first = cursor / 3 * 3;
        }
    }
    void input(u32 k) {
        if (k & KEY_SELECT)
            openTab((tab + 1) % 4);
        if (k & KEY_X)
            setMode((mode + 1) % 4);
        if (k & KEY_L)
            player.send(Action::Previous);
        if (k & KEY_R)
            player.send(Action::Next);
        if (k & KEY_Y)
            favorite();
        if (k & KEY_B) {
            if (typing || choosing) {
                typing = choosing = false;
            } else
                player.send(Action::Stop);
        }
        if (k & KEY_LEFT)
            player.send(Action::Seek, -5);
        if (k & KEY_RIGHT)
            player.send(Action::Seek, 5);
        if (k & KEY_UP) {
            if (tab == 3)
                buddyFirst = std::max(0, buddyFirst - 1);
            else
                cursor = std::max(0, cursor - 1);
        }
        if (k & KEY_DOWN) {
            if (tab == 3)
                buddyFirst = std::min((int)buddies.list.size() - 1, buddyFirst + 1);
            else
                cursor = std::min(std::max(0, (int)rows.size() - 1), cursor + 1);
        }
        first = cursor / 3 * 3;
        if (k & KEY_A) {
            if (tab == 3)
                choose(buddyFirst);
            else if (tab == 0)
                player.send(Action::Toggle);
            else if (!rows.empty())
                play(rows[cursor]);
        }
        if (k & KEY_TOUCH) {
            touchPosition p;
            hidTouchRead(&p);
            touch(p.px, p.py);
        }
    }
    void waves(int x, int y, int w, int h) {
        for (int i = 0; i < 32; ++i) {
            float amp = 2 + std::min(1.f, s.envelope[i] * 3) * h;
            round(x + i * w / 32.f, y - amp / 2, w / 32.f * .58f, amp, 1, mix(accent, paper, i / 70.f));
        }
    }
    void upper() {
        auto now = osGetTime();
        int i = s.track;
        Track empty{"Elige una pista", "Biblioteca SD", "", 0, 0};
        auto &t = i < 0 ? empty : info[i];
        auto &img = d.art(i, info, paths);
        if (targetColor != img.dominant) {
            startColor = theme;
            targetColor = img.dominant;
            colorStart = now;
        }
        float f = std::min(1.f, (now - colorStart) / 650.f);
        theme = mix(startColor, targetColor, f*f*(3-2*f));
        accent = mix(theme, 0xffffff, .50f);
        surface = mix(card, theme, .19f);
        ground = mix(bg, theme, .08f);
        unsigned glow = mix(ground, theme, .48f);
        C2D_DrawRectangle(0, 0, 0, 400, 240, ink(glow), ink(ground), ink(mix(ground, theme, .17f)), ink(ground));
        d.text("RetroMusic", 16, 6, 16, paper);
        d.text("MIDNIGHT  /  " + std::string(modes[mode]), 244, 12, 10, accent);
        if (mode == 0 || mode == 2) {
            if (mode == 0) {
                round(8, 31, 167, 167, 8, surface);
                if (img.valid) img.fit(11, 34, 161, 161);
                else d.text("Sin carátula", 37, 102, 16, soft);
            } else {
                float elapsed = std::min<u64>(100, now - last) / 1000.f;
                speed += (float(s.status == Status::Playing) - speed) * std::min(1.f, elapsed * 5);
                angle = fmodf(angle + speed * elapsed, 6.28318f);
                disc(91, 116, 73, 0x30303b);
                for (int r = 69; r >= 30; r -= 5) {
                    disc(91, 116, r, 0x43424d);
                    disc(91, 116, r - 1, 0x23232c);
                }
                disc(91, 116, 28, accent);
                img.fit(69, 94, 44, 44);
                disc(91, 116, 3, bg);
                line(91 + cosf(angle) * 33, 116 + sinf(angle) * 33, 91 + cosf(angle) * 69,
                     116 + sinf(angle) * 69, 0x777182, 2);
            }
            d.text(status(s.status), 180, 53, 10, accent);
            d.text(t.title, 179, 74, 22, paper, 209);
            d.text(t.artist.empty() ? "Artista desconocido" : t.artist, 180, 108, 14, paper, 204);
            d.text(t.album.empty() ? "Música local" : t.album, 180, 130, 11, soft, 203);
            waves(181, 174, 198, 26);
        } else if (mode == 1) {
            if (buddies.selected >= 0)
                buddies.draw(8, 31, 384, 153);
            else {
                d.text("Elige tu Music Buddy", 21, 84, 22);
                d.text("Importa un clip autorizado desde la SD.", 22, 117, 13, soft);
            }
            d.text(t.title, 16, 181, 13, paper, 263);
            d.text(status(s.status), 288, 184, 10, accent);
        } else {
            img.fit(15, 38, 52, 52);
            d.text(t.title, 76, 39, 22, paper, 304);
            d.text(t.artist, 76, 70, 12, soft, 300);
            waves(18, 141, 368, 88);
        }
        last = now;
        rect(16, 205, 368, 3, card);
        rect(16, 205, 368 * (s.duration ? std::clamp(s.seconds / s.duration, 0.f, 1.f) : 0), 3, accent);
        d.text(timecode(s.seconds), 16, 214, 11, soft);
        d.text(timecode(s.duration), 353, 214, 11, soft);
        if (now - transition < 180)
            rect(0, 32, 400, 171, bg, 160 * (180 - (now - transition)) / 180);
    }
    void lowerScreen() {
        int i = s.track;
        auto &img = d.art(i, info, paths);
        C2D_DrawRectangle(0,0,0,320,240,ink(mix(ground,theme,.28f)),ink(surface),ink(ground),ink(ground));
        d.text(choosing ? "Modo visual" : tabs[tab], 10, 1, 21);
        round(247, 5, 64, 22, 11, surface);
        d.text("Vista  +", 257, 7, 11, accent);
        if (choosing) {
            for (int j = 0; j < 4; ++j) {
                round(8, 39 + j * 25, 304, 24, 7, j == mode ? mix(surface, accent, .24f) : surface);
                d.text(modes[j], 19, 41 + j * 25, 13);
            }
            d.text("Volumen  -", 22, 143, 12, accent);
            d.text(std::to_string((int)roundf(s.volume * 100)) + " %", 135, 143, 12);
            d.text("Volumen  +", 225, 143, 12, accent);
        } else if (typing) {
            d.text(query.empty() ? "Escribe para buscar" : query, 12, 28, 12, accent, 294);
            const char *keys[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
            for (int r = 0; r < 3; ++r)
                for (int n = 0; keys[r][n]; ++n) {
                    round(5 + n * 31, 51 + r * 27, 28, 24, 5, surface);
                    d.text(std::string(1, keys[r][n]), 14 + n * 31, 53 + r * 27, 14);
                }
            d.text("Borrar", 20, 137, 13, accent);
            d.text("Espacio", 128, 137, 13);
            d.text("Listo", 252, 137, 13, accent);
        } else if (tab == 3) {
            d.text("Apagar", 11, 38, 12, buddies.selected < 0 ? accent : soft);
            d.text(shuffle ? "Aleatorio ON" : "Aleatorio", 102, 38, 12, shuffle ? accent : soft);
            d.text("Más   >", 246, 38, 12, accent);
            for (int j = 0; j < 3 && buddyFirst + j < (int)buddies.list.size(); ++j) {
                int b = buddyFirst + j;
                auto &item = buddies.list[b];
                round(7, 65 + 31 * j, 306, 28, 7, surface);
                icon(3, 23, 79 + 31 * j, b == buddies.selected ? accent : soft);
                d.text(item.title, 39, 69 + 31 * j, 13, paper, 185);
                d.text(item.available ? (b == buddies.selected ? "Activo" : "Local") : "Por importar",
                       229, 71 + 31 * j, 10, item.available ? accent : soft);
            }
        } else if (tab == 0) {
            int home = i >= 0 ? i : paths.empty() ? -1 : 0;
            round(8, 36, 304, 78, 10, mix(surface, accent, .17f));
            auto &a = d.art(home, info, paths);
            a.fit(13, 42, 65, 65);
            d.text(i >= 0 ? "EN ESCUCHA" : "DESDE TU SD", 91, 43, 9, accent);
            d.text(home >= 0 ? info[home].title : "Biblioteca vacía", 90, 61, 17, paper, 207);
            d.text(home >= 0 ? info[home].artist : "Agrega MP3 en /Music", 91, 88, 12, soft, 204);
            round(8, 124, 147, 34, 8, surface);
            icon(6, 24, 141, accent);
            d.text("Favoritas", 38, 130, 14);
            round(164, 124, 148, 34, 8, surface);
            icon(3, 181, 141, accent);
            d.text("Music Buddies", 195, 131, 13);
        } else {
            if (tab == 1) {
                round(8, 34, 304, 25, 10, surface);
                icon(1, 22, 47, soft);
                d.text(query.empty() ? "Buscar canción, artista o álbum" : query, 37, 37, 12, soft, 264);
            } else
                for (int j = 0; j < 3; ++j) {
                    round(7 + j * 104, 34, 98, 23, 10, j == filter ? mix(surface, accent, .28f) : surface);
                    std::string title = filters[j];
                    if (j == 2 && filter == 2 && !artists.empty())
                        title = artists[artistIndex].empty() ? "Sin artista" : artists[artistIndex];
                    d.text(title, 16 + j * 104, 37, 11, j == filter ? paper : soft, 84);
                }
            for (int j = 0; j < 3 && first + j < (int)rows.size(); ++j) {
                int idx = rows[first + j];
                int y = 63 + j * 31;
                round(7, y, 306, 29, 6, first + j == cursor ? mix(surface, accent, .12f) : surface);
                d.art(idx, info, paths).fit(11, y + 2, 25, 25);
                d.text(info[idx].title, 44, y, 13, paper, 228);
                d.text(info[idx].artist.empty() ? "Música local" : info[idx].artist, 44, y + 16, 9, soft,
                       225);
                if (i == idx)
                    icon(4, 291, y + 14, accent);
            }
            if (rows.empty())
                d.text("Sin canciones en esta vista", 13, 90, 13, soft);
            if (rows.size() > 3) {
                d.text("< Anterior", 12, 155, 9, accent);
                d.text("Siguiente >", 247, 155, 9, accent);
            }
        }
        round(5, 169, 310, 36, 8, mix(surface, accent, .22f));
        img.fit(9, 173, 28, 28);
        d.text(i >= 0 ? info[i].title : "Sin reproducción", 44, 170, 13, paper, 168);
        d.text(i >= 0 && !info[i].artist.empty() ? info[i].artist : status(s.status), 44, 188, 10, soft,
               166);
        icon(6, 230, 187, i >= 0 && fav.count(paths[i]) ? accent : soft);
        disc(265,187,12,accent);
        icon(s.status == Status::Playing ? 5 : 4, 265, 187, ground);
        icon(7, 298, 187, accent);
        rect(0, 208, 320, 32, ground);
        for (int j = 0; j < 4; ++j) {
            unsigned c = j == tab ? accent : soft;
            if (j == tab)
                round(j * 80 + 12, 208, 55, 2, 1, c);
            icon(j, 40 + j * 80, 218, c);
            d.text(tabs[j], 40 + j * 80 - std::string(tabs[j]).size() * 2.5f, 226, 10, c);
        }
        if (osGetTime() < noticeUntil) {
            round(9, 133, 302, 29, 6, 0x382841);
            d.text(notice, 20, 138, 12);
        }
    }
};
} // namespace
int main() {
    gfxInitDefault();
    romfsInit();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
        return 1;
    if (!C2D_Init(8192))
        return 1;
    C2D_Prepare();
    auto *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    auto *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    {
        App app;
        struct stat flag{};
        bool measure = stat((config + "measure.flag").c_str(), &flag) == 0;
        u64 sampled = 0;
        while (aptMainLoop()) {
            hidScanInput();
            u32 keys = hidKeysDown();
            if (keys & KEY_START)
                break;
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            app.s = app.player.state();
            app.input(keys);
            if (app.shuffle && app.previousTrack != app.s.track && app.s.track >= 0)
                app.buddies.randomize();
            app.previousTrack = app.s.track;
            if (measure && osGetTime() - sampled >= 10000) {
                sampled = osGetTime();
                FILE *f = fopen((config + "session.csv").c_str(), "a");
                if (f) {
                    fprintf(f, "%llu,%d,%d,%d,%.2f,%u,%u,%d,%u\n", (unsigned long long)sampled,
                            app.s.track, app.mode, app.buddies.selected, app.s.seconds,
                            app.s.drainedQueues, (unsigned)linearSpaceFree(), mallinfo().uordblks,
                            (unsigned)app.s.status);
                    fclose(f);
                }
            }
            C2D_TargetClear(top, ink(bg));
            C2D_SceneBegin(top);
            app.upper();
            C2D_TargetClear(bot, ink(bg));
            C2D_SceneBegin(bot);
            app.lowerScreen();
            C3D_FrameEnd(0);
        }
        C3D_FrameSync();
    }
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
