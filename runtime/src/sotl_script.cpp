// Spec Ops: The Line: the events the engine sends to its scripts and levels.
//
// Unreal calls a script event by name through one function (sub_8232D6B0, FindFunctionChecked:
// object, name). Every step of a level's event graph (Kismet) gets "Activated" that way.
//
// 1. The title screen that never showed "Press Start". The title level opens in two rounds: once
//    at once, and again when the profile has been read (its ProfileReadComplete event unloads
//    everything and starts over). The step that fades in from black, SeqAct_CameraFade_2, also
//    asks for the level Intel_Menu, and the title waits for that level. It fades for four
//    seconds. On the console the second round took longer than that. Here it is there after two
//    or three, finds the fade still running from the first round, is ignored, and Intel_Menu is
//    never loaded: the loading ring turned for ever, about every second time.
//    So when the second round begins (SeqAct_CameraFade_6, back to black), the first fade ends.
// 2. Diagnostics. SOTL_TRACE_SCRIPT=<name>[,<name>...] logs these calls with the object's path,
//    "*" all of them.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "ppc_context.h"

#include <cstdlib>
#include <string>
#include <unordered_map>

using namespace sotl;

extern "C" void __imp__sub_8232D6B0(PPCContext& ctx, uint8_t* base);
PPC_EXTERN_FUNC(sub_82322390);      // FName::ToString(name*, string*)
PPC_EXTERN_FUNC(sub_8232B8E0);      // UObject::GetFullName(string*, object, stop outer)

namespace
{
    constexpr uint32_t kObjectName = 0x2C;          // UObject: its name { index, number + 1 }
    constexpr uint32_t kFadeTimeRemaining = 0x10C;  // USeqAct_CameraFade

    // The text of a guest string { characters, count, capacity }.
    std::string Text(uint8_t* base, uint32_t at)
    {
        std::string s;
        uint32_t p = PPC_LOAD_U32(at), n = PPC_LOAD_U32(at + 4);
        for (uint32_t i = 0; p && i + 1 < n && i < 300; i++)
            s += char(PPC_LOAD_U16(p + i * 2));
        return s;
    }

    // Runs one of the engine's "write it into this string" functions below the caller's stack.
    template <typename Call>
    std::string Ask(PPCContext& ctx, uint8_t* base, Call&& call)
    {
        PPCContext saved = ctx;
        ctx.r1.u64 -= 0x200;
        uint32_t out = ctx.r1.u32 + 0x100;
        for (int i = 0; i < 16; i += 4)
            PPC_STORE_U32(out + i, 0);
        call(out);
        std::string s = Text(base, out);
        ctx = saved;
        return s;
    }

    const std::string& Name(PPCContext& ctx, uint8_t* base, uint64_t name)
    {
        static thread_local std::unordered_map<uint64_t, std::string> names;
        auto [it, fresh] = names.try_emplace(name);
        if (fresh)
            it->second = Ask(ctx, base, [&](uint32_t out) {
                PPC_STORE_U64(out + 0x20, name);
                ctx.r3.u64 = out + 0x20;
                ctx.r4.u64 = out;
                sub_82322390(ctx, base);
            });
        return it->second;
    }

    std::string Path(PPCContext& ctx, uint8_t* base, uint32_t object)
    {
        return Ask(ctx, base, [&](uint32_t out) {
            ctx.r3.u64 = out;
            ctx.r4.u64 = object;
            ctx.r5.u64 = 0;
            sub_8232B8E0(ctx, base);
        });
    }

    void TitleFade(PPCContext& ctx, uint8_t* base, uint32_t object)
    {
        static uint32_t firstFade = 0;
        const std::string& name = Name(ctx, base, PPC_LOAD_U64(object + kObjectName));
        bool in = name == "SeqAct_CameraFade_2", out = name == "SeqAct_CameraFade_6";
        if ((!in && !out) || Path(ctx, base, object).find("FRONTEND-TheLine_P.") == std::string::npos)
            return;
        if (in)
            firstFade = object;
        else if (firstFade)
        {
            PPC_STORE_U32(firstFade + kFadeTimeRemaining, 0);
            firstFade = 0;
            Log("Title screen: starting over with the profile, first fade ended");
        }
    }
}

PPC_FUNC(sub_8232D6B0)
{
    static const std::string trace = [] { const char* e = std::getenv("SOTL_TRACE_SCRIPT"); return std::string(e ? e : ""); }();
    static const bool fix = !std::getenv("SOTL_NO_TITLE_FIX");
    const std::string& event = Name(ctx, base, ctx.r4.u64);
    if (fix && ctx.r3.u32 && event == "Activated")
        TitleFade(ctx, base, ctx.r3.u32);
    if (!trace.empty() && (trace == "*" || ("," + trace + ",").find("," + event + ",") != std::string::npos))
        Log("Script: %s.%s", Path(ctx, base, ctx.r3.u32).c_str(), event.c_str());
    __imp__sub_8232D6B0(ctx, base);
}
#endif
