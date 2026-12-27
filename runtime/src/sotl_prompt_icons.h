// Spec Ops: The Line's button pictures, drawn again: sharper for an Xbox pad, and for a
// PlayStation pad or the keyboard and mouse. Plain functions with no runtime dependencies but the
// letters' font, so they can be tried without the game (tools/button_sheet.cpp).
//
// The game writes its buttons with two fonts of symbols, UI_Fonts.font_Xbox_Controller in the
// menus and font_xbox_HUD in play. Each has one 256 x 256 picture (A8R8G8B8, in Startup_*.xxx),
// recognised by a hash of its contents (LinearBlocks in prompts.cpp). Every button has its box on
// it, and the text leaves as much room as the box is wide, so all drawings keep to those boxes.
// What isn't a button (the two soldiers) stays as the game has it.
//   Menu   rings of colour round a black glossy middle, cream enamel plates, steel sticks
//   Hud    the four buttons in their places with one lit, flat white plates, sticks from the side
// Everything is drawn in the picture's own pixels, from the middle of the box.
#pragma once
#include "sotl_letters.h"
#include "prompt_art.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iterator>
#include <vector>

namespace sotl::icons
{
    using prompt_art::Label;
    using prompt_art::Rgba;
    using prompt_art::Seg;

    enum class Style { Xbox, PlayStation, Keyboard };
    enum class Sheet { None, Menu, Hud };
    constexpr int kSide = 256;

    // pad: the button. L / R: a stick; LUP / RUP: pushed forward.
    struct Button { const char* pad; int x, y, w, h; };
    inline constexpr Button kMenu[] = {
        { "X", 7, 6, 38, 38 }, { "Y", 49, 6, 38, 38 }, { "A", 90, 6, 38, 38 }, { "B", 132, 6, 38, 38 },
        { "LB", 6, 49, 60, 25 }, { "RB", 66, 49, 60, 25 }, { "LT", 6, 82, 34, 41 }, { "RT", 45, 82, 35, 41 },
        { "L", 82, 77, 51, 51 }, { "R", 133, 77, 51, 51 },
        { "DPAD_UP", 11, 127, 29, 34 }, { "DPAD_RIGHT", 52, 132, 31, 29 }, { "DPAD_DOWN", 92, 132, 30, 34 }, { "DPAD_LEFT", 127, 132, 34, 29 },
        { "BACK", 158, 170, 43, 41 }, { "START", 203, 170, 47, 41 },
    };
    inline constexpr Button kHud[] = {
        { "X", 1, 14, 52, 45 }, { "Y", 56, 6, 45, 51 }, { "A", 106, 6, 45, 51 }, { "B", 156, 14, 52, 45 },
        { "LB", 5, 67, 48, 19 }, { "RB", 61, 67, 48, 19 }, { "LT", 115, 66, 29, 34 }, { "RT", 149, 66, 29, 34 },
        { "DPAD_UP", 2, 112, 40, 40 }, { "DPAD_RIGHT", 48, 112, 40, 40 }, { "DPAD_LEFT", 95, 112, 40, 40 },
        { "BACK", 161, 110, 38, 37 }, { "START", 206, 110, 42, 37 },
        { "L", 5, 167, 44, 42 }, { "R", 5, 211, 44, 43 }, { "LTHUMB", 54, 206, 46, 47 }, { "RTHUMB", 103, 206, 46, 47 },
        { "LUP", 149, 194, 52, 59 }, { "RUP", 202, 194, 52, 60 },
    };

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
    // A cross, B circle, X square, Y triangle; s: half its size.
    inline Mark Sign(char pad, float s)
    {
        Mark m;
        m.width = s * 0.42f;
        if (pad == 'A')
            m.segs = { { -s * 0.8f, -s * 0.8f, s * 0.8f, s * 0.8f }, { s * 0.8f, -s * 0.8f, -s * 0.8f, s * 0.8f } };
        else if (pad == 'B')
            m.ring = s * 0.92f;
        else if (pad == 'X')
        {
            const float k = s * 0.78f;
            m.segs = { { -k, -k, k, -k }, { k, -k, k, k }, { k, k, -k, k }, { -k, k, -k, -k } };
        }
        else
            m.segs = { { 0, -s * 1.02f, s * 0.98f, s * 0.64f }, { s * 0.98f, s * 0.64f, -s * 0.98f, s * 0.64f }, { -s * 0.98f, s * 0.64f, 0, -s * 1.02f } };
        return m;
    }

