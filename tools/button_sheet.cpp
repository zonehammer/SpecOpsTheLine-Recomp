// Draws every button picture on one sheet, without the game (a TGA file): one block of rows for
// each style.
//   clang++ -std=c++20 -O2 -I runtime/src tools/button_sheet.cpp -o button_sheet && button_sheet out.tga
#include "sotl_prompt_icons.h"

using namespace sotl::icons;

int main(int argc, char** argv)
{
    constexpr int W = 1600, H = 1500, kScale = 3;
    std::vector<uint8_t> out(size_t(W) * H * 4, 0);
    auto put = [&](const Canvas& c, int x0, int y0) {
        for (int y = 0; y < c.h && y0 + y < H; y++)
            for (int x = 0; x < c.w && x0 + x < W; x++)
                std::memcpy(&out[(size_t(y0 + y) * W + x0 + x) * 4], &c.px[(size_t(y) * c.w + x) * 4], 4);
    };
    auto keys = [](const char* pad, Label& l) {
        static const struct { const char *pad, *text; int mouse; } k[] = {
            { "A", "SPC", 0 }, { "B", "E", 0 }, { "X", "Q", 0 }, { "Y", nullptr, 1 }, { "DPAD_DOWN", "v", 0 }, { "DPAD_UP", "^", 0 }, { "DPAD_LEFT", "<", 0 }, { "DPAD_RIGHT", ">", 0 },
            { "LB", "SHFT", 0 }, { "RB", "F", 0 }, { "LT", nullptr, 1 }, { "RT", nullptr, 0 }, { "START", "ESC", 0 }, { "BACK", "TAB", 0 }, { "MOVE", "WASD", 0 }, { "LOOK", nullptr, -1 },
            { "MOVE_UP", "W", 0 }, { "MOVE_DOWN", "S", 0 }, { "MOVE_LEFT", "A", 0 }, { "MOVE_RIGHT", "D", 0 } };
        for (auto& e : k)
            if (!std::strcmp(e.pad, pad))
            {
                l.kind = e.text ? Label::Kind::Text : Label::Kind::Mouse;
                l.text = e.text ? e.text : "";
                l.mouseButton = e.mouse;
                return true;
            }
        return false;
    };
    int y = 0;
    for (int st = 0; st < 3; st++)
    {
        int x = 0, row = 0;
        for (auto& b : kButtons)
        {
            const Canvas c = Draw(b, Style(st), b.w >= 128 ? 1 : kScale, keys);
            if (c.w == 0)
                continue;
            if (x + c.w > W)
                x = 0, y += row + 4, row = 0;
            put(c, x, y);
            x += c.w + 4, row = std::max(row, c.h);
        }
        y += row + 12;
    }
    int x = 0;
    for (const char* n : { "A", "B", "X", "O", "LB", "RB", "L1", "R1", "F1", "ESC" })
        for (int h : { 28, 56 })
        {
            const Canvas c = ForMenu(n, h);
            put(c, x, y);
            x += c.w + 8;
        }
    for (size_t i = 0; i < out.size(); i += 4)
        std::swap(out[i], out[i + 2]);
    const uint8_t head[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, uint8_t(W & 255), uint8_t(W >> 8), uint8_t(H & 255), uint8_t(H >> 8), 32, 0x28 };
    FILE* f = std::fopen(argc > 1 ? argv[1] : "sheet.tga", "wb");
    std::fwrite(head, 1, 18, f);
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
}
