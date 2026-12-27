// The launcher's window, in the same style as the F1 menu in the game (xenia_bridge.cpp,
// DrawSettings), after Spec Ops: The Line's own menus: torn black ink over a dark picture,
// worn narrow letters in off-white (the game's own, gameart.h, from the player's disc), the chosen
// one in red with an arrow before it. The pictures are made by tools/make_menu_art.py
// (launcher/art) and are inside the exe.
// Positions are in units of a 1920 x 1080 page; K() scales them to the window.
//
// Every option is one child control of the class below, so Tab, the arrow keys and
// the mouse work as in any window. A row answers the messages of the control it
// stands for: CB_* (a list), BM_*CHECK (on / off) and TBM_* (a slider).
#pragma once

#include "gameart.h"
#include "theme.h"

#include <objidl.h>

#include <map>
#include <memory>
#include <tuple>
#include <windowsx.h>

#ifdef NOMINMAX
namespace Gdiplus
{
    using std::max;
    using std::min;
}
#endif
#include <functional>
#include <gdiplus.h>

namespace sotl::ui
{
    enum class Kind { Tab, List, Check, Slider, Button, Foot, Play, Help, Note };

    constexpr wchar_t kClass[] = L"SOTLRow";
    // The colours of the game's menus, as the F1 menu's: ink, old paper and red.
    constexpr COLORREF kBlack = RGB(0, 0, 0), kCoal = RGB(12, 11, 11), kSilver = RGB(172, 170, 148), kSilverDim = RGB(112, 110, 98),
                       kBone = RGB(228, 226, 194), kOff = RGB(98, 96, 88), kWhite = RGB(255, 255, 246), kIce = RGB(240, 34, 52),
                       kBlood = RGB(128, 12, 26), kRed = RGB(204, 22, 44), kTrack = RGB(84, 82, 74),
                       kHelpInk = RGB(214, 212, 196);   // the help line

    inline float s_k = 0.5625f;   // pixels per unit of the 1920 x 1080 layout
    inline int K(float v) { return int(std::lround(v * s_k)); }

    inline Gdiplus::Color C(COLORREF c, float a = 1)
    {
        return Gdiplus::Color(BYTE(std::clamp(a, 0.0f, 1.0f) * 255), GetRValue(c), GetGValue(c), GetBValue(c));
    }

    // A picture from the exe (launcher.rc), decoded once.
    inline Gdiplus::Bitmap* Picture(const wchar_t* name)
    {
        static std::map<std::wstring, std::unique_ptr<Gdiplus::Bitmap>> cache;
        auto [it, fresh] = cache.try_emplace(name);
        if (fresh)
            if (HRSRC res = FindResourceW(nullptr, name, MAKEINTRESOURCEW(10)))   // RT_RCDATA
            {
                const DWORD size = SizeofResource(nullptr, res);
                HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
                std::memcpy(GlobalLock(memory), LockResource(LoadResource(nullptr, res)), size);
                GlobalUnlock(memory);
                IStream* stream = nullptr;
                if (SUCCEEDED(CreateStreamOnHGlobal(memory, TRUE, &stream)))
                    it->second.reset(Gdiplus::Bitmap::FromStream(stream));   // the picture keeps the stream
            }
        return it->second.get();
    }