    // ---- The game's materials ----
    struct Colour { float r, g, b; };
    inline Colour Face(char pad, bool ps)
    {
        static const Colour k[2][4] = {
            { { 74, 142, 30 }, { 222, 6, 6 }, { 62, 108, 196 }, { 255, 146, 4 } },          // the game's rings
            { { 132, 170, 236 }, { 236, 74, 74 }, { 226, 134, 192 }, { 78, 208, 168 } },    // PlayStation signs
        };
        return k[ps][pad == 'A' ? 0 : pad == 'B' ? 1 : pad == 'X' ? 2 : 3];
    }
    // Soft edge: 1 inside, 0 outside, over a pixel of the game's picture.
    inline float In(float d, float soft = 0.35f) { return 1 - Step(-soft, soft, d); }
    inline void Letters(Ink& p, const Mark& m, float x, float y, Colour c, float edge = 0, Colour e = { 0, 0, 0 })
    {
        const float d = m.Dist(x, y);
        if (edge > 0)
            p.Over(e.r, e.g, e.b, In(d - edge, 0.7f) * 0.8f);
        p.Over(c.r, c.g, c.b, In(d));
    }
    // A menu button: a coloured ring round black glass.
    inline void Glass(Ink& p, float x, float y, float r, Colour c)
    {
        const float d = std::hypot(x, y);
        p.Over(0, 0, 0, (1 - Step(r - 0.5f, r + 1.6f, d)) * 0.75f);
        const float k = Mix(1.12f, 0.80f, std::clamp(y / r * 0.5f + 0.5f, 0.0f, 1.0f));
        p.Over(std::min(c.r * k, 255.0f), std::min(c.g * k, 255.0f), std::min(c.b * k, 255.0f), In(d - r));
        const float in = r * 0.80f, v = 8 + 46 * Step(0.35f, 1.0f, y / in) * (1 - d / in) + 40 * Step(0.25f, 0.95f, -y / in) * Step(in, in * 0.55f, d);
        p.Over(v, v, v, In(d - in, 0.6f));
    }
    // Cream enamel (menus) or flat white (in play); d: how far outside its shape, up: 0 its top, 1 its foot.
    inline void Enamel(Ink& p, float d, float up, bool hud)
    {
        if (hud)
        {
            p.Over(20, 20, 20, (1 - Step(-0.4f, 1.4f, d)) * 0.55f);
            const float v = Mix(250, 228, up);
            p.Over(v, v, v, In(d));
            return;
        }
        p.Over(30, 29, 24, (1 - Step(-0.6f, 1.5f, d)) * 0.8f);
        p.Over(148, 145, 126, In(d));
        const float v = Mix(1.0f, 0.80f, Step(0.1f, 1.0f, up));
        p.Over(250 * v, 249 * v, 232 * v, 1 - Step(-3.4f, -0.8f, d));
    }
    inline Colour EnamelInk(bool hud) { return hud ? Colour{ 66, 62, 56 } : Colour{ 38, 38, 36 }; }
    // Brushed steel, the top of a stick.
    inline void Steel(Ink& p, float x, float y, float rx, float ry, bool rivets)
    {
        const float d = std::hypot(x / rx, y / ry);
        p.Over(14, 14, 14, (1 - Step(0.97f, 1.09f, d)) * 0.85f);
        const float up = std::clamp(y / ry * 0.5f + 0.5f, 0.0f, 1.0f);
        float v = Mix(176, 104, up);
        if (d > 0.88f)
            v = Mix(214, 74, up);
        p.Over(v, v, v, In((d - 1) * rx));
        if (rivets)
            for (int i = 0; i < 4; i++)
            {
                const float qx = (x / rx - (i == 0 ? -0.72f : i == 1 ? 0.72f : 0)) * rx, qy = (y / ry - (i == 2 ? -0.72f : i == 3 ? 0.72f : 0)) * ry, q = std::hypot(qx, qy);
                p.Over(64, 64, 64, In(q - 1.7f, 0.5f)), p.Over(198, 198, 198, In(std::hypot(qx + 0.3f, qy + 0.4f) - 0.8f, 0.5f));
            }
    }
    // A stick from the side: its foot and neck, then its top at y = top.
    inline void Stick(Ink& p, float x, float y, float r, float top, float foot)
    {
        const float side = std::clamp(x / r * 0.5f + 0.5f, 0.0f, 1.0f);
        p.Over(10, 10, 10, In((std::hypot(x / (r * 1.06f), (y - foot) / (r * 0.62f)) - 1) * r * 0.62f, 0.8f) * 0.9f);
        const float neck = std::max(std::fabs(x) - r * 0.76f, std::max(top - y, y - foot - std::sqrt(std::max(0.0f, 1 - x * x / (r * r * 0.578f))) * r * 0.40f));
        const float v = 40 + 104 * Step(0.05f, 0.40f, side) * (1 - Step(0.52f, 0.98f, side));
        p.Over(v, v, v, In(neck));
        Steel(p, x, y - top, r, r * 0.86f, true);
    }
    // A mouse in the same material, the button meant in red (0 left, 1 right, 2 the wheel, -1 none).
    inline void Mouse(Ink& p, float x, float y, float hy, int button, bool hud)
    {
        const float hx = hy * 0.70f, split = -hy * 0.14f, line = std::max(0.45f, hy * 0.035f);
        const float d = RoundBox(x, y, hx, hy, hx * 0.92f);
        Enamel(p, d, y / hy * 0.5f + 0.5f, hud);
        const float inside = In(d + 1.0f), wheel = RoundBox(x, y + hy * 0.52f, hy * 0.13f, hy * 0.24f, hy * 0.13f);
        if (button == 0 || button == 1)
            p.Over(196, 22, 14, inside * In(y - split) * In(button == 0 ? x : -x));
        const Colour c = EnamelInk(hud);
        p.Over(c.r, c.g, c.b, inside * std::max(In(std::fabs(y - split) - line), In(std::fabs(x) - line) * In(y - split)));
        p.Over(c.r, c.g, c.b, In(wheel - line * 1.6f));
        const Colour w = button == 2 ? Colour{ 214, 26, 16 } : Colour{ 226, 226, 216 };
        p.Over(w.r, w.g, w.b, In(wheel));
    }
    // An arrow head pointing up, its tip at top, down to foot.
    inline float ArrowUp(float x, float y, float top, float foot, float half)
    {
        return std::max(y - foot, (std::fabs(x) * (foot - top) - (y - top) * half) / std::hypot(foot - top, half));
    }

