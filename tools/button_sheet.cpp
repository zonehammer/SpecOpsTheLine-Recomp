// Draws the game's two sheets of button pictures in every style, without the game (a TGA file).
//   clang++ -std=c++20 -O2 -I runtime/src tools/button_sheet.cpp -o button_sheet
//   button_sheet out.tga menu.rgba hud.rgba       (the game's own, 256 x 256, from your disc; may be left out)
#include "sotl_prompt_icons.h"

using namespace sotl::icons;

int main(int argc, char** argv)
{
    constexpr int kScale = 3, S = kSide * kScale, W = S * 4, H = S * 2;
    std::vector<uint8_t> out(size_t(W) * H * 4, 0);
    auto keys = [](const char* pad, Label& l) {
        static const struct { const char *pad, *text; int mouse; } k[] = {
            { "A", "SPC", 0 }, { "B", "E", 0 }, { "X", "Q", 0 }, { "Y", nullptr, 1 }, { "DPAD_DOWN", "v", 0 }, { "DPAD_UP", "^", 0 }, { "DPAD_LEFT", "<", 0 }, { "DPAD_RIGHT", ">", 0 },
            { "LB", "SHFT", 0 }, { "RB", "F", 0 }, { "LT", nullptr, 1 }, { "RT", nullptr, 0 }, { "START", "ESC", 0 }, { "BACK", "TAB", 0 }, { "LTHUMB", "ALT", 0 }, { "RTHUMB", nullptr, 2 }, { "MOVE", "WASD", 0 }, { "LOOK", nullptr, -1 },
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
    for (int k = 0; k < 2; k++)
    {
        std::vector<Rgba> game(size_t(kSide) * kSide);
        if (FILE* f = argc > 2 + k ? std::fopen(argv[2 + k], "rb") : nullptr)
            std::fread(game.data(), 4, game.size(), f), std::fclose(f);
        for (int st = -1; st < 3; st++)
        {
            const Canvas c = DrawSheet(st < 0 ? Sheet::None : k ? Sheet::Hud : Sheet::Menu, Style(std::max(st, 0)), kScale, game, keys);
            for (int y = 0; y < c.h; y++)
                std::memcpy(&out[(size_t(k * S + y) * W + (st + 1) * S) * 4], &c.px[size_t(y) * c.w * 4], size_t(c.w) * 4);
        }
    }
    for (size_t i = 0; i < out.size(); i += 4)
        std::swap(out[i], out[i + 2]);
    const uint8_t head[18] = { 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, uint8_t(W & 255), uint8_t(W >> 8), uint8_t(H & 255), uint8_t(H >> 8), 32, 0x28 };
    FILE* f = std::fopen(argc > 1 ? argv[1] : "sheet.tga", "wb");
    std::fwrite(head, 1, 18, f);
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
}
