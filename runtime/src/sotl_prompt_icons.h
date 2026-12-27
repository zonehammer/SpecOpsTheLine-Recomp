// Spec Ops: The Line's button pictures, drawn again: sharper for an Xbox pad, and for a
// PlayStation pad or the keyboard and mouse. Plain functions with no runtime dependencies but the
// letters' font, so they can be tried without the game (tools/button_sheet.cpp).
//
// The game has two sets, small DXT3 textures of their own, recognised by a hash of their blocks
// (LinearBlocks in prompts.cpp):
//   Disc, Plate   in play: a flat disc with a black edge and a white letter, a light grey key
//   Splat         in the menus: a black blot of ink with a dull coloured letter, or a pill or
//                 stick on it
// Everything is drawn in units of half a pixel of the game's picture (a 32 x 32 one is 64 x 64).
#pragma once
#include "sotl_letters.h"
#include "prompt_art.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <vector>

namespace sotl::icons
{
    using prompt_art::Label;
    using prompt_art::Rgba;
    using prompt_art::Seg;

    enum class Style { Xbox, PlayStation, Keyboard };
    enum class Look { Disc, Plate, Splat, Big };
    enum : int { kUp = 1, kDown = 2, kLeft = 4, kRight = 8 };

    // pad: the button, or L / R (a stick), PAD (the D-pad), HOME; ways: the directions marked on it.
    struct Button { uint64_t hash; const char* pad; Look look; int w, h, ways; };
    inline constexpr Button kButtons[] = {
        { 0x7D7F99B8D7D045E1ull, "A", Look::Disc, 32, 32, 0 },    { 0xE68D99F4A15B0AA0ull, "B", Look::Disc, 32, 32, 0 },
        { 0xCB75F79F00865D32ull, "X", Look::Disc, 32, 32, 0 },    { 0x0AED8F28EDBA025Cull, "Y", Look::Disc, 32, 32, 0 },
        { 0xD7039229B3A8099Full, "L", Look::Disc, 32, 32, 0 },    { 0xEE4D55070404461Eull, "R", Look::Disc, 32, 32, 0 },
        { 0xAD49B9FE00C17D08ull, "PAD", Look::Disc, 32, 32, 0 },  { 0x16FA33EA93A9B779ull, "PAD", Look::Disc, 32, 32, kUp },
        { 0x03A7F550B79E8F16ull, "PAD", Look::Disc, 32, 32, kDown }, { 0x06CAF479212E7D95ull, "PAD", Look::Disc, 32, 32, kLeft },
        { 0xF56EE544BCFDC846ull, "PAD", Look::Disc, 32, 32, kRight },
        { 0xF5031C34FECA5538ull, "LB", Look::Plate, 32, 32, 0 },  { 0x5C95A25C225C50AFull, "RB", Look::Plate, 32, 32, 0 },
        { 0x76B89C36C8618F20ull, "LT", Look::Plate, 32, 32, 0 },  { 0x2ED567F77D9BD415ull, "RT", Look::Plate, 32, 32, 0 },
        { 0x29F20CE950CB181Full, "START", Look::Plate, 32, 32, 0 }, { 0xEB9F4E7CE6FFD142ull, "BACK", Look::Plate, 32, 32, 0 },
        { 0xF45ED1F3C71BA650ull, "A", Look::Splat, 32, 32, 0 },   { 0xEFCF09533F964637ull, "B", Look::Splat, 32, 32, 0 },
        { 0x78695F2BB60C8BECull, "X", Look::Splat, 32, 32, 0 },   { 0x4D644F1C2EA88107ull, "Y", Look::Splat, 32, 32, 0 },
        { 0x73C4F09F25266B23ull, "A", Look::Splat, 64, 64, 0 },
        { 0xB7F4939F08BA99D0ull, "LB", Look::Splat, 64, 32, 0 },  { 0xB3BA01751B903D58ull, "RB", Look::Splat, 64, 32, 0 },
        { 0xA7D73C3D217A687Eull, "RB", Look::Splat, 128, 32, 0 },
        { 0xD3EE97643A88F28Dull, "LT", Look::Splat, 32, 64, 0 },  { 0x04E94E96DBB96FE8ull, "RT", Look::Splat, 32, 64, 0 },
        { 0xEF7C3BAEF5D293BAull, "START", Look::Splat, 32, 32, 0 }, { 0xEBDFF4319E99023Full, "BACK", Look::Splat, 32, 32, 0 },
        { 0x81E96407F082E776ull, "PAD", Look::Splat, 32, 32, 0 }, { 0x3FD1FA050B03604Full, "PAD", Look::Splat, 32, 32, kUp },
        { 0x6C256AF4C043AC6Eull, "PAD", Look::Splat, 32, 32, kDown }, { 0xB0805E97470FE168ull, "PAD", Look::Splat, 32, 32, kLeft },
        { 0xFF19DA5A6F56AC0Bull, "PAD", Look::Splat, 32, 32, kRight }, { 0x261248F300973F27ull, "PAD", Look::Splat, 32, 32, kUp | kDown },
        { 0x3AF7E1DF5BABB7E1ull, "PAD", Look::Splat, 32, 32, kLeft | kRight },
        { 0xBAA8D1A5A5DEFBC3ull, "L", Look::Splat, 32, 32, 0 },   { 0x685B2C16B661AB4Bull, "L", Look::Splat, 32, 32, kUp },
        { 0x61D0A1CE849587E5ull, "L", Look::Splat, 32, 32, kDown }, { 0xD8C41367A9960310ull, "L", Look::Splat, 32, 32, kLeft },
        { 0x7A981E7C1DED2BA7ull, "L", Look::Splat, 32, 32, kRight }, { 0x9687EB99467B1E0Dull, "L", Look::Splat, 32, 32, kUp | kDown },
        { 0xE1DC90564F242DB8ull, "L", Look::Splat, 32, 32, kLeft | kRight },
        { 0xE67AA13879B6644Full, "R", Look::Splat, 32, 32, 0 },   { 0xB1D6CF91D327ACA7ull, "R", Look::Splat, 32, 32, kUp },
        { 0x276F6F0BC1063109ull, "R", Look::Splat, 32, 32, kDown }, { 0x8D93E2CE5C713A74ull, "R", Look::Splat, 32, 32, kLeft },
        { 0xAB8BF1DA0CDE4C97ull, "R", Look::Splat, 32, 32, kRight }, { 0x991E3AFE634D66A1ull, "R", Look::Splat, 32, 32, kUp | kDown },
        { 0xAFAF87CD825FAC59ull, "R", Look::Splat, 32, 32, kLeft | kRight },
        // Whole sticks, pushed or turned round. Only the keyboard has pictures of its own for them.
        { 0x25FF9CD244A61D29ull, "L", Look::Big, 64, 64, 15 },    { 0x210BAF237625C65Eull, "L", Look::Big, 64, 64, 15 },
        { 0xE779A1FAD36F233Dull, "L", Look::Big, 64, 64, 15 },    { 0xE203570DD8925A41ull, "R", Look::Big, 64, 64, 15 },
        { 0x2D6078FFBF68CE1Bull, "R", Look::Big, 64, 64, 15 },    { 0xFBB6B484580214A1ull, "R", Look::Big, 64, 64, 15 },
        { 0xA7F066D44F538C98ull, "HOME", Look::Disc, 128, 128, 0 },
    };
    inline const Button* Find(uint32_t w, uint32_t h, uint64_t hash)
    {
        for (auto& b : kButtons)
            if (b.hash == hash && uint32_t(b.w) == w && uint32_t(b.h) == h)
                return &b;
        return nullptr;
    }