    // What the pad's button is on the keyboard or mouse; false: nothing.
    using Keys = std::function<bool(const char* pad, Label& label)>;

    inline bool Ends(const std::string& a, const char* end) { const size_t n = std::strlen(end); return a.size() >= n && !a.compare(a.size() - n, n, end); }

    // One button in its box; empty: it stays as it is.
    inline Canvas Draw(const Button& b, bool hud, Style style, int scale, const Keys& keys)
    {
        const std::string pad = b.pad;
        const int w = b.w * scale, h = b.h * scale;
        const float s = float(scale), cx = b.w / 2.0f, cy = b.h / 2.0f;
        const bool ps = style == Style::PlayStation, right = pad[0] == 'R';
        const bool face = pad.size() == 1 && std::strchr("ABXY", pad[0]), dpad = pad.rfind("DPAD_", 0) == 0;
        const bool stick = pad == "L" || pad == "R" || Ends(pad, "THUMB") || Ends(pad, "UP") && !dpad;
        auto paint = [&](auto&& f) {
            return Paint(w, h, s, [&](float x, float y) { Ink p; f(p, x - cx, y - cy); return p; });
        };

        if (style == Style::Keyboard)
        {
            Label l;
            if (keys(pad == "L" ? "MOVE" : pad == "R" || pad == "RUP" ? "LOOK" : pad == "LUP" ? "MOVE_UP" : b.pad, l))
            {
                const float room = std::min(cx, cy) - 1.5f;
                if (l.kind == Label::Kind::Mouse)
                    return paint([&](Ink& p, float x, float y) {
                        const float up = pad == "RUP" ? 9.0f : 0.0f;
                        Mouse(p, x, y - up * 0.75f, std::min(room, 21.0f) - up * 0.55f, l.mouseButton, hud);
                        if (up > 0)
                        {
                            const float d = ArrowUp(x, y, -cy + 2, -cy + 12, 12);
                            p.Over(20, 20, 20, In(d - 1.3f, 0.6f) * 0.8f), p.Over(240, 240, 232, In(d));
                        }
                    });
                const bool one = l.text.size() == 1, arrow = one && std::strchr("<>^v", l.text[0]);
                const float hy = std::min(room, hud ? 14.0f : 13.5f), hx = one ? std::min(cx - 1.5f, hy * 1.04f) : std::min(cx - 1.5f, hy * (l.text.size() > 3 ? 1.9f : 1.6f));
                const Mark m = Words(l.text, 2 * hx - 7, arrow ? hy * 0.95f : one ? hy * 1.12f : hy * 0.92f);
                // In play the boxes hang at different heights; a key stands level with the words.
                const float level = !hud ? 0.0f : pad == "LUP" ? 6.0f : pad == "A" || pad == "Y" ? 3.0f : dpad ? -4.0f : 0.0f;
                return paint([&](Ink& p, float x, float y) {
                    y -= level;
                    Enamel(p, RoundBox(x, y, hx, hy, 3.6f), y / hy * 0.5f + 0.5f, hud);
                    Letters(p, m, x, y, EnamelInk(hud));
                });
            }
        }
        if (face)
        {
            const char f = pad[0];
            const Colour c = Face(f, ps);
            if (!hud)
            {
                const Mark m = ps ? Sign(f, 9.0f) : Words(pad, 22, 17.5f);
                return paint([&](Ink& p, float x, float y) {
                    Glass(p, x, y, 17.4f, ps ? Colour{ 122, 122, 116 } : c);
                    Letters(p, m, x, y, ps ? c : Colour{ 212, 212, 208 }, 1.2f, { 60, 60, 60 });
                });
            }
            // In play: all four, with this one lit.
            const float far = 13.6f;
            const Mark m = ps ? Sign(f, 6.6f) : Words(pad, 16, 13.5f);
            const float ox = f == 'X' ? -11.4f : f == 'B' ? 11.4f : 0, oy = f == 'Y' ? -11.0f : f == 'A' ? 11.0f : 0;   // the middle of the four is off the box's
            return paint([&](Ink& p, float x, float y) {
                const float lx = x - (f == 'X' ? -12.0f : f == 'B' ? 12.0f : 0), ly = y - (f == 'Y' ? -11.6f : f == 'A' ? 11.6f : 0);
                for (char o : { 'A', 'B', 'X', 'Y' })
                    if (o != f)
                    {
                        const float mx = -ox * 0.42f + (o == 'X' ? -far : o == 'B' ? far : 0), my = -oy * 0.42f + (o == 'Y' ? -far : o == 'A' ? far : 0);
                        const float d = std::fabs(std::hypot(x - mx, y - my) - 6.0f) - 1.0f;
                        p.Over(20, 20, 20, In(d - 0.8f, 0.7f) * 0.35f), p.Over(150, 150, 150, In(d) * 0.75f);
                    }
                const float d = std::hypot(lx, ly);
                p.Over(16, 16, 16, In(d - 13.0f, 0.8f) * 0.9f);
                p.Over(ps ? 190 : c.r, ps ? 190 : c.g, ps ? 186 : c.b, In(std::fabs(d - 11.6f) - 1.3f));
                Letters(p, m, lx, ly, ps ? c : Colour{ 255, 255, 255 });
            });
        }
        if (dpad)
        {
            const char way = pad[5];
            return paint([&](Ink& p, float x, float y) {
                const float r = hud ? 19.0f : 14.0f;
                if (!hud)   // the menus' boxes keep the cross off their middle
                    x += b.w > 33 ? 2.4f * (way == 'L' ? -1 : 1) : 0, y += b.h > 33 ? 2.4f * (way == 'U' ? -1 : 1) : 0;
                if (hud)
                {
                    const float d = std::hypot(x, y);
                    p.Over(24, 24, 24, In(d - r, 0.8f) * 0.72f);
                }
                const float arm = hud ? 17.0f : 13.6f, half = hud ? 5.2f : 4.6f;
                const float d = std::min(RoundBox(x, y, half, arm, 1.4f), RoundBox(x, y, arm, half, 1.4f));
                p.Over(16, 16, 15, In(d - 1.1f, 0.6f) * 0.95f);
                const float v = Mix(116, 82, std::clamp(y / arm * 0.5f + 0.5f, 0.0f, 1.0f)) - 40 * (1 - Step(1.0f, half * 1.5f, std::hypot(x, y)));
                p.Over(v, v, v, In(d));
                for (char o : { 'U', 'D', 'L', 'R' })
                {
                    const float ax = o == 'U' ? x : o == 'D' ? -x : y, ay = o == 'U' ? y : o == 'D' ? -y : o == 'L' ? x : -x;
                    const float a = ArrowUp(ax, ay, -arm + 1.6f, -arm + 1.6f + half * 1.35f, half * 0.86f);
                    if (o == way)
                    {
                        p.Over(255, 250, 226, (1 - Step(0, 3.4f, a)) * 0.45f);
                        p.Over(255, 253, 240, In(a - 0.5f));
                    }
                    else
                        p.Over(146, 146, 142, In(a) * 0.75f);
                }
            });
        }
        if (stick)
        {
            const bool press = Ends(pad, "THUMB"), push = Ends(pad, "UP");
            const Mark m = Words(std::string(1, pad[0]) + (press && ps ? "3" : ""), press || push ? 17.0f : 24.0f, press ? 11.5f : push ? 9.5f : hud ? 14.0f : 20.0f);
            if (!hud)
                return paint([&](Ink& p, float x, float y) {
                    Steel(p, x, y, 20.4f, 20.4f, true);
                    Letters(p, m, x, y, { 255, 255, 255 }, 1.2f, { 40, 40, 40 });
                });
            return paint([&](Ink& p, float x, float y) {
                const float r = press ? 17.0f : push ? 16.0f : 19.2f, top = press ? 3.0f : push ? 3.0f : -3.6f, foot = press ? 12.5f : push ? 18.0f : 9.5f;
                Stick(p, x, y, r, top, foot);
                Letters(p, m, x, y - top, { 255, 255, 255 }, 1.1f, { 50, 50, 50 });
                if (press)   // a red arrow down on it
                {
                    const float d = ArrowUp(x, -y, -(-cy + 14.5f), cy - 2, 12);
                    p.Over(20, 8, 8, In(d - 1.4f, 0.6f) * 0.9f), p.Over(Mix(238, 176, std::clamp((y + cy) / 14, 0.0f, 1.0f)), 8, 8, In(d));
                }
                if (push)    // a white one the way it goes
                {
                    const float d = ArrowUp(x, y, -cy + 2, -cy + 16, 22);
                    p.Over(20, 20, 20, In(d - 1.4f, 0.6f) * 0.9f), p.Over(244, 244, 236, In(d));
                }
            });
        }
        if (pad == "BACK" || pad == "START")
        {
            const bool start = pad == "START";
            const Mark word = Words(ps ? (start ? "OPTIONS" : "SHARE") : b.pad, b.w - 3.0f, ps && start ? 7.6f : 9.0f);
            return paint([&](Ink& p, float x, float y) {
                Letters(p, word, x, y + cy - 7.5f, { 238, 238, 234 }, 1.2f, { 20, 20, 20 });
                const float py = y - (cy - 12.5f), d = RoundBox(x, py, 15.5f, 10.4f, 10.0f);
                Enamel(p, d, py / 21 + 0.5f, hud);
                const Colour c = EnamelInk(hud);
                float sign;
                if (ps)
                    sign = start ? std::min({ RoundBox(x, py + 4, 5.5f, 0.9f, 0.4f), RoundBox(x, py, 5.5f, 0.9f, 0.4f), RoundBox(x, py - 4, 5.5f, 0.9f, 0.4f) })
                                 : std::min(ArrowUp(x, py, -6, -0.5f, 4.4f), RoundBox(x, py - 2.4f, 0.9f, 3.4f, 0.4f));
                else
                    sign = ArrowUp(py, start ? -x : x, -6.5f, 4.5f, 5.4f);
                p.Over(c.r, c.g, c.b, In(sign));
                if (!ps)
                    p.Over(140, 140, 134, In(sign + 1.5f));
            });
        }
        // Shoulder buttons and triggers
        const std::string name = ps ? pad.substr(0, 1) + (pad[1] == 'B' ? "1" : "2") : pad[1] == 'T' ? pad.substr(0, 1) : pad;
        const float hx = cx - 2.0f, hy = cy - 2.0f;
        const bool trigger = pad[1] == 'T';
        const Mark m = Words(name, trigger ? (hud ? 13.0f : 17.0f) : 30, trigger ? (ps ? 13.0f : hud ? 14.0f : 16.0f) : hud ? 11.5f : 13.0f);
        return paint([&](Ink& p, float x, float y) {
            const float q = right ? -x : x, up = y / hy * 0.5f + 0.5f;   // q: as the left one
            float d;
            if (trigger)
            {
                // A trigger from the side: hollow on its outer side in the menus, on the inner in play.
                const float t = y / hy, hollow = (hud ? 5.0f : 6.0f) * (1 - t * t), sweep = 3.4f * t * t * (t > 0 ? 1.0f : 0.35f);
                const float left = hud ? -hx + sweep : -hx + hollow, rim = hud ? hx - hollow : hx - sweep;
                const float a = left - q + 3, c = q - rim + 3, e = std::fabs(y) - hy + 3;
                const float o = std::max(a, c);
                d = std::min(std::max(o, e), 0.0f) + std::hypot(std::max(o, 0.0f), std::max(e, 0.0f)) - 3;
            }
            else
            {
                d = RoundBox(x, y, hx, hy, 3.6f);
                const float ex = hx * 0.62f, line = hy * 0.45f, ey = line + hy;   // its outer end falls away in a long curve
                if (q < -hx + ex && y < line)
                    d = std::max(d, (std::hypot((q + hx - ex) / ex, (y - line) / ey) - 1) * ey);
                else if (q < -hx + ex)
                    d = std::max(d, RoundBox(q + hx - ex, y - line, ex, hy - line, std::min(ex, hy - line)));
            }
            Enamel(p, d, up, hud);
            Letters(p, m, x - (trigger ? (right ? -1.0f : 1.0f) * (hud ? -2.0f : 1.8f) : 0), y, EnamelInk(hud));
        });
    }