    // ---- A picture to draw on (top-down 32-bit DIB with its own DC); positions in pixels ----
    struct Canvas
    {
        int w, h;
        HDC dc;
        HBITMAP bmp;
        HGDIOBJ old;
        uint8_t* bits = nullptr;
        std::unique_ptr<Gdiplus::Graphics> g;
        Canvas(int w_, int h_) : w(std::max(1, w_)), h(std::max(1, h_))
        {
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            dc = CreateCompatibleDC(nullptr);
            void* p = nullptr;
            bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
            bits = static_cast<uint8_t*>(p);
            old = SelectObject(dc, bmp);
            g = std::make_unique<Gdiplus::Graphics>(dc);
            g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            g->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
        }
        Canvas(const Canvas&) = delete;
        Canvas& operator=(const Canvas&) = delete;
        ~Canvas()
        {
            g.reset();
            SelectObject(dc, old);
            DeleteObject(bmp);
            DeleteDC(dc);
        }
        void Finish()   // before the pixels are read or written directly
        {
            g->Flush(Gdiplus::FlushIntentionSync);
            GdiFlush();
        }
        void Copy(const Canvas& from, int x, int y)
        {
            Finish();
            BitBlt(dc, 0, 0, w, h, from.dc, x, y, SRCCOPY);
            GdiFlush();
        }
        // One pixel, straight into the picture (after Finish).
        void Blend(int x, int y, COLORREF c, float a)
        {
            if (x < 0 || y < 0 || x >= w || y >= h || a <= 0 || !bits)
                return;
            a = std::min(a, 1.0f);
            uint8_t* p = bits + (size_t(y) * w + x) * 4;
            p[0] = uint8_t(p[0] + (GetBValue(c) - p[0]) * a);
            p[1] = uint8_t(p[1] + (GetGValue(c) - p[1]) * a);
            p[2] = uint8_t(p[2] + (GetRValue(c) - p[2]) * a);
        }
        void Line(float x0, float y0, float x1, float y1, float width, COLORREF c, float a = 1)
        {
            Gdiplus::Pen pen(C(c, a), width);
            g->DrawLine(&pen, x0, y0, x1, y1);
        }
        void Rect(float x, float y, float w_, float h_, COLORREF c, float a = 1)
        {
            Gdiplus::SolidBrush brush(C(c, a));
            g->FillRectangle(&brush, x, y, w_, h_);
        }
        // The arrow at either side of a value.
        void Chevron(float x, float y, float s, int dir, COLORREF c, float a = 1)
        {
            Gdiplus::Pen pen(C(c, a), std::max(1.5f, s * 0.30f));
            const Gdiplus::PointF p[3] = { { x - dir * s * 0.35f, y - s * 0.8f }, { x + dir * s * 0.35f, y }, { x - dir * s * 0.35f, y + s * 0.8f } };
            g->DrawLines(&pen, p, 3);
        }
        // One of launcher/art's pictures, stretched over the space; the white ones take a colour.
        void Art(const wchar_t* name, float x, float y, float w_, float h_, COLORREF c = RGB(255, 255, 255), float a = 1)
        {
            Gdiplus::Bitmap* bitmap = Picture(name);
            if (!bitmap)
                return;
            Gdiplus::ColorMatrix m = { { { GetRValue(c) / 255.0f, 0, 0, 0, 0 }, { 0, GetGValue(c) / 255.0f, 0, 0, 0 }, { 0, 0, GetBValue(c) / 255.0f, 0, 0 },
                                         { 0, 0, 0, a, 0 }, { 0, 0, 0, 0, 1 } } };
            Gdiplus::ImageAttributes how;
            how.SetColorMatrix(&m);
            how.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
            g->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g->DrawImage(bitmap, Gdiplus::RectF(x, y, w_, h_), 0, 0, float(bitmap->GetWidth()), float(bitmap->GetHeight()), Gdiplus::UnitPixel, &how);
        }
        // Before the chosen item: the menus' arrow.
        void Marker(float x, float y, float s, COLORREF c = kRed)
        {
            Gdiplus::SolidBrush brush(C(c));
            const Gdiplus::PointF p[3] = { { x, y - s * 0.72f }, { x + s * 1.25f, y }, { x, y + s * 0.72f } };
            g->FillPolygon(&brush, p, 3);
        }
        // A list's chosen line: one pull of the brush.
        void Lit(float x, float y, float w_, float h_, float a = 1) { Art(L"ART_STROKE", x, y, w_, h_, kBlood, a); }
        // A slider: a worn bar, light as far as its value.
        void Bar(float x, float y, float w_, float h_, float t, bool lit)
        {
            Art(L"ART_BAR", x, y - h_ / 2, w_, h_, kTrack);
            g->SetClip(Gdiplus::RectF(x - 1, y - h_, w_ * t + 1, h_ * 2));
            Art(L"ART_BAR", x, y - h_ / 2, w_, h_, lit ? kRed : kBone);
            g->ResetClip();
        }
        // A button: a pull of the brush in ink, red when chosen (or for the main one).
        void Plate(float x, float y, float w_, float h_, bool hot, bool enabled = true, bool main = false)
        {
            Art(L"ART_STROKE", x, y, w_, h_, !enabled ? kTrack : main ? (hot ? kIce : kRed) : hot ? kRed : RGB(34, 32, 31), enabled ? 1.0f : 0.5f);
        }
        // One of the game's letters, x, y: the pen on the line; z: its size to the one it was drawn at.
        void Letter(const gameart::Glyph& f, float x, float y, float z, COLORREF c, float a)
        {
            Finish();
            gameart::Stretch(gameart::Get().letters, float(f.x), float(f.y), float(f.x + f.w), float(f.y + f.h), x + float(f.left) * z, y + float(f.top) * z,
                             x + float(f.left + f.w) * z, y + float(f.top + f.h) * z, w, h, [&](int px, int py, float pa) { Blend(px, py, c, pa * a); });
        }
    };

