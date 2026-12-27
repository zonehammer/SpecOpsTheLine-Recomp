// The pictures of the F1 menu (launcher/art, made by tools/make_menu_art.py),
// kept inside the program on every system.
#pragma once

#include <cstddef>
#include <cstdint>

namespace sotl::menu_art
{
    struct File { const char* name; const uint8_t* data; size_t size; };
    const File* Find(const char* name);   // "menu", "box", "bar", "stroke", as the files are called
}
