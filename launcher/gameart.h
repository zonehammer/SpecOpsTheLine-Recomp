// The game's own lettering, for the launcher (menu_ui.h) and the F1 menu (xenia_bridge.cpp): read
// from the player's own extracted disc each time, never shipped. Without the files (before Setup,
// in the GitHub builds) both use a narrow Arial instead.
//
// game/extracted/Packages/<language>/w_main_world.xen: a 0x190-byte header, then a zlib stream with
// a list of what is inside (20 bytes each: place / 16, name's hash, size, name, kind). The fonts are
// kind 5; the menus' is the one 87 high. A font: its letters from 0x40 on (character, x, y, width,
// height), its picture (DXT3, not tiled, 16-bit words turned round) from 0x1000 on.
#pragma once

#include "deflate.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace sotl::gameart
{
    using Bytes = std::vector<uint8_t>;
    struct Sheet
    {
        int w = 0, h = 0;
        Bytes rgba;
    };
    // By character, to 0xFF. x, y, w, h: in the letters' picture; left, top: from the pen, which stands on the
    // line; step: to the next letter.
    struct Glyph { int x = 0, y = 0, w = 0, h = 0, left = 0, top = 0; float step = 0; bool there = false; };
    struct Face
    {
        float em = 0;   // the size it was drawn at; capitals are 0.72 of it
        std::array<Glyph, 256> glyph{};
    };
    struct Art
    {
        Sheet letters;             // white, the shape in alpha
        std::vector<Face> faces;   // smallest first; the smaller ones are made here from the game's
        // The face to draw letters `px` high with: the nearest that isn't much smaller.
        const Face* For(float px) const
        {
            for (const Face& f : faces)
                if (f.em >= px * 0.85f)
                    return &f;
            return faces.empty() ? nullptr : &faces.back();
        }
    };

    inline uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
    inline uint32_t Be16(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }

    inline bool ReadLetters(const std::filesystem::path& path, Art& art)
    {
        std::ifstream f(path, std::ios::binary);
        const Bytes file{ std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>() };
        constexpr size_t kHead = 0x190, kPicture = 0x1000, kSide = 1024, kFont = kPicture + kSide * kSide;
        const uint8_t mark[2] = { 0x78, 0xDA };
        if (file.size() < kHead + 64)
            return false;
        const size_t from = size_t(std::search(file.begin() + 16, file.end(), mark, mark + 2) - file.begin());
        Bytes data;
        if (from >= file.size() || !zip::Inflate(&file[from], file.size() - from, data, 64u << 20))
            return false;
        // The places are counted from the file's start, header and all.
        const uint32_t count = Be32(&file[12]);
        const uint8_t* font = nullptr;
        for (uint32_t i = 0; i < count && i < 4096 && size_t(i + 1) * 20 <= data.size(); i++)
        {
            const uint8_t* e = &data[size_t(i) * 20];
            const size_t at = size_t(Be32(e)) * 16;
            if (Be32(e + 16) >> 2 == 5 && at >= kHead && at - kHead + kFont <= data.size() && Be32(&data[at - kHead + 0x24]) == 0x42AE0000)   // 87.0
                font = &data[at - kHead];
        }
        if (!font)
            return false;

        constexpr float kEm = 78, kCell = 85;
        constexpr int kFoot = 72;   // the line, from a letter's top
        Face face;
        face.em = kEm;
        const uint32_t letters = Be32(font + 0x30);
        for (uint32_t i = 0; i < letters && i < 400; i++)
        {
            const uint8_t* g = font + 0x40 + i * 8;
            const uint32_t c = Be16(g);
            if (c < 32 || c > 255)
                continue;
            Glyph& to = face.glyph[c];
            to = { int(Be16(g + 2)), int(Be16(g + 4)), g[6], g[7], 0, -kFoot, float(g[6]) + 1, true };
            if (to.x + to.w > int(kSide) || to.y + to.h > int(kSide) || to.h > int(kCell) + 1)
                return false;
        }
        if (!face.glyph['e'].there || !face.glyph['H'].there)
            return false;

        Sheet& s = art.letters;
        s.w = s.h = int(kSide);
        s.rgba.assign(kSide * kSide * 4, 255);
        const uint8_t* picture = font + kPicture;
        for (size_t by = 0; by < kSide / 4; by++)
            for (size_t bx = 0; bx < kSide / 4; bx++)
                for (size_t i = 0; i < 16; i++)
                {
                    const uint8_t two = picture[((by * (kSide / 4) + bx) * 16 + i / 2) ^ 1];
                    s.rgba[((by * 4 + i / 4) * kSide + bx * 4 + i % 4) * 4 + 3] = uint8_t((i & 1 ? two >> 4 : two & 15) * 17);
                }
        // The percent sign is cut off half way in the font's picture. It is the same turned round, so
        // the rest is made from the first half, in a free place after the last letters.
        if (Glyph& g = face.glyph['%']; g.x == 209 && g.y == 1 && g.w == 41)
        {
            constexpr int kX = 660, kY = 440, kFrom = 14, kHigh = 62, kWide = 62;
            for (int y = 0; y < kHigh; y++)
                for (int x = 0; x < kWide; x++)
                {
                    const bool half = x + g.x > 241;
                    const int fx = half ? 483 - (x + g.x) : x + g.x, fy = (half ? 89 - (y + kFrom) : y + kFrom) + g.y;
                    s.rgba[(size_t(kY + y) * kSide + size_t(kX + x)) * 4 + 3] = fx >= g.x && fy >= 0 ? s.rgba[(size_t(fy) * kSide + size_t(fx)) * 4 + 3] : 0;
                }
            g = { kX, kY, kWide, kHigh, 0, kFrom - kFoot, float(kWide) + 1, true };
        }
        // Smaller ones, evened out, into the empty lower half: shrunk as it is drawn, the large one's
        // worn edges would sparkle.
        for (int y = kSide / 2; y < int(kSide); y++)
            for (int x = 0; x < int(kSide); x++)
                s.rgba[(size_t(y) * kSide + size_t(x)) * 4 + 3] = 0;
        for (const int part : { 4, 3, 2 })   // 1/4, 1/3 and 1/2 of the size
        {
            const int left = part == 2 ? 0 : int(kSide) / 2, up = int(kSide) / 2 + (part == 4 ? int(kSide) / 4 : 0);   // side by side
            const int wide = int(kSide) / part, high = int(kSide) / 2 / part;
            for (int y = 0; y < high; y++)
                for (int x = 0; x < wide; x++)
                {
                    int sum = 0;
                    for (int j = 0; j < part; j++)
                        for (int i = 0; i < part; i++)
                            sum += s.rgba[(size_t(y * part + j) * kSide + size_t(x * part + i)) * 4 + 3];
                    s.rgba[(size_t(up + y) * kSide + size_t(left + x)) * 4 + 3] = uint8_t(sum / (part * part));
                }
            Face less;
            less.em = kEm / float(part);
            for (size_t c = 32; c < 256; c++)
                if (const Glyph& g = face.glyph[c]; g.there)
                {
                    // Whole pixels, with what is left over put beside the pen by the nearest one.
                    const int x0 = g.x / part, x1 = std::min(wide, (g.x + g.w + part - 1) / part), y0 = g.y / part, y1 = std::min(high, (g.y + g.h + part - 1) / part);
                    less.glyph[c] = { left + x0, up + y0, x1 - x0, y1 - y0, 0, int(std::lround((float(y0 * part - g.y) + float(g.top)) / float(part))), g.step / float(part), true };
                }
            art.faces.push_back(less);
        }
        art.faces.push_back(face);
        return true;
    }

    // game/extracted, once it is known; Get() reads what is there.
    inline std::filesystem::path& Disc()
    {
        static std::filesystem::path dir;
        return dir;
    }
    inline const Art& Get()
    {
        static Art art;
        static std::filesystem::path from;
        if (!Disc().empty() && from != Disc())
        {
            from = Disc();
            art = {};
            for (const char* language : { "us", "uk", "f", "it", "e" })
                if (art.faces.empty() && !ReadLetters(from / "Packages" / language / "w_main_world.xen", art))
                    art = {};
        }
        return art;
    }
    // The text with the few signs the font lacks put another way.
    inline std::wstring Plain(const std::wstring& text)
    {
        std::wstring out;
        for (wchar_t c : text)
            if (c == 0x2026)
                out += L"...";
            else
                out += c == 0x2013 || c == 0x2014 ? L'-' : c == 0x2018 || c == 0x2019 ? L'\'' : c == 0xD7 ? L'x' : c == 0xA0 ? L' ' : c;
        return out;
    }

    // Draws part of a sheet at dx0, dy0 - dx1, dy1 of a picture w x h, evened out.
    // put(x, y, a), a: 0 - 1.
    template <class Put>
    void Stretch(const Sheet& s, float sx0, float sy0, float sx1, float sy1, float dx0, float dy0, float dx1, float dy1, int w, int h, Put put)
    {
        if (!s.w || dx1 <= dx0 || dy1 <= dy0)
            return;
        const float kx = (sx1 - sx0) / (dx1 - dx0), ky = (sy1 - sy0) / (dy1 - dy0);
        const int nx = std::clamp(int(std::ceil(std::fabs(kx))), 1, 4), ny = std::clamp(int(std::ceil(std::fabs(ky))), 1, 4);
        const int left = std::max(0, int(sx0)), right = std::min(s.w, int(std::ceil(sx1))) - 1, top = std::max(0, int(sy0)), bottom = std::min(s.h, int(std::ceil(sy1))) - 1;
        for (int y = std::max(0, int(std::floor(dy0))); y < std::min(h, int(std::ceil(dy1))); y++)
            for (int x = std::max(0, int(std::floor(dx0))); x < std::min(w, int(std::ceil(dx1))); x++)
            {
                float sum = 0;
                for (int j = 0; j < ny; j++)
                    for (int i = 0; i < nx; i++)
                    {
                        const float px = float(x) + (float(i) + 0.5f) / float(nx), py = float(y) + (float(j) + 0.5f) / float(ny);
                        if (px < dx0 || px >= dx1 || py < dy0 || py >= dy1)
                            continue;
                        const float u = sx0 + (px - dx0) * kx - 0.5f, v = sy0 + (py - dy0) * ky - 0.5f, fu = std::floor(u), fv = std::floor(v);
                        for (int c = 0; c < 4; c++)
                        {
                            const int tx = std::clamp(int(fu) + (c & 1), left, right), ty = std::clamp(int(fv) + (c >> 1), top, bottom);
                            sum += (c & 1 ? u - fu : 1 - u + fu) * (c >> 1 ? v - fv : 1 - v + fv) * float(s.rgba[(size_t(ty) * size_t(s.w) + size_t(tx)) * 4 + 3]);
                        }
                    }
                if (sum > 0)
                    put(x, y, sum / (255.0f * float(nx * ny)));
            }
    }
}