    // ---- Lettering: the game's own worn letters; for help and notes, and without the disc, Arial
    // Bold, narrowed: on every Windows, and the same letters as Arial Narrow. ----
    constexpr float kNarrow = 0.82f;
    inline Gdiplus::Font& Font(float px)
    {
        static std::map<int, std::unique_ptr<Gdiplus::Font>> cache;
        auto& f = cache[int(px * 4)];
        for (const wchar_t* name : { L"Arial", L"Segoe UI" })
            if (!f)
            {
                Gdiplus::FontFamily family(name);
                if (family.IsAvailable())
                    f = std::make_unique<Gdiplus::Font>(&family, px, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
            }
        if (!f)
            f = std::make_unique<Gdiplus::Font>(Gdiplus::FontFamily::GenericSansSerif(), px, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        return *f;
    }
    inline Gdiplus::StringFormat& Format()
    {
        static std::unique_ptr<Gdiplus::StringFormat> f;
        if (!f)
        {
            f.reset(Gdiplus::StringFormat::GenericTypographic()->Clone());
            f->SetFormatFlags(f->GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        }
        return *f;
    }
    struct Style { float size; bool plain = false; };   // units; plain: small print, not the game's letters
    // The game's letters, when they are there and have all of the text.
    inline const gameart::Face* GameFace(const std::wstring& text, const Style& s)
    {
        const gameart::Face* face = s.plain ? nullptr : gameart::Get().For(s.size * s_k * 1.06f);
        for (wchar_t c : text)
            if (face && (c < 32 || c > 255 || !face->glyph[size_t(c)].there))
                return nullptr;
        return face;
    }
    inline float Width(const std::wstring& given, const Style& s)
    {
        const std::wstring text = s.plain ? given : gameart::Plain(given);
        if (const gameart::Face* face = GameFace(text, s))
        {
            float steps = 0;
            for (wchar_t c : text)
                steps += face->glyph[size_t(c)].step;
            return steps * s.size * s_k * 1.06f / face->em;
        }
        static Canvas c(1, 1);
        Gdiplus::RectF box;
        c.g->MeasureString(text.c_str(), INT(text.size()), &Font(s.size * s_k), Gdiplus::PointF(0, 0), &Format(), &box);
        return box.Width * kNarrow;
    }
    // y is the middle of the capitals; smaller if it is wider than `room` (0: no limit). Returns the width.
    inline float Text(Canvas& c, Style s, float x, float y, float room, COLORREF col, const std::wstring& given, UINT align = TA_LEFT, float a = 1)
    {
        const std::wstring text = s.plain ? given : gameart::Plain(given);
        float w = Width(text, s);
        while (room > 0 && w > room && s.size > 15)
            s.size -= 1, w = Width(text, s);
        x = align == TA_CENTER ? x - w / 2 : align == TA_RIGHT ? x - w : x;
        if (const gameart::Face* face = GameFace(text, s))
        {
            const float z = s.size * s_k * 1.06f / face->em, foot = std::round(y + s.size * s_k * 0.38f);
            for (wchar_t ch : text)
            {
                const gameart::Glyph& g = face->glyph[size_t(ch)];
                if (ch != L' ')
                    c.Letter(g, x, foot, z, col, a);
                x += g.step * z;
            }
            return w;
        }
        const float px = s.size * s_k, foot = std::round(y + px * 0.36f);   // on a whole pixel: crisp feet
        Gdiplus::Font& font = Font(px);
        Gdiplus::FontFamily family;
        font.GetFamily(&family);
        const float ascent = px * family.GetCellAscent(Gdiplus::FontStyleBold) / std::max<float>(1, family.GetEmHeight(Gdiplus::FontStyleBold));
        Gdiplus::SolidBrush brush(C(col, a));
        const auto before = c.g->Save();
        c.g->TranslateTransform(x, foot - ascent);
        c.g->ScaleTransform(kNarrow, 1);
        c.g->DrawString(text.c_str(), INT(text.size()), &font, Gdiplus::PointF(0, 0), &Format(), &brush);
        c.g->Restore(before);
        return w;
    }

    // ---- The page behind it all ----
    constexpr float kPanelX = 806, kPanelY = 398, kPanelH = 506, kRowW = 1062, kRowH = 54;
    // Where a row's value starts and how wide it is; how long a slider is.
    constexpr float kValueX = 440, kValueW = 606, kSliderX = kValueX + 40, kSliderW = 440;

    inline std::unique_ptr<Canvas> s_page, s_wall;   // without / with what the open section adds
    // The sections: a list down the ink at the left.
    constexpr float kListX = 92, kListW = 560, kListY = 446, kListPitch = 58;
    // The help line: under the box (as the F1 menu).
    constexpr float kHelpX = 790, kHelpY = 916, kHelpW = 1088, kHelpH = 40;

    inline float ItemY(int i) { return kListY + (float(i) + 0.5f) * kListPitch; }
    inline float ItemX(int) { return kListX; }

    inline void PaintPage(const std::wstring& version)
    {
        s_page = std::make_unique<Canvas>(K(1920), K(1080));
        s_wall = std::make_unique<Canvas>(K(1920), K(1080));
        Canvas& c = *s_page;
        c.Rect(0, 0, float(c.w), float(c.h), RGB(12, 11, 11));
        c.Art(L"ART_PAGE", 0, 0, float(c.w), float(c.h));
        c.Art(L"ART_BOX", 774 * s_k, 376 * s_k, 1122 * s_k, 556 * s_k);
        Text(c, { 23 }, 1846 * s_k, 338 * s_k, 0, kBone, L"Recompiled for PC  " + version, TA_RIGHT);
        c.Finish();
        s_wall->Copy(c, 0, 0);
    }

    // ---- Rows ----
    struct RowData
    {
        Kind kind = Kind::Button;
        std::wstring button, help, suffix;
        std::vector<std::wstring> items;
        int value = 0, lo = 0, hi = 100;
        bool on = false;   // a tab: its section is the open one
        long swatch = -1;  // a button for a colour: the colour
        std::function<void()> changed;   // the value was changed here
        bool dragging = false;
    };
    inline RowData* Data(HWND h) { return reinterpret_cast<RowData*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

    inline HWND s_lit = nullptr, s_help = nullptr;   // the chosen row; where its help goes
    inline std::wstring s_sectionHelp;

    inline void Light(HWND row)
    {
        if (row == s_lit)
            return;
        HWND before = s_lit;
        s_lit = row;
        for (HWND h : { before, row })
            if (h && IsWindow(h))
                InvalidateRect(h, nullptr, FALSE);
        RowData* d = row ? Data(row) : nullptr;
        if (s_help)
            SetWindowTextW(s_help, d && !d->help.empty() ? d->help.c_str() : s_sectionHelp.c_str());
    }

    inline std::wstring TextOf(HWND h)
    {
        std::wstring s(size_t(GetWindowTextLengthW(h)) + 1, L'\0');
        s.resize(size_t(GetWindowTextW(h, s.data(), int(s.size()))));
        return s;
    }

    inline void PaintRow(HWND hwnd, Canvas& c)
    {
        RowData& d = *Data(hwnd);
        RECT r;
        GetWindowRect(hwnd, &r);
        MapWindowPoints(nullptr, GetParent(hwnd), reinterpret_cast<POINT*>(&r), 2);
        if (s_wall)
            c.Copy(*s_wall, r.left, r.top);
        const bool enabled = IsWindowEnabled(hwnd), lit = hwnd == s_lit && enabled;
        const float k = s_k, u = std::max(1.0f, 2 * k), w = float(c.w), h = float(c.h), mid = h / 2;
        const std::wstring text = TextOf(hwnd);

        if (d.kind == Kind::Help)
        {
            // One line, or two smaller ones.
            const float room = w - 20 * k;
            if (Style s{ 26, true }; Width(text, s) <= room)
                Text(c, s, w / 2, mid, 0, kHelpInk, text, TA_CENTER);
            else
            {
                s.size = 21;
                size_t cut = text.rfind(L' ', text.size() / 2 + 8);
                cut = cut == std::wstring::npos ? text.size() : cut;
                Text(c, s, w / 2, mid - 10 * k, room, kHelpInk, text.substr(0, cut), TA_CENTER);
                Text(c, s, w / 2, mid + 11 * k, room, kHelpInk, text.substr(std::min(cut + 1, text.size())), TA_CENTER);
            }
            return;
        }
        if (d.kind == Kind::Note)
        {
            Text(c, { 23, true }, k, mid + k, w, kBlack, text, TA_LEFT, 0.8f);
            Text(c, { 23, true }, 0, mid, w, kSilver, text);
            return;
        }
        if (d.kind == Kind::Tab)
        {
            // Off-white, the chosen one red with the arrow before it, as the main menu's.
            const float x = 40 * k;
            if (d.on)
                c.Marker(8 * k, mid, 18 * k, lit ? kIce : kRed);
            Text(c, { 45 }, x, mid, w - x, d.on ? (lit ? kIce : kRed) : lit ? kWhite : kBone, text);
            return;
        }
        if (d.kind == Kind::Foot || d.kind == Kind::Play)
        {
            const bool play = d.kind == Kind::Play;
            c.Plate(0, 0, w, h, lit, enabled, play);
            Text(c, { play ? 58.0f : 30.0f }, w / 2, mid, w - 40 * k, !enabled ? kOff : lit || play ? kWhite : kBone, text, TA_CENTER);
            return;
        }

        // An option: its name, the value after it; the chosen one is red, with the arrow.
        const float vx = kValueX * k, vw = kValueW * k;
        if (lit)
            c.Marker(4 * k, mid - k, 13 * k, kIce);
        const float y = mid - k;
        const Style name{ 31 }, plain{ 31 };
        const COLORREF ink = !enabled ? kOff : lit ? kIce : kBone;
        Text(c, name, 34 * k, y, (kValueX - 40) * k, !enabled ? kOff : lit ? kIce : kBone, text);
        if (d.kind == Kind::Slider)
        {
            const float t = float(d.value - d.lo) / float(std::max(1, d.hi - d.lo));
            c.Bar(kSliderX * k, y, kSliderW * k, 26 * k, t, lit);
            Text(c, plain, vx + vw - 14 * k, y, 0, ink, std::to_wstring(d.value) + d.suffix, TA_RIGHT);
            return;
        }
        if (d.kind == Kind::Button)
        {
            const float bw = std::max(150.0f * k, Width(d.button, plain) + 70 * k), bh = std::min(46 * k, h * 0.92f);
            if (d.swatch >= 0)   // a colour: a stroke of it, on one of ink
            {
                c.Art(L"ART_STROKE", vx + 34 * k, y - bh / 2 - 3 * k, 232 * k, bh + 6 * k, lit ? kRed : RGB(34, 32, 31));
                c.Art(L"ART_STROKE", vx + 46 * k, y - bh / 2 + 5 * k, 208 * k, bh - 10 * k, enabled ? COLORREF(d.swatch) : kTrack);
                return;
            }
            c.Art(L"ART_STROKE", vx + 40 * k, y - bh / 2, bw, bh, enabled ? (lit ? kRed : RGB(58, 55, 52)) : kTrack);
            Text(c, plain, vx + 40 * k + bw / 2, y, 0, !enabled ? kOff : kWhite, d.button, TA_CENTER);
            return;
        }
        const bool check = d.kind == Kind::Check;
        const std::wstring value = check ? (d.value ? L"On" : L"Off") : d.value >= 0 && size_t(d.value) < d.items.size() ? d.items[size_t(d.value)] : L"";
        const float vt = vx + 40 * k, wide = Text(c, plain, vt, y, vw - 100 * k, check && !d.value && !lit ? kSilverDim : ink, value);
        if (lit)   // the arrows; On and Off have one, on the side the value can move to
        {
            if (!check || d.value)
                c.Chevron(vx + 16 * k, y, 13 * k, -1, kIce);
            if (!check || !d.value)
                c.Chevron(check ? vt + wide + 24 * k : vx + vw - 34 * k, y, 13 * k, 1, kIce);
        }
    }

    // ---- The list that opens from a row (an owner-drawn menu) ----
    struct MenuItem { int id; std::wstring text; bool current; };   // id 0: a line
    inline std::vector<MenuItem> s_menuItems;
    inline int PickFrom(HWND owner, const std::vector<MenuItem>& items, POINT at, UINT align)
    {
        s_menuItems = items;
        HMENU menu = CreatePopupMenu();
        MENUINFO mi{ sizeof(mi) };
        mi.fMask = MIM_BACKGROUND;
        mi.hbrBack = theme::Brush(kCoal);
        SetMenuInfo(menu, &mi);
        for (size_t i = 0; i < s_menuItems.size(); i++)
            AppendMenuW(menu, MF_OWNERDRAW | (s_menuItems[i].id ? 0 : MF_DISABLED), UINT_PTR(s_menuItems[i].id), LPCWSTR(i));
        const int pick = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_TOPALIGN | align, at.x, at.y, 0, owner, nullptr);
        DestroyMenu(menu);
        return pick;
    }
    inline POINT BelowValue(HWND row)
    {
        RECT r;
        GetWindowRect(row, &r);
        return { r.left + K(kValueX + 40), r.bottom - K(4) };
    }
    // For the window's WM_MEASUREITEM / WM_DRAWITEM.
    inline bool MenuMessage(UINT msg, LPARAM lp)
    {
        if (msg == WM_MEASUREITEM)
        {
            auto& m = *reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            if (m.CtlType != ODT_MENU || m.itemData >= s_menuItems.size())
                return false;
            m.itemWidth = UINT(std::max(int(Width(s_menuItems[m.itemData].text, { 29 })) + K(30), K(300)));
            m.itemHeight = UINT(s_menuItems[m.itemData].id ? K(48) : K(14));
            return true;
        }
        if (msg == WM_DRAWITEM)
        {
            auto& d = *reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if (d.CtlType != ODT_MENU || d.itemData >= s_menuItems.size())
                return false;
            const MenuItem& item = s_menuItems[d.itemData];
            const int w = d.rcItem.right - d.rcItem.left, h = d.rcItem.bottom - d.rcItem.top;
            Canvas c(w, h);
            RECT all{ 0, 0, w, h };
            FillRect(c.dc, &all, theme::Brush(kCoal));
            const bool hot = item.id && (d.itemState & ODS_SELECTED);
            if (!item.id)
                c.Line(float(K(16)), h * 0.5f, float(w - K(16)), h * 0.5f, 1, kSilverDim, 0.5f);
            else
            {
                if (hot)
                    c.Lit(0, 0, float(w), float(h));
                Text(c, { 29 }, float(K(22)), h * 0.5f, float(w - K(30)), hot ? kWhite : item.current ? kIce : kBone, item.text);
            }
            c.Finish();
            BitBlt(d.hDC, d.rcItem.left, d.rcItem.top, w, h, c.dc, 0, 0, SRCCOPY);
            return true;
        }
        return false;
    }

    inline void Clicked(HWND h) { SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), BN_CLICKED), LPARAM(h)); }

