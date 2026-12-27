// Puts the files in the program as they are (.incbin): no tool, no copy next to the exe.
#include "menu_art.h"

#include <cstring>

#ifdef _WIN32
#define ART_SECTION ".section .rdata,\"dr\"\n"
#else
#define ART_SECTION ".section .rodata\n"
#endif
#define ART(name, file)                                                                                     \
    __asm__(ART_SECTION ".balign 16\n.globl sotl_art_" #name "\nsotl_art_" #name ":\n.incbin \"" SOTL_ART_DIR "/" file \
            "\"\n.globl sotl_art_" #name "_end\nsotl_art_" #name "_end:\n.byte 0\n.text\n");                 \
    extern "C" const uint8_t sotl_art_##name[], sotl_art_##name##_end[];

ART(menu, "art/menu.png")
ART(box, "art/box.png")
ART(bar, "art/bar.png")
ART(stroke, "art/stroke.png")

namespace sotl::menu_art
{
    const File* Find(const char* name)
    {
#define FILE_(n) { #n, sotl_art_##n, size_t(sotl_art_##n##_end - sotl_art_##n) }
        static const File files[] = { FILE_(menu), FILE_(box), FILE_(bar), FILE_(stroke) };
        for (const File& f : files)
            if (!std::strcmp(f.name, name))
                return &f;
        return nullptr;
    }
}
