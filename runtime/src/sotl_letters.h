// The letters on the button pictures: the outlines of the font the F1 menu uses, read from
// the PC's own fonts (nothing of a font is in this repo). Without one, sotl_prompt_icons.h
// writes them with its own strokes.
#pragma once
#include "prompt_art.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include "../../thirdparty/xenia/third_party/imgui/imstb_truetype.h"
#ifdef __clang__
#pragma clang diagnostic pop
#endif

namespace sotl::letters
{
    struct Letter { std::vector<prompt_art::Seg> lines; float advance = 0; };   // y down, 1 = a capital's height, on the line at 0

    class Font
    {
    public:
        Font()
        {
            for (const char* file : { "C:\\Windows\\Fonts\\arialbd.ttf", "C:\\Windows\\Fonts\\segoeuib.ttf", "C:\\Windows\\Fonts\\verdanab.ttf",
                                      "/usr/share/fonts/liberation-sans/LiberationSans-Bold.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
                                      "/usr/share/fonts/google-noto/NotoSans-Bold.ttf", "/usr/share/fonts/noto/NotoSans-Bold.ttf",
                                      "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" })
                if (Open(file))
                    return;
        }
        // nullptr: the font doesn't have it.
        const Letter* Get(char c)
        {
            if (!m_ok)
                return nullptr;
            const auto it = m_letters.find(c);
            if (it != m_letters.end())
                return &it->second;
            const int glyph = stbtt_FindGlyphIndex(&m_font, uint8_t(c));
            if (!glyph)
                return nullptr;
            Letter& l = m_letters[c];
            int advance = 0, bearing = 0;
            stbtt_GetGlyphHMetrics(&m_font, glyph, &advance, &bearing);
            l.advance = advance * m_scale;
            stbtt_vertex* v = nullptr;
            const int n = stbtt_GetGlyphShape(&m_font, glyph, &v);
            float x = 0, y = 0;
            auto line = [&](float tx, float ty) {
                l.lines.push_back({ x * m_scale, -y * m_scale, tx * m_scale, -ty * m_scale });
                x = tx, y = ty;
            };
            for (int i = 0; i < n; i++)
            {
                const stbtt_vertex& p = v[i];
                const float x0 = x, y0 = y;
                if (p.type == STBTT_vmove)
                    x = p.x, y = p.y;
                else if (p.type == STBTT_vline)
                    line(p.x, p.y);
                else
                    for (int k = 1; k <= 6; k++)
                    {
                        const float t = k / 6.0f, u = 1 - t;
                        if (p.type == STBTT_vcurve)
                            line(u * u * x0 + 2 * u * t * p.cx + t * t * p.x, u * u * y0 + 2 * u * t * p.cy + t * t * p.y);
                        else
                            line(u * u * u * x0 + 3 * u * u * t * p.cx + 3 * u * t * t * p.cx1 + t * t * t * p.x,
                                 u * u * u * y0 + 3 * u * u * t * p.cy + 3 * u * t * t * p.cy1 + t * t * t * p.y);
                    }
            }
            stbtt_FreeShape(&m_font, v);
            return &l;
        }

    private:
        bool Open(const char* file)
        {
            FILE* f = std::fopen(file, "rb");
            if (!f)
                return false;
            std::fseek(f, 0, SEEK_END);
            const long size = std::ftell(f);
            std::fseek(f, 0, SEEK_SET);
            m_data.resize(size > 0 ? size_t(size) : 0);
            const bool read = !m_data.empty() && std::fread(m_data.data(), 1, m_data.size(), f) == m_data.size();
            std::fclose(f);
            int x0, y0, x1, y1;
            if (!read || stbtt_GetFontOffsetForIndex(m_data.data(), 0) < 0 || !stbtt_InitFont(&m_font, m_data.data(), stbtt_GetFontOffsetForIndex(m_data.data(), 0)) ||
                !stbtt_GetCodepointBox(&m_font, 'H', &x0, &y0, &x1, &y1) || y1 <= 0)
                return false;
            m_scale = 1.0f / y1;
            return m_ok = true;
        }
        std::vector<uint8_t> m_data;
        stbtt_fontinfo m_font{};
        std::map<char, Letter> m_letters;
        float m_scale = 0;
        bool m_ok = false;
    };

    // The outline of a word, its capitals `high` tall at most and no wider than `wide`, round
    // (cx, cy). Empty when a letter is missing.
    inline std::vector<prompt_art::Seg> Word(const std::string& text, float cx, float cy, float wide, float high)
    {
        static Font font;
        std::vector<prompt_art::Seg> out;
        float x = 0;
        for (char c : text)
        {
            const Letter* l = font.Get(c);
            if (!l)
                return {};
            for (auto& s : l->lines)
                out.push_back({ s.x0 + x, s.y0, s.x1 + x, s.y1 });
            x += l->advance;
        }
        if (out.empty())
            return out;
        float lo = 1e9f, hi = -1e9f;
        for (auto& s : out)
            lo = std::min({ lo, s.x0, s.x1 }), hi = std::max({ hi, s.x0, s.x1 });
        // A long word is drawn a little narrower rather than much smaller.
        float sy = high, sx = std::min(high * 0.88f, wide / std::max(hi - lo, 0.01f));   // (the game's letters are narrow)
        sy = std::min(sy, sx * 1.7f);
        for (auto& s : out)
        {
            s.x0 = cx + (s.x0 - (lo + hi) / 2) * sx, s.x1 = cx + (s.x1 - (lo + hi) / 2) * sx;
            s.y0 = cy + (s.y0 + 0.5f) * sy, s.y1 = cy + (s.y1 + 0.5f) * sy;
        }
        return out;
    }
}