    // The whole picture for the style in use. game: the game's own (kSide x kSide).
    inline Canvas DrawSheet(Sheet sheet, Style style, int scale, const std::vector<Rgba>& game, const Keys& keys)
    {
        Canvas out = Enlarge(game, kSide, kSide, scale);
        auto clear = [&](const Button& b) {   // with the soft edges the game's own have outside their boxes
            for (int y = std::max(0, b.y - 2) * scale; y < std::min(kSide, b.y + b.h + 2) * scale; y++)
                std::memset(&out.px[(size_t(y) * out.w + std::max(0, b.x - 2) * scale) * 4], 0, size_t(std::min(kSide, b.x + b.w + 2) - std::max(0, b.x - 2)) * scale * 4);
        };
        auto put = [&](const Button& b) {
            const Canvas c = Draw(b, sheet == Sheet::Hud, style, scale, keys);
            for (int y = 0; y < c.h; y++)
                std::memcpy(&out.px[(size_t(b.y * scale + y) * out.w + b.x * scale) * 4], &c.px[size_t(y) * c.w * 4], size_t(c.w) * 4);
        };
        const Button* list = sheet == Sheet::Menu ? kMenu : kHud;
        const size_t count = sheet == Sheet::None ? 0 : sheet == Sheet::Menu ? std::size(kMenu) : std::size(kHud);
        for (size_t i = 0; i < count; i++)
            clear(list[i]);
        for (size_t i = 0; i < count; i++)
            put(list[i]);
        return out;
    }

