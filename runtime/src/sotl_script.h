// The game's own script system, for our own code: finding a variable of an object and calling a
// script function by name. Game thread only (sotl_script.cpp).
#pragma once
#include "ppc_context.h"
#include <string>

namespace sotl::script
{
    struct Property { uint32_t offset = 0, extra = 0; };   // extra: a bool's mask, a struct's type

    // A variable of a class (object +0x34) or struct; offset 0 when there is none.
    Property Find(PPCContext& ctx, uint8_t* base, uint32_t type, const char* name);
    inline uint32_t ClassOf(uint8_t* base, uint32_t object) { return PPC_LOAD_U32(object + 0x34); }

    void Call(PPCContext& ctx, uint8_t* base, uint32_t object, const char* function, uint32_t params);
    const std::string& NameOf(PPCContext& ctx, uint8_t* base, uint32_t object);
    // Whether a film covers the picture, the loading film too (sotl_movies.cpp).
    bool FilmShown(PPCContext& ctx, uint8_t* base);
    void Command(PPCContext& ctx, uint8_t* base, uint32_t player, const char* text);

    // sotl_camera.cpp, when the player's native UpdateRotation looks up the event that turns the view.
    void MouseTurn(PPCContext& ctx, uint8_t* base, uint32_t player);
    // sotl_cheats.cpp, from every tick of the player.
    void CheatTick(PPCContext& ctx, uint8_t* base, uint32_t player);
}