    struct Canvas
    {
        int w = 0, h = 0;
        std::vector<uint8_t> px;
    };

    // Another picture as the GPU's own filter would enlarge it.
    inline Canvas Enlarge(const std::vector<Rgba>& src, int w, int h, int scale)
    {
        Canvas c{ w * scale, h * scale, {} };
        c.px.resize(size_t(c.w) * c.h * 4);
        for (int y = 0; y < c.h; y++)
        {
            const float fy = (y + 0.5f) / scale - 0.5f;
            const int y0 = int(std::floor(fy));
            const float ty = fy - y0;
            const Rgba *up = &src[size_t(std::clamp(y0, 0, h - 1)) * w], *down = &src[size_t(std::clamp(y0 + 1, 0, h - 1)) * w];
            for (int x = 0; x < c.w; x++)
            {
                const float fx = (x + 0.5f) / scale - 0.5f;
                const int x0 = int(std::floor(fx)), l = std::clamp(x0, 0, w - 1), r = std::clamp(x0 + 1, 0, w - 1);
                const float tx = fx - x0;
                auto mix = [&](uint8_t a, uint8_t b, uint8_t d, uint8_t e) {
                    return uint8_t((a * (1 - tx) + b * tx) * (1 - ty) + (d * (1 - tx) + e * tx) * ty + 0.5f);
                };
                uint8_t* o = &c.px[(size_t(y) * c.w + x) * 4];
                o[0] = mix(up[l].r, up[r].r, down[l].r, down[r].r);
                o[1] = mix(up[l].g, up[r].g, down[l].g, down[r].g);
                o[2] = mix(up[l].b, up[r].b, down[l].b, down[r].b);
                o[3] = mix(up[l].a, up[r].a, down[l].a, down[r].a);
            }
        }
        return c;
    }