    // A button for the F1 menu, h pixels high: "X" (cross), "O" (circle), "A", "B", or a key with
    // its name ("L1", "LB", "F1").
    inline Canvas ForMenu(const char* name, int h)
    {
        const float s = h / 38.0f;
        if (!name[1])
        {
            const bool ps = *name == 'X' || *name == 'O';
            const char pad = *name == 'X' ? 'A' : *name == 'O' ? 'B' : *name;
            const Mark m = ps ? Sign(pad, 9.0f) : Words(name, 22, 17.5f);
            const Colour c = Face(pad, ps);
            return Paint(h, h, s, [&](float x, float y) {
                Ink p;
                Glass(p, x - 19, y - 19, 17.4f, ps ? Colour{ 122, 122, 116 } : c);
                Letters(p, m, x - 19, y - 19, ps ? c : Colour{ 212, 212, 208 }, 1.2f, { 60, 60, 60 });
                return p;
            });
        }
        const Mark m = Words(name, 42, 15);
        return Paint(h * 3 / 2, h, s, [&](float x, float y) {
            Ink p;
            x -= 28.5f, y -= 19;
            Enamel(p, RoundBox(x, y, 26, 13.5f, 4), y / 27 + 0.5f, false);
            Letters(p, m, x, y, EnamelInk(false));
            return p;
        });
    }
}