    // A list's choice changed (as a combo box tells its window).
    inline void Chosen(HWND h) { SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), CBN_SELCHANGE), LPARAM(h)); }

    inline void Change(HWND h, int by)
    {
        RowData& d = *Data(h);
        if (d.kind == Kind::Check)
            d.value = !d.value;
        else if (d.kind == Kind::List && !d.items.empty())
            d.value = (d.value + by + int(d.items.size())) % int(d.items.size());
        else if (d.kind == Kind::Slider)
            d.value = std::clamp(d.value + by * std::max(1, (d.hi - d.lo) / 100), d.lo, d.hi);
        InvalidateRect(h, nullptr, FALSE);
        if (d.kind == Kind::List)
            Chosen(h);
        if (d.changed)
            d.changed();
    }
    inline void Press(HWND h)
    {
        RowData& d = *Data(h);
        if (d.kind == Kind::Check)
            Change(h, 1);
        else if (d.kind == Kind::List)
        {
            std::vector<MenuItem> items;
            for (size_t i = 0; i < d.items.size(); i++)
                items.push_back({ int(i) + 1, d.items[i], int(i) == d.value });
            if (int pick = PickFrom(GetParent(h), items, BelowValue(h), TPM_LEFTALIGN))
            {
                d.value = pick - 1;
                Chosen(h);
                if (d.changed)
                    d.changed();
            }
            InvalidateRect(h, nullptr, FALSE);
        }
        else if (d.kind != Kind::Slider)
            Clicked(h);
    }

    // Between the ring and the options.
    inline void FocusRing(HWND from)
    {
        for (HWND h = GetWindow(GetParent(from), GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
            if (RowData* d = Data(h); d && d->kind == Kind::Tab && d->on)
                SetFocus(h);
    }
    inline void FocusOptions(HWND from)
    {
        for (HWND h = GetWindow(GetParent(from), GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
            if (RowData* d = Data(h); d && d->kind != Kind::Tab && IsWindowVisible(h))
            {
                SetFocus(h);
                return;
            }
    }

    inline LRESULT CALLBACK RowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
    {
        RowData* d = Data(h);
        if (!d)
            return DefWindowProcW(h, msg, wp, lp);
        const bool still = d->kind == Kind::Help || d->kind == Kind::Note;
        auto drag = [&](int x) {
            const float w = float(K(kSliderW)), t = std::clamp((x - K(kSliderX)) / w, 0.0f, 1.0f);
            d->value = d->lo + int(std::lround(t * float(d->hi - d->lo)));
            InvalidateRect(h, nullptr, FALSE);
            if (d->changed)
                d->changed();
        };
        switch (msg)
        {
        case WM_NCDESTROY:
            if (s_lit == h) s_lit = nullptr;
            if (s_help == h) s_help = nullptr;
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            delete d;
            break;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            RECT r;
            GetClientRect(h, &r);
            Canvas c(r.right, r.bottom);
            PaintRow(h, c);
            c.Finish();
            BitBlt(dc, 0, 0, r.right, r.bottom, c.dc, 0, 0, SRCCOPY);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_SETTEXT:
        case WM_ENABLE:
            InvalidateRect(h, nullptr, FALSE);
            break;
        case WM_NCHITTEST: return still ? HTTRANSPARENT : HTCLIENT;
        case WM_GETDLGCODE:
        {
            LRESULT code = DLGC_WANTARROWS;
            if (lp && reinterpret_cast<MSG*>(lp)->message == WM_KEYDOWN && wp == VK_RETURN)
                code |= DLGC_WANTMESSAGE;
            return code;
        }
        case WM_SETFOCUS:
            Light(h);
            return 0;
        case WM_MOUSEMOVE:
        {
            // Only when the mouse really moved: a list closing over a row must not choose it.
            static POINT last{ -1, -1 };
            POINT now;
            GetCursorPos(&now);
            if (now.x != last.x || now.y != last.y)
                Light(h);
            last = now;
            if (d->dragging)
                drag(GET_X_LPARAM(lp));
            return 0;
        }
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN:
        {
            SetFocus(h);
            const int x = GET_X_LPARAM(lp), left = K(kValueX), w = K(kValueW);
            if (d->kind == Kind::Slider)
            {
                if (x >= K(kSliderX - 16) && x <= K(kSliderX + kSliderW + 16))
                {
                    d->dragging = true;
                    SetCapture(h);
                    drag(x);
                }
            }
            else if (d->kind == Kind::List && x < left + K(45) && x > left - K(20))
                Change(h, -1);
            else if (d->kind == Kind::List && x > left + w - K(45))
                Change(h, 1);
            else
                Press(h);
            return 0;
        }
        case WM_LBUTTONUP:
            if (d->dragging)
                ReleaseCapture();
            return 0;
        case WM_CAPTURECHANGED:
            d->dragging = false;
            return 0;
        case WM_KEYDOWN:
            switch (wp)
            {
            case VK_LEFT:
            case VK_RIGHT:
                if (d->kind == Kind::Tab)
                {
                    if (wp == VK_RIGHT)
                        FocusOptions(h);
                }
                else if (d->kind == Kind::Foot || d->kind == Kind::Play)
                    SetFocus(GetNextDlgTabItem(GetParent(h), h, wp == VK_LEFT));
                else if (d->kind != Kind::Button)
                    Change(h, wp == VK_LEFT ? -1 : 1);
                else if (wp == VK_LEFT)
                    FocusRing(h);
                return 0;
            case VK_UP:
            case VK_DOWN:
            {
                HWND next = GetNextDlgTabItem(GetParent(h), h, wp == VK_UP);
                RowData* n = next ? Data(next) : nullptr;
                if (d->kind == Kind::Tab)   // along the ring, showing each section
                {
                    if (n && n->kind == Kind::Tab)
                    {
                        SetFocus(next);
                        Clicked(next);
                    }
                }
                else if (n && n->kind == Kind::Tab)   // up from the first option
                    FocusRing(h);
                else if (n)
                    SetFocus(next);
                return 0;
            }
            case VK_RETURN:
            case VK_SPACE:
                if (d->kind == Kind::Tab)
                    FocusOptions(h);
                else
                    Press(h);
                return 0;
            }
            break;
        // What the rows stand for.
        case CB_ADDSTRING:
            d->items.push_back(reinterpret_cast<const wchar_t*>(lp));
            return LRESULT(d->items.size()) - 1;
        case CB_GETCURSEL:
        case BM_GETCHECK:
        case TBM_GETPOS: return d->value;
        case CB_SETCURSEL:
        case BM_SETCHECK:
            d->value = int(wp);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        case TBM_SETRANGE:
            d->lo = short(LOWORD(lp)), d->hi = short(HIWORD(lp));
            return 0;
        case TBM_SETPOS:
            d->value = std::clamp(int(lp), d->lo, d->hi);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

    inline void Register(HINSTANCE instance)
    {
        static ULONG_PTR token;
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&token, &input, nullptr);
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = RowProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClass;
        RegisterClassExW(&wc);
    }

    // x, y, w, h: units of the 1920 x 1080 layout.
    inline HWND Make(HWND parent, Kind kind, int id, const wchar_t* text, float x, float y, float w, float h, const wchar_t* help = L"")
    {
        const bool still = kind == Kind::Help || kind == Kind::Note;
        HWND c = CreateWindowExW(0, kClass, text, WS_CHILD | WS_VISIBLE | (still ? 0 : WS_TABSTOP), K(x), K(y), K(x + w) - K(x), K(y + h) - K(y), parent,
                                 reinterpret_cast<HMENU>(intptr_t(id)), GetModuleHandleW(nullptr), nullptr);
        auto* d = new RowData;
        d->kind = kind;
        d->help = help;
        SetWindowLongPtrW(c, GWLP_USERDATA, LONG_PTR(d));
        if (kind == Kind::Help)
            s_help = c;
        return c;
    }
}