    // ---- Drawing: a function gives the colour at a point, in the texture's own pixels ----
    struct Ink
    {
        float r = 0, g = 0, b = 0, a = 0;
        void Over(float r_, float g_, float b_, float a_)
        {
            a_ = std::clamp(a_, 0.0f, 1.0f);
            const float oa = a_ + a * (1 - a_);
            if (oa <= 0)
                return;
            r = (r_ * a_ + r * a * (1 - a_)) / oa;
            g = (g_ * a_ + g * a * (1 - a_)) / oa;
            b = (b_ * a_ + b * a * (1 - a_)) / oa;
            a = oa;
        }
    };
    template <typename F>
    Canvas Paint(int w, int h, float scale, F&& shade)
    {
        Canvas c{ w, h, {} };
        c.px.resize(size_t(w) * h * 4);
        constexpr int kSub = 4;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                float sum[4] = {};
                for (int j = 0; j < kSub; j++)
                    for (int i = 0; i < kSub; i++)
                    {
                        const Ink p = shade((x + (i + 0.5f) / kSub) / scale, (y + (j + 0.5f) / kSub) / scale);
                        sum[0] += p.r * p.a, sum[1] += p.g * p.a, sum[2] += p.b * p.a, sum[3] += p.a;
                    }
                uint8_t* d = &c.px[(size_t(y) * w + x) * 4];
                if (sum[3] <= 0)
                    continue;
                for (int k = 0; k < 3; k++)
                    d[k] = uint8_t(std::clamp(sum[k] / sum[3] + 0.5f, 0.0f, 255.0f));
                d[3] = uint8_t(std::min(255.0f, sum[3] / (kSub * kSub) * 255 + 0.5f));
            }
        return c;
    }
    inline float Step(float a, float b, float v) { const float t = std::clamp((v - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
    inline float Mix(float a, float b, float t) { return a + (b - a) * t; }
    inline float RoundBox(float x, float y, float hx, float hy, float r)   // below 0 inside
    {
        const float dx = std::fabs(x) - hx + r, dy = std::fabs(y) - hy + r;
        return std::hypot(std::max(dx, 0.0f), std::max(dy, 0.0f)) + std::min(std::max(dx, dy), 0.0f) - r;
    }

    // What is on a button: letters or a sign. Dist: how far a point (from the middle) is outside.
    struct Mark
    {
        std::vector<Seg> segs;
        float width = 6, ring = 0;
        std::vector<float> field;   // letters: their distances at kField x kField points
        static constexpr int kField = 256;
        static constexpr float kReach = 60;
        float Dist(float x, float y) const
        {
            if (!field.empty())
            {
                const float k = (kField - 1) / (2 * kReach), fx = std::clamp((x + kReach) * k, 0.0f, kField - 1.001f), fy = std::clamp((y + kReach) * k, 0.0f, kField - 1.001f);
                const int i = int(fx), j = int(fy);
                const float u = fx - i, v = fy - j, *f = &field[size_t(j) * kField + i];
                return (f[0] * (1 - u) + f[1] * u) * (1 - v) + (f[kField] * (1 - u) + f[kField + 1] * u) * v;
            }
            float d = ring > 0 ? std::fabs(std::hypot(x, y) - ring) - width / 2 : 1e9f;
            for (auto& s : segs)
                d = std::min(d, prompt_art::SegDist(x, y, s) - width / 2);
            return d;
        }
        void Outline(const std::vector<Seg>& lines)
        {
            field.resize(size_t(kField) * kField);
            for (int j = 0; j < kField; j++)
                for (int i = 0; i < kField; i++)
                {
                    const float x = (2.0f * i / (kField - 1) - 1) * kReach, y = (2.0f * j / (kField - 1) - 1) * kReach;
                    float d = 1e9f;
                    int turns = 0;
                    for (auto& s : lines)
                    {
                        d = std::min(d, prompt_art::SegDist(x, y, s));
                        if ((s.y0 <= y) != (s.y1 <= y) && s.x0 + (y - s.y0) / (s.y1 - s.y0) * (s.x1 - s.x0) > x)
                            turns += s.y1 > s.y0 ? 1 : -1;
                    }
                    field[size_t(j) * kField + i] = turns ? -d : d;
                }
        }
    };
    // A word no wider and no higher than this, in the middle.
    inline Mark Words(const std::string& text, float wide, float high)
    {
        Mark m;
        if (text.size() == 1 && std::strchr("<>^v", text[0]))   // the arrow keys: a drawn arrow
        {
            const float s = high * 0.5f, k = s * 0.8f;
            const int way = text[0] == '<' ? 0 : text[0] == '>' ? 1 : text[0] == '^' ? 2 : 3;
            auto turned = [&](float a, float b, float c, float d) {   // drawn pointing left
                auto t = [&](float x, float y, float& ox, float& oy) {
                    ox = way == 0 ? x : way == 1 ? -x : y, oy = way < 2 ? y : way == 2 ? x : -x;
                };
                Seg g;
                t(a, b, g.x0, g.y0), t(c, d, g.x1, g.y1);
                m.segs.push_back(g);
            };
            turned(-s, 0, s, 0), turned(-s, 0, -s + k, -k), turned(-s, 0, -s + k, k);
            m.width = high * 0.24f;
            return m;
        }
        if (const auto lines = letters::Word(text, 0, 0, wide, high); !lines.empty())
        {
            m.Outline(lines);
            return m;
        }
        Label l;   // no font on this PC: plain strokes
        l.text = text;
        std::vector<prompt_art::Box> none;
        prompt_art::LabelStrokes(l, 0, 0, wide, high, m.segs, none, m.width);
        return m;
    }
    inline Mark Sign(char pad)   // A cross, B circle, X square, Y triangle
    {
        Mark m;
        m.width = 5.8f;
        if (pad == 'A')
            m.segs = { { -10.5f, -10.5f, 10.5f, 10.5f }, { 10.5f, -10.5f, -10.5f, 10.5f } };
        else if (pad == 'B')
            m.ring = 12.6f;
        else if (pad == 'X')
            m.segs = { { -10.5f, -10.5f, 10.5f, -10.5f }, { 10.5f, -10.5f, 10.5f, 10.5f }, { 10.5f, 10.5f, -10.5f, 10.5f }, { -10.5f, 10.5f, -10.5f, -10.5f } };
        else
            m.segs = { { 0, -14, 13.4f, 8.6f }, { 13.4f, 8.6f, -13.4f, 8.6f }, { -13.4f, 8.6f, 0, -14 } };
        return m;
    }

    // ---- The game's materials ----
    // Ink: a black blot whose edge is torn. d: how far outside its shape a point is.
    inline float Noise(float x, float y)
    {
        const int i = int(std::floor(x)), j = int(std::floor(y));
        auto at = [](int a, int b) { uint32_t n = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u; n = (n ^ n >> 13) * 1274126177u; return float((n ^ n >> 16) & 1023) / 1023; };
        const float u = x - i, v = y - j;
        return Mix(Mix(at(i, j), at(i + 1, j), u), Mix(at(i, j + 1), at(i + 1, j + 1), u), v);
    }
    inline void Blot(Ink& p, float x, float y, float d)
    {
        const float torn = d + (Noise(x * 0.42f + 40, y * 0.42f + 40) - 0.42f) * 9 + (Noise(x * 1.1f + 90, y * 1.1f + 90) - 0.5f) * 3;
        p.Over(8, 8, 8, 1 - Step(-0.6f, 0.6f, torn));
    }
    inline const float* Face(char pad, bool ps, bool ink)
    {
        static const float k[4][4][3] = {
            { { 86, 164, 40 }, { 216, 4, 4 }, { 0, 54, 218 }, { 255, 188, 0 } },                 // Xbox discs
            { { 152, 172, 102 }, { 202, 92, 76 }, { 126, 148, 190 }, { 208, 172, 104 } },        // its letters on ink
            { { 142, 184, 246 }, { 250, 92, 92 }, { 246, 150, 208 }, { 84, 224, 182 } },         // PlayStation signs
            { { 128, 156, 200 }, { 202, 92, 80 }, { 200, 132, 172 }, { 112, 180, 152 } },        // on ink
        };
        return k[(ps ? 2 : 0) + (ink ? 1 : 0)][pad == 'A' ? 0 : pad == 'B' ? 1 : pad == 'X' ? 2 : 3];
    }
    inline Ink Disc(float x, float y, float r, float g, float b, const Mark* mark, const float* ink)
    {
        Ink p;
        const float d = std::hypot(x, y);
        if (d > 30.5f)
            return p;
        p.Over(12, 12, 12, 1);
        if (d > 27.0f)
            return p;
        const float k = Mix(1.06f, 0.94f, y / 54 + 0.5f);
        p.Over(std::min(255.0f, r * k), std::min(255.0f, g * k), std::min(255.0f, b * k), 1);
        if (mark && mark->Dist(x, y) < 0)
            p.Over(ink ? ink[0] : 255, ink ? ink[1] : 255, ink ? ink[2] : 255, 1);
        return p;
    }
    // A light grey key or pill, half its size hx, hy; mark: dark letters on it.
    inline void Key(Ink& p, float x, float y, float hx, float hy, float corner, const Mark* mark, float my = 0)
    {
        const float d = RoundBox(x, y, hx, hy, corner);
        if (d > 0)
            return;
        p.Over(12, 12, 12, 1);
        if (d > -2.6f)
            return;
        float v = Mix(214, 194, std::clamp(y / hy * 0.5f + 0.5f, 0.0f, 1.0f));
        if (d > -5.2f)
            v = x + y < 0 ? 236.0f : 160.0f;
        p.Over(v, v, v + 2, 1);
        if (mark && mark->Dist(x, y - my) < 0)
            p.Over(34, 34, 36, 1);
    }
    // A mouse as such a key, the button meant in the game's red (0 left, 1 right, 2 the wheel, -1 none).
    inline void Mouse(Ink& p, float x, float y, int button)
    {
        constexpr float hx = 19, hy = 27;
        const float d = RoundBox(x, y, hx, hy, 17);
        if (d > 0)
            return;
        Key(p, x, y, hx, hy, 17, nullptr);
        if (d > -2.6f)
            return;
        constexpr float split = -4;
        const float wheel = RoundBox(x, y + 14, 3.8f, 6.8f, 3.8f);
        if (button == 2 ? wheel < 0 : button >= 0 && y < split && wheel > 0 && (button == 0 ? x < 0 : x > 0))
            p.Over(206, 12, 16, 1);
        if (std::fabs(y - split) < 1.1f || (std::fabs(x) < 1.1f && y < split) || std::fabs(wheel) < 1.1f)
            p.Over(24, 24, 26, 1);
    }
    // Arrow heads at distance r from the middle, one for each way.
    inline bool Arrows(float x, float y, int ways, float r, float size)
    {
        for (int i = 0; i < 4; i++)
            if (ways & 1 << i)
            {
                const float out = i == 0 ? -y : i == 1 ? y : i == 2 ? -x : x, side = i < 2 ? x : y;
                const float t = r + size - out;   // 0 at the tip
                if (t > 0 && t < size && std::fabs(side) < t * 0.95f)
                    return true;
            }
        return false;
    }
    inline void Cross(Ink& p, float x, float y, int ways, float arm, float half)
    {
        const float d = std::min(RoundBox(x, y, half, arm, 1.5f), RoundBox(x, y, arm, half, 1.5f));
        if (d > 1.8f)
            return;
        p.Over(20, 20, 21, 1);
        if (d > 0)
            return;
        p.Over(136, 136, 138, 1);
        if (((ways & kUp) && y < -half && std::fabs(x) < half) || ((ways & kDown) && y > half && std::fabs(x) < half) ||
            ((ways & kLeft) && x < -half && std::fabs(y) < half) || ((ways & kRight) && x > half && std::fabs(y) < half))
            p.Over(255, 255, 255, 1);
    }
    inline Mark Lines()   // the PlayStation pad's OPTIONS
    {
        Mark m;
        m.width = 3.6f;
        m.segs = { { -9, -7, 9, -7 }, { -9, 0, 9, 0 }, { -9, 7, 9, 7 } };
        return m;
    }
    inline Mark Triangle(bool left)
    {
        Mark m;
        m.width = 3.4f;
        const float k = left ? -1.0f : 1.0f;
        m.segs = { { 8 * k, 0, -6 * k, -8 }, { -6 * k, -8, -6 * k, 8 }, { -6 * k, 8, 8 * k, 0 }, { 4 * k, 0, -4 * k, -4 }, { -4 * k, 4, 4 * k, 0 }, { -4 * k, -4, -4 * k, 4 } };
        return m;
    }

    // One of the game's pictures for the pad or the keys in use; empty: it stays as it is. keys:
    // what the pad's button is on the keyboard or mouse, false if nothing.
    using Keys = std::function<bool(const char* pad, Label& label)>;
    inline Canvas Draw(const Button& b, Style style, int scale, const Keys& keys)
    {
        const int w = b.w * scale, h = b.h * scale;
        const float unit = b.look == Look::Big || b.w >= 64 && b.h >= 64 ? 64.0f / b.w : 2.0f, s = scale / unit;   // units -> pixels
        const float cx = b.w * unit / 2, cy = b.h * unit / 2;
        const bool splat = b.look == Look::Splat, ps = style == Style::PlayStation, face = !b.pad[1] && std::strchr("ABXY", b.pad[0]);
        const bool stick = !b.pad[1] && !face, dpad = !std::strcmp(b.pad, "PAD"), start = b.pad[0] == 'S', back = !std::strcmp(b.pad, "BACK");
        const bool wide = b.w > b.h, tall = b.h > b.w;

        if (!std::strcmp(b.pad, "HOME"))
        {
            const Mark m = Words("HOME", 40, 15);
            return Paint(w, h, s, [&](float x, float y) { return Disc(x - cx, y - cy, 92, 92, 94, &m, nullptr); });
        }
        if (style == Style::Keyboard)
        {
            Label label;
            bool known = false;
            if (stick || dpad)
            {
                static const char* kWay[4] = { "UP", "DOWN", "LEFT", "RIGHT" };
                const bool all = b.ways == 0 || b.ways == 15;
                if (stick && b.pad[0] == 'R')
                    known = keys("LOOK", label);
                else if (stick && all)
                    known = keys("MOVE", label);
                else
                    for (int i : { 2, 0, 1, 3 })   // left, up, down, right
                        if (b.ways & 1 << i)
                        {
                            Label one;
                            if (!keys(((stick ? "MOVE_" : "DPAD_") + std::string(kWay[i])).c_str(), one))
                                continue;
                            if (one.kind == Label::Kind::Mouse || label.text.empty())
                                label = one;
                            else
                                label.text += one.text;
                            known = true;
                        }
            }
            else
                known = keys(b.pad, label);
            if (known)
            {
                const bool mouse = label.kind == Label::Kind::Mouse;
                const float big = mouse || b.look == Look::Big ? 1.0f : 1.0f;
                const float hx = tall ? 26.0f : wide ? 40.0f : label.text.size() > 1 ? 30.0f : 25.0f, hy = 24;
                const float small = splat && !wide ? 0.80f : splat ? 0.90f : 1.0f;
                const bool arrow = label.text.size() == 1 && std::strchr("<>^v", label.text[0]);
                const Mark m = mouse ? Mark{} : Words(label.text, 2 * hx - 13, label.text.size() == 1 ? (arrow ? 24.0f : 29.0f) : 23.0f);
                const int ways = mouse && b.pad[0] == 'R' && b.ways != 15 ? b.ways : 0;
                return Paint(w, h, s, [&](float x, float y) {
                    x = (x - cx) / big, y = (y - cy) / big;
                    Ink p;
                    if (splat)
                        Blot(p, x, y, RoundBox(x, y, mouse ? 23 : hx * small + 4, (mouse ? 25 : hy * small) + 4, 12));
                    if (mouse)
                        Mouse(p, x / small, y / small, label.mouseButton);
                    else
                        Key(p, x / small, y / small, hx, hy, 5, &m);
                    if (ways && Arrows(x, y, ways, 23, 7))
                        p.Over(255, 255, 255, 1);
                    return p;
                });
            }
        }
        if (b.look == Look::Big)
            return {};
        if (face)
        {
            const Mark m = ps ? Sign(*b.pad) : Words(b.pad, 34, splat ? 27.0f : 33.0f);
            const float* c = Face(*b.pad, ps, splat);
            return Paint(w, h, s, [&](float x, float y) {
                x -= cx, y -= cy;
                if (!splat)
                    return ps ? Disc(x, y, 50, 50, 54, &m, c) : Disc(x, y, c[0], c[1], c[2], &m, nullptr);
                Ink p;
                Blot(p, x, y, std::hypot(x, y) - 25);
                if (m.Dist(x, y) < 0)
                    p.Over(c[0], c[1], c[2], 1);
                return p;
            });
        }
        if (dpad)
            return Paint(w, h, s, [&](float x, float y) {
                x -= cx, y -= cy;
                Ink p;
                if (splat)
                    Blot(p, x, y, std::hypot(x, y) - 30);
                else
                    p = Disc(x, y, 84, 88, 88, nullptr, nullptr);
                Cross(p, x, y, splat ? 0 : b.ways, splat ? 15.5f : 22.0f, splat ? 5.5f : 7.0f);
                if (splat && Arrows(x, y, b.ways, 18.5f, 7.5f))
                    p.Over(255, 255, 255, 1);
                return p;
            });
        if (stick)
        {
            const Mark m = Words(splat || ps ? std::string(b.pad) : b.pad + std::string("S"), splat ? 16 : 42, splat ? 16.0f : ps ? 32.0f : 28.0f);
            return Paint(w, h, s, [&](float x, float y) {
                x -= cx, y -= cy;
                if (!splat)
                    return Disc(x, y, 84, 88, 88, &m, nullptr);
                Ink p;
                const float r = std::hypot(x, y);
                Blot(p, x, y, r - 30);
                if (r < 25)
                {
                    const float v = std::fabs(r - 19) < 1.2f ? 34.0f : Mix(104, 58, std::clamp((y + 25) / 50, 0.0f, 1.0f));
                    p.Over(v, v, v, 1);
                }
                if (m.Dist(x, y) < 0)
                    p.Over(255, 255, 255, 1);
                if (Arrows(x, y, b.ways, 18.5f, 7.5f))
                    p.Over(255, 255, 255, 1);
                return p;
            });
        }
        // Shoulder buttons, triggers, Start and Back
        const std::string name = !ps ? std::string(start && splat ? "" : b.pad) : start ? "" : back ? "SHARE" : std::string(1, b.pad[0]) + (b.pad[1] == 'B' ? "1" : "2");
        const bool trigger = b.pad[1] == 'T' && !start;
        float hx = 30, hy = 21, my = 0, corner = 4;
        if (start || back)
            hx = splat ? 24.0f : 30.0f, hy = splat ? 13.5f : 18.0f, corner = hy;
        else if (trigger && !splat)
            hx = 22, hy = 30, my = 10;
        else if (tall)
            hx = 19, hy = 48, my = 20, corner = 12;
        else if (splat)
            hx = b.w == 128 ? 62.0f : 40.0f, hy = b.w == 128 ? 24.0f : 18.0f, corner = 14;
        const Mark m = start && (ps || splat) ? (ps ? Lines() : Triangle(false)) : back && !ps ? Triangle(true) :
                       Words(name, 2 * hx - (start || back ? 18.0f : trigger ? 14.0f : 11.0f), start || back ? 15.0f : splat ? 20.0f : 25.0f);
        return Paint(w, h, s, [&](float x, float y) {
            x -= cx, y -= cy;
            Ink p;
            if (splat)
                Blot(p, x, y, RoundBox(x, y, hx + 4.5f, std::min(hy + 4.5f, cy - 1), corner + 4));
            Key(p, x, y, hx, hy, corner, &m, my);
            return p;
        });
    }

    // A button for the F1 menu, h pixels high: "X" (cross), "O" (circle), "A", "B", or a key with
    // its name ("L1", "LB", "F1"). As in the game's menus: on ink.
    inline Canvas ForMenu(const char* name, int h)
    {
        const float s = h / 64.0f;
        if (!name[1])
        {
            const bool ps = *name == 'X' || *name == 'O';
            const char pad = *name == 'X' ? 'A' : *name == 'O' ? 'B' : *name;
            const Mark m = ps ? Sign(pad) : Words(name, 34, 30);
            const float* c = Face(pad, ps, true);
            return Paint(h, h, s, [&](float x, float y) {
                x -= 32, y -= 32;
                Ink p;
                Blot(p, x, y, std::hypot(x, y) - 27);
                if (m.Dist(x, y) < 0)
                    p.Over(c[0], c[1], c[2], 1);
                return p;
            });
        }
        const Mark m = Words(name, 54, 25);
        return Paint(h * 3 / 2, h, s, [&](float x, float y) {
            x -= 48, y -= 32;
            Ink p;
            Blot(p, x, y, RoundBox(x, y, 42, 27, 10));
            Key(p, x, y, 36, 21, 6, &m);
            return p;
        });
    }
}
