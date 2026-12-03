#include "id3.hpp"
#include "library/library.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using Byte = unsigned char;
unsigned size32(const Byte *p, bool sync) {
    unsigned value = 0;
    for (int i = 0; i < 4; ++i)
        value = (value << (sync ? 7 : 8)) | p[i];
    return value;
}
void append(std::string &out, unsigned c) {
    if (c < 32) {
        out += ' ';
        return;
    }
    if (c < 128)
        out += char(c);
    else if (c < 2048) {
        out += char(192 | (c >> 6));
        out += char(128 | (c & 63));
    } else if (c < 65536) {
        out += char(224 | (c >> 12));
        out += char(128 | ((c >> 6) & 63));
        out += char(128 | (c & 63));
    } else {
        out += char(240 | (c >> 18));
        out += char(128 | ((c >> 12) & 63));
        out += char(128 | ((c >> 6) & 63));
        out += char(128 | (c & 63));
    }
}
std::string decode(const Byte *p, size_t n) {
    if (n < 2)
        return {};
    unsigned enc = *p++;
    --n;
    std::string out;
    bool separator = false;
    if (enc == 0 || enc == 3) {
        for (size_t i = 0; i < n; ++i) {
            if (!p[i]) {
                separator = !out.empty();
                continue;
            }
            if (separator)
                out += " / ";
            separator = false;
            if (enc == 3)
                out += static_cast<char>(p[i]);
            else
                append(out, p[i]);
        }
        return out;
    }
    if (enc > 2)
        return {};
    bool le = enc == 1 && n >= 2 && p[0] == 255 && p[1] == 254;
    size_t i = (n >= 2 && ((p[0] == 254 && p[1] == 255) || le)) ? 2 : 0;
    auto unit = [&](size_t k) { return le ? p[k] | (p[k + 1] << 8) : (p[k] << 8) | p[k + 1]; };
    for (; i + 1 < n; i += 2) {
        unsigned c = unit(i);
        if (!c) {
            separator = !out.empty();
            continue;
        }
        if (c == 0xfeff)
            continue;
        if (separator)
            out += " / ";
        separator = false;
        if (c >= 0xd800 && c <= 0xdbff && i + 3 < n) {
            unsigned lo = unit(i + 2);
            if (lo >= 0xdc00 && lo <= 0xdfff) {
                c = 65536 + (c - 0xd800) * 1024 + lo - 0xdc00;
                i += 2;
            }
        }
        append(out, c >= 0xd800 && c <= 0xdfff ? 0xfffd : c);
    }
    return out;
}
} // namespace
Track readTags(const std::string &path) {
    Track t;
    t.title = trackTitle(path);
    FILE *f = fopen(path.c_str(), "rb");
    if (!f)
        return t;
    Byte h[10];
    if (fread(h, 1, 10, f) == 10 && !memcmp(h, "ID3", 3) && (h[3] == 3 || h[3] == 4) && !(h[5] & 0xc0)) {
        bool sync = h[3] == 4;
        unsigned left = std::min(size32(h + 6, true), 16u << 20);
        while (left >= 10 && fread(h, 1, 10, f) == 10 && h[0]) {
            unsigned len = size32(h + 4, sync);
            left -= 10;
            if (len > left)
                break;
            long start = ftell(f);
            std::string id(reinterpret_cast<const char *>(h), 4);
            if (!h[9] &&
                (id == "TIT2" || id == "TPE1" || id == "TALB" || id == "TCON" || id == "APIC")) {
                std::vector<Byte> buf(std::min(len, 2048u));
                if (fread(buf.data(), 1, buf.size(), f) != buf.size())
                    break;
                if (id != "APIC") {
                    auto text = decode(buf.data(), buf.size());
                    if (text.size() > 384) {
                        size_t end = 384;
                        while (end && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80)
                            --end;
                        text.resize(end);
                    }
                    if (!text.empty())
                        (id == "TIT2"   ? t.title
                         : id == "TPE1" ? t.artist
                         : id == "TCON" ? t.genre
                                        : t.album) = text;
                } else if (buf.size() > 4 && len <= (2u << 20)) {
                    size_t i = 1;
                    while (i < buf.size() && buf[i])
                        ++i;
                    if (i + 2 < buf.size()) {
                        Byte kind = buf[++i];
                        ++i;
                        size_t unit = buf[0] == 1 || buf[0] == 2 ? 2 : 1;
                        while (i + unit <= buf.size() && (buf[i] || (unit == 2 && buf[i + 1])))
                            i += unit;
                        if (i + unit <= buf.size() && (kind == 3 || !t.bytes)) {
                            i += unit;
                            t.picture = start + i;
                            t.bytes = len - i;
                        }
                    }
                }
            }
            if (fseek(f, start + len, SEEK_SET))
                break;
            left -= len;
        }
    }
    fclose(f);
    return t;
}
