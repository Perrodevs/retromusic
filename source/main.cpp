#include "audio/player.hpp"
#include "library/library.hpp"
#include "library/storage.hpp"
#include <numeric>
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
const char *tabs[] = {"Inicio", "Buscar", "Biblioteca", "Ajustes"};
const char *modes[] = {"Álbum", "Vinilo", "Visualizador"};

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
std::string status(Status s, bool english) {
    if (english) {
        const char *names[] = {"Ready",       "Playing",        "Paused",
                               "Queue ended", "Unreadable MP3", "Check DSP firmware",
                               "Low memory"};
        return names[(int)s];
    }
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
enum class Page {
    None,
    Welcome,
    Settings,
    About,
    Player,
    Modes,
    Queue,
    Library,
    Groups,
    Lists,
    List,
    Add,
    Append,
    Members,
    Member,
    Delete
};
struct App {
    std::vector<std::string> paths = scanMusic("sdmc:/Music");
    std::vector<Track> info;
    Player player{paths};
    Design d;
    Records lists, prefs;
    Strings history, entries, groups;
    std::vector<int> activeQueue;
    Page page = Page::None;
    int choice = 0, member = 0, sort = 0, repeat = 0, defaultMode = 0, volume = 80;
    std::string group, listName, pageTitle;
    bool english = false, adaptive = true, resume = true, economy = false, rescan = false;
    u64 checkpoint = 0;
    void panel(Page next);
    void activate(int n);
    void panelDraw();
    void panelInput(u32 k);
    void savePrefs();
    void saveSession();
    void tick();
    void startQueue(std::vector<int> q, int track);
    std::string nameInput(const std::string &initial);
    void writeLists();
    const char *tr(const char *es, const char *en) const { return english ? en : es; }

    void syncLibrary();
    const char *modeName(int i) const {
        static const char *en[] = {"Album", "Vinyl", "Visualizer"};
        return english ? en[i] : modes[i];
    }
    const char *tabName(int i) const {
        static const char *en[] = {"Home", "Search", "Library", "Settings"};
        return english ? en[i] : tabs[i];
    }

    std::set<std::string> fav;
    std::vector<int> rows;

    int tab = 0, mode = 0, filter = 0, cursor = 0, first = 0, previousTrack = -1;
    bool typing = false, shuffle = false;
    std::string query, notice;
    u64 transition = 0, noticeUntil = 0, last = osGetTime();
    float angle = 0, speed = 0;
    Playback s;
    unsigned accent = lav, theme = lav, startColor = lav, targetColor = lav;
    u64 colorStart = 0;
    unsigned surface = card, ground = bg;
    unsigned second = lav, fromSecond = lav, toSecond = lav;
    float levels[32]{};
    int gestureY = -1, gestureX = 0, gestureFirst = 0;
    bool dragging = false;
    float progress() const { return s.duration ? std::clamp(s.seconds / s.duration, 0.f, 1.f) : 0; }
    int homePicks[2]{-1, -1};
    void updateHome(int playing) {
        homePicks[0] = homePicks[1] = -1;
        int count = 0;
        for (int n = 0; n < (int)info.size() && count < 2; ++n) {
            auto same = [&](int i) {
                return i >= 0 && info[n].title == info[i].title && info[n].artist == info[i].artist;
            };
            if (!same(playing) && !same(homePicks[0]))
                homePicks[count++] = n;
        }
    }
    App(bool rebuild = false) {
        mkdir("sdmc:/3ds", 0777);
        mkdir(config.c_str(), 0777);
        info = indexTracks(paths, config + "index.bin", rebuild);
        updateHome(-1);
        lists = loadRecords(config + "lists.bin");
        prefs = loadRecords(config + "settings.bin");
        auto opt = [&](const char *k, int fallback, int hi) {
            auto it = prefs.find(k);
            return it == prefs.end() || it->second.empty()
                       ? fallback
                       : std::clamp(atoi(it->second[0].c_str()), 0, hi);
        };
        english = opt("english", 0, 1);
        adaptive = opt("adaptive", 1, 1);
        resume = opt("resume", 1, 1);
        economy = opt("economy", 0, 1);
        defaultMode = mode = opt("mode", 0, 2);
        volume = opt("volume", 80, 100);
        sort = opt("sort", 0, 3);
        repeat = opt("repeat", 0, 2);
        shuffle = opt("shuffle", 0, 1);
        auto library = loadRecords(config + "library.bin");
        history = library["history"];
        for (auto &path : library["favorites"])
            fav.insert(path);
        player.send(Action::Volume, volume - 80);
        player.send(Action::Repeat, repeat);
        activeQueue.resize(paths.size());
        std::iota(activeQueue.begin(), activeQueue.end(), 0);
        if (resume) {
            auto session = loadRecords(config + "session.bin");
            auto &v = session["last"];
            if (v.size() == 2) {
                auto it = std::find(paths.begin(), paths.end(), v[0]);
                if (it != paths.end()) {
                    player.setQueue(activeQueue, int(it - paths.begin()));
                    player.send(Action::Seek, std::clamp(atoi(v[1].c_str()), 0, 86400));
                    player.send(Action::Toggle);
                }
            }
        }
        player.send(Action::Shuffle, shuffle);
        std::ifstream f(config + "favorites.txt");
        std::string p;
        while (!library.count("migrated") && std::getline(f, p))
            fav.insert(p);
        if (!prefs.count("seen"))
            panel(Page::Welcome);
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
        syncLibrary();
        refresh();
    }
    void refresh() {
        rows.clear();
        auto q = lower(query);
        if (tab == 2 && filter == 5) {
            for (auto &p : history) {
                auto it = std::lower_bound(paths.begin(), paths.end(), p);
                if (it != paths.end() && *it == p)
                    rows.push_back(it - paths.begin());
            }
        } else {
            for (int i = 0; i < (int)paths.size(); ++i) {
                auto &t = info[i];
                if (tab == 2 &&
                    ((filter == 1 && !fav.count(paths[i])) || (filter == 2 && t.artist != group) ||
                     (filter == 3 && t.album != group) || (filter == 4 && t.genre != group)))
                    continue;
                if (tab == 1 &&
                    lower(t.title + " " + t.artist + " " + t.album + " " + t.genre).find(q) ==
                        std::string::npos)
                    continue;
                rows.push_back(i);
            }
            if (sort)
                std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) {
                    auto value = [&](int i) -> const std::string & {
                        return sort == 1 ? info[i].title : sort == 2 ? info[i].artist : info[i].album;
                    };
                    return value(a) < value(b);
                });
        }
        cursor = std::clamp(cursor, 0, std::max(0, (int)rows.size() - 1));
        first = cursor / 3 * 3;
    }
    void openTab(int n) {
        page = Page::None;
        tab = n;
        cursor = first = 0;
        typing = false;
        refresh();
        if (n == 3)
            panel(Page::Settings);
    }
    void setMode(int n) {
        mode = n;

        transition = osGetTime();
    }
    void play(int i) {
        if (i == s.track && (s.status == Status::Playing || s.status == Status::Paused)) {
            player.send(Action::Toggle);
            return;
        }
        if (tab == 1 || tab == 2)
            startQueue(rows, i);
        else {
            std::vector<int> all(paths.size());
            std::iota(all.begin(), all.end(), 0);
            startQueue(std::move(all), i);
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
                panel(Page::Player);
            return;
        }
        if (x >= 225 && y < 33) {
            panel(Page::Modes);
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
        if (tab == 0) {
            if (y >= 36 && y < 110) {
                int next = homePicks[x / 160];
                if (next >= 0)
                    play(next);
            } else if (y >= 119) {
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
                SwkbdState kb;
                swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, 64);
                swkbdSetInitialText(&kb, query.c_str());
                swkbdSetHintText(&kb, tr("Buscar música", "Search music"));
                char buf[257]{};
                if (swkbdInputText(&kb, buf, sizeof buf) == SWKBD_BUTTON_CONFIRM) {
                    query = buf;
                    cursor = 0;
                    refresh();
                }
                return;
            }
            if (x < 108)
                panel(Page::Library);
            else if (x < 212) {
                sort = (sort + 1) % 4;
                refresh();
                savePrefs();
            } else
                panel(Page::Lists);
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
        if (page != Page::None) {
            panelInput(k);
            return;
        }
        if (k & KEY_SELECT)
            openTab((tab + 1) % 4);
        if (k & KEY_X)
            setMode((mode + 1) % 3);
        if (k & KEY_L)
            player.send(Action::Previous);
        if (k & KEY_R)
            player.send(Action::Next);
        if (k & KEY_Y)
            favorite();
        if (k & KEY_B) {
            if (typing) {
                typing = false;
            } else
                player.send(Action::Stop);
        }
        if (k & KEY_LEFT)
            player.send(Action::Seek, -5);
        if (k & KEY_RIGHT)
            player.send(Action::Seek, 5);
        if (k & KEY_UP) {
            cursor = std::max(0, cursor - 1);
        }
        if (k & KEY_DOWN) {
            cursor = std::min(std::max(0, (int)rows.size() - 1), cursor + 1);
        }
        if (k & (KEY_UP | KEY_DOWN))
            first = cursor / 3 * 3;
        if (k & KEY_A) {
            if (tab == 0)
                player.send(Action::Toggle);
            else if (!rows.empty())
                play(rows[cursor]);
        }
        if (k & KEY_TOUCH) {
            touchPosition p;
            hidTouchRead(&p);
            if ((tab == 2 || tab == 1) && !typing && p.py >= 63 && p.py < 157) {
                gestureY = p.py;
                gestureX = p.px;
                gestureFirst = first;
                dragging = false;
            } else
                touch(p.px, p.py);
        }
        if (gestureY >= 0 && (hidKeysHeld() & KEY_TOUCH)) {
            touchPosition p;
            hidTouchRead(&p);
            int delta = gestureY - p.py;
            if (abs(delta) > 7)
                dragging = true;
            if (dragging) {
                first = std::clamp(gestureFirst + int(roundf(delta / 26.f)), 0,
                                   std::max(0, int(rows.size()) - 3));
                cursor = first;
            }
        }
        if (gestureY >= 0 && (hidKeysUp() & KEY_TOUCH)) {
            if (!dragging)
                touch(gestureX, gestureY);
            gestureY = -1;
        }
    }
    void waves(int x, int y, int w, int h) {
        float dt = std::min<u64>(100, osGetTime() - last) / 1000.f;
        for (int i = 0; i < 32; ++i) {
            int source = i < 16 ? 15 - i : i - 16;
            float input = s.status == Status::Playing
                              ? (s.envelope[source * 2] + s.envelope[source * 2 + 1]) * .5f
                              : 0;

            levels[i] += (input - levels[i]) * std::min(1.f, dt * (input > levels[i] ? 27.f : 7.f));
            float amp = 2 + h * std::min(1.f, levels[i] * 3.5f);
            unsigned light = mix(accent, second, source / 23.f);
            C2D_DrawRectangle(x + i * w / 32.f, y - amp / 2, 0, w / 32.f * .65f, amp, ink(light),
                              ink(light), ink(mix(ground, light, .43f)), ink(mix(ground, light, .43f)));
        }
    }
    void upper() {
        auto now = osGetTime();
        int i = s.track;
        Track empty{
            tr("Elige una pista", "Select a track"), tr("Biblioteca SD", "SD library"), "", 0, 0, {}};
        auto &t = i < 0 ? empty : info[i];
        auto &img = d.art(i, info, paths);
        if (targetColor != (adaptive ? img.dominant : lav) ||
            toSecond != (adaptive ? img.secondary : lav)) {
            startColor = theme;
            fromSecond = second;
            toSecond = adaptive ? img.secondary : lav;
            targetColor = adaptive ? img.dominant : lav;
            colorStart = now;
        }
        float f = std::min(1.f, (now - colorStart) / 650.f);
        theme = mix(startColor, targetColor, f * f * (3 - 2 * f));
        second = mix(fromSecond, toSecond, f * f * (3 - 2 * f));
        accent = mix(second, paper, .38f);
        surface = mix(card, theme, .19f);
        ground = mix(bg, theme, .08f);
        unsigned glow = mix(theme, second, .37f);
        C2D_DrawRectangle(0, 0, 0, 400, 240, ink(glow), ink(mix(ground, theme, .58f)),
                          ink(mix(ground, second, .27f)), ink(ground));
        d.text("RetroMusic", 13, 4, 16,
               ((glow >> 16) * 3 + ((glow >> 8) & 255) * 6 + (glow & 255) > 1450) ? bg : paper);
        d.text(std::string(modeName(mode)), 319, 8, 12, paper);
        if (mode == 0 || mode == 1) {
            if (mode == 0) {

                if (img.valid)
                    img.fit(10, 28, 172, 172);
                else
                    d.text(tr("Sin carátula", "No artwork"), 37, 102, 16, soft);
            } else {
                float elapsed = std::min<u64>(100, now - last) / 1000.f;
                speed += (float(s.status == Status::Playing) - speed) * std::min(1.f, elapsed * 5);
                angle = fmodf(angle + (s.status == Status::Playing ? speed : 0) * elapsed, 6.28318f);
                disc(96, 115, 82, mix(theme, accent, .45f));
                C3D_Mtx saved;
                C2D_ViewSave(&saved);
                C2D_ViewTranslate(96, 115);
                C2D_ViewRotate(angle);
                if (img.valid) {
                    int side = std::min(img.width, img.height);
                    img.draw((img.width - side) / 2, (img.height - side) / 2, side, side, -30, -30, 60,
                             60);
                }
                C2D_ViewRestore(&saved);
                C2D_ImageTint tint;
                C2D_PlainImageTint(&tint, ink(second), .10f);
                d.record.draw(0, 0, 256, 256, 14, 33, 164, 164, &tint);
                disc(96, 115, 2, ground);
            }

            d.text(t.title, 193, 56, 24, paper, 201);
            d.text(t.artist.empty() ? tr("Artista desconocido", "Unknown artist") : t.artist, 194, 93,
                   14, paper, 204);
            d.text(t.album.empty() ? tr("Música local", "Local music") : t.album, 194, 115, 11, soft,
                   203);
            waves(194, 166, 190, 25);
        } else {
            img.fit(15, 38, 52, 52);
            d.text(t.title, 76, 39, 22, paper, 304);
            d.text(t.artist, 76, 70, 12, soft, 300);
            waves(18, 141, 368, 88);
        }
        last = now;
        rect(16, 205, 368, 3, card);
        rect(16, 205, 368 * (s.duration ? std::clamp(s.seconds / s.duration, 0.f, 1.f) : 0), 3, accent);
        disc(16 + 368 * progress(), 206.5f, 3, accent);
        d.text(timecode(s.seconds), 16, 214, 11, soft);
        d.text(timecode(s.duration), 353, 214, 11, soft);
        if (now - transition < 180)
            rect(0, 32, 400, 171, bg, 160 * (180 - (now - transition)) / 180);
    }
    void lowerScreen() {
        int i = s.track;
        auto &img = d.art(i, info, paths);
        C2D_DrawRectangle(0, 0, 0, 320, 240, ink(mix(ground, second, .29f)),
                          ink(mix(ground, theme, .65f)), ink(ground), ink(ground));
        if (page != Page::None) {
            panelDraw();
        } else {
            d.text(tabName(tab), 10, 1, 21);
            round(225, 5, 88, 22, 10, ground);
            d.text(modeName(mode), 232, 8, 11, paper, 65);
            line(300, 14, 303, 17, accent);
            line(303, 17, 306, 14, accent);
            if (typing) {
                d.text(query.empty() ? tr("Escribe para buscar", "Type to search") : query, 12, 28, 12,
                       accent, 294);
                const char *keys[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
                for (int r = 0; r < 3; ++r)
                    for (int n = 0; keys[r][n]; ++n) {
                        round(5 + n * 31, 51 + r * 27, 28, 24, 5, surface);
                        d.text(std::string(1, keys[r][n]), 14 + n * 31, 53 + r * 27, 14);
                    }
                d.text(tr("Borrar", "Delete"), 20, 137, 13, accent);
                d.text(tr("Espacio", "Space"), 128, 137, 13);
                d.text(tr("Listo", "Done"), 252, 137, 13, accent);
            } else if (tab == 0) {
                d.text(tr("De tu biblioteca", "From your library"), 10, 28, 11, accent);
                for (int n = 0; n < 2; ++n) {
                    int track = homePicks[n];
                    if (track < 0)
                        break;
                    int x = 10 + 157 * n;
                    d.art(track, info, paths).fit(x, 48, 48, 48);
                    d.text(info[track].title, x + 54, 50, 13, paper, 89);
                    d.text(info[track].artist, x + 54, 73, 10, soft, 89);
                }
                if (paths.empty())
                    d.text(tr("Agrega MP3 en /Music", "Put MP3s in /Music"), 10, 62, 13);
                round(8, 124, 147, 34, 8, surface);
                icon(6, 24, 141, accent);
                d.text(tr("Favoritas", "Favorites"), 38, 130, 14);
                round(164, 124, 148, 34, 8, surface);
                icon(3, 181, 141, accent);
                d.text(tr("Ajustes", "Settings"), 195, 131, 13);
            } else {
                if (tab == 1) {
                    round(8, 34, 304, 25, 10, surface);
                    icon(1, 22, 47, soft);
                    d.text(query.empty()
                               ? tr("Buscar canción, artista o álbum", "Search song, artist or album")
                               : query,
                           37, 37, 12, soft, 264);
                } else
                    for (int j = 0; j < 3; ++j) {
                        round(7 + j * 104, 34, 98, 23, 10,
                              j == filter ? mix(surface, accent, .28f) : surface);
                        const char *orderEs[] = {"Ruta", "Título", "Artista", "Álbum"};
                        const char *orderEn[] = {"Path", "Title", "Artist", "Album"};
                        std::string title =
                            j == 0 ? (filter >= 2 && filter <= 4 ? group : tr("Colección", "Collection"))
                            : j == 1 ? (english ? orderEn[sort] : orderEs[sort])
                                     : tr("Listas", "Playlists");
                        d.text(title, 16 + j * 104, 37, 11, j == filter ? paper : soft, 84);
                    }
                for (int j = 0; j < 3 && first + j < (int)rows.size(); ++j) {
                    int idx = rows[first + j];
                    int y = 63 + j * 31;
                    if (first + j == cursor)
                        rect(5, y + 3, 2, 22, accent);
                    rect(43, y + 29, 264, 1, mix(ground, theme, .38f));
                    auto &thumb = d.art(idx, info, paths);
                    int side = std::min(thumb.width, thumb.height);
                    thumb.draw((thumb.width - side) / 2, (thumb.height - side) / 2, side, side, 11,
                               y + 2, 25, 25);
                    d.text(info[idx].title, 44, y, 13, paper, 228);
                    d.text(info[idx].artist.empty() ? tr("Música local", "Local music")
                                                    : info[idx].artist,
                           44, y + 16, 9, soft, 225);
                    if (i == idx)
                        for (int bar = 0; bar < 3; ++bar) {
                            int height = 4 + bar * 3;
                            rect(286 + bar * 3, y + 19 - height, 2, height, accent);
                        }
                }
                if (rows.empty())
                    d.text(tr("Sin canciones en esta vista", "No songs in this view"), 13, 90, 13, soft);
                if (rows.size() > 3) {
                    d.text(tr("< Anterior", "< Previous"), 12, 155, 9, accent);
                    d.text(tr("Siguiente >", "Next >"), 247, 155, 9, accent);
                }
            }
        }
        round(5, 169, 310, 36, 8, mix(surface, accent, .22f));
        img.fit(9, 173, 28, 28);
        d.text(i >= 0 ? info[i].title : tr("Sin reproducción", "Nothing playing"), 44, 170, 13, paper,
               168);
        d.text(i >= 0 && s.status != Status::Invalid && !info[i].artist.empty()
                   ? info[i].artist
                   : status(s.status, english),
               44, 188, 10, soft, 166);
        icon(6, 230, 187, i >= 0 && fav.count(paths[i]) ? accent : soft);
        disc(265, 187, 12, accent);
        icon(s.status == Status::Playing ? 5 : 4, 265, 187, ground);
        icon(7, 298, 187, accent);
        rect(10, 202, 300, 1, ground);
        rect(10, 202, 300 * progress(), 1, accent);
        rect(0, 208, 320, 32, ground);
        for (int j = 0; j < 4; ++j) {
            unsigned c = j == tab ? accent : soft;
            if (j == tab)
                round(j * 80 + 20, 211, 40, 15, 7, mix(ground, accent, .22f));
            icon(j, 40 + j * 80, 218, c);
            d.text(tabName(j), 40 + j * 80 - std::string(tabName(j)).size() * 2.5f, 226, 10, c);
        }
        if (osGetTime() < noticeUntil) {
            round(9, 133, 302, 29, 6, 0x382841);
            d.text(notice, 20, 138, 12);
        }
    }
};
#include "screens/panels.inc"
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
    bool again = false;
    do {
        App app(again);
        again = false;
        struct stat flag{};
        bool measure = stat((config + "measure.flag").c_str(), &flag) == 0;
        u64 sampled = osGetTime();
        unsigned frames = 0;
        while (aptMainLoop()) {
            hidScanInput();
            u32 keys = hidKeysDown();
            if (keys & KEY_START)
                break;
            app.s = app.player.state();
            app.input(keys);
            app.tick();
            if (app.rescan) {
                again = true;
                break;
            }
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            ++frames;
            if (measure && osGetTime() - sampled >= 10000) {
                auto now = osGetTime();
                float fps = 1000.f * frames / (now - sampled);
                sampled = now;
                frames = 0;
                FILE *f = fopen((config + "session.csv").c_str(), "a");
                if (f) {
                    fprintf(f, "%llu,%d,%d,%d,%.2f,%u,%u,%d,%u,%.2f,%.3f,%.3f,%u\n",
                            (unsigned long long)sampled, app.s.track, app.mode, -1, app.s.seconds,
                            app.s.drainedQueues, (unsigned)linearSpaceFree(), mallinfo().uordblks,
                            (unsigned)app.s.status, fps, C3D_GetProcessingTime(), C3D_GetDrawingTime(),
                            app.s.decodeMicros);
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
            if (app.economy)
                gspWaitForVBlank();
        }
        app.saveSession();
        C3D_FrameSync();
    } while (again);
    C2D_Fini();
    C3D_Fini();
    romfsExit();
    gfxExit();
    return 0;
}
