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
// 3. SOTL_COMMANDS="<seconds>:<command>[;<seconds>:<command>...]" gives the game's own console
//    commands at those times, on the game's thread: "God", "AllAmmo", "KillEnemies", "SloMo 2",
//    "UnlockAllMissionsPersistent" and the rest of its YCheatManager. For tests.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "ppc_context.h"

#include <chrono>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "sotl_script.h"

using namespace sotl;

extern "C" void __imp__sub_8232D6B0(PPCContext& ctx, uint8_t* base);
PPC_EXTERN_FUNC(sub_82321EF8);      // FName::FName(name*, text, 1 = add)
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

    // Calls a script function of an object by name, with its parameters at `params` (guest).
    void CallScript(PPCContext& ctx, uint8_t* base, uint32_t object, const char* function, uint32_t params)
    {
        PPCContext saved = ctx;
        ctx.r1.u64 -= 0x200;
        uint32_t at = ctx.r1.u32 + 0x80;
        for (size_t i = 0; i <= std::strlen(function); i++)
            PPC_STORE_U16(at + 0x10 + uint32_t(i) * 2, uint8_t(function[i]));
        ctx.r3.u64 = at;
        ctx.r4.u64 = at + 0x10;
        ctx.r5.u64 = 1;
        sub_82321EF8(ctx, base);
        ctx.r4.u64 = PPC_LOAD_U64(at);
        ctx.r3.u64 = object;
        ctx.r5.u64 = 0;
        __imp__sub_8232D6B0(ctx, base);
        ctx.r4.u64 = ctx.r3.u64;
        ctx.r3.u64 = object;
        ctx.r5.u64 = params;
        ctx.r6.u64 = 0;
        PPC_CALL_INDIRECT_FUNC(PPC_LOAD_U32(PPC_LOAD_U32(object) + 252));   // ProcessEvent
        ctx = saved;
    }

    // A console command, as if typed by the player: PlayerController.ConsoleCommand
    // (string Command, optional bool bWriteToLog) returns string.
    void Command(PPCContext& ctx, uint8_t* base, uint32_t player, const std::string& text)
    {
        PPCContext saved = ctx;
        ctx.r1.u64 -= 0x400;
        uint32_t params = ctx.r1.u32 + 0x80, chars = params + 0x40, n = uint32_t(text.size()) + 1;
        for (int i = 0; i < 0x40; i += 4)
            PPC_STORE_U32(params + i, 0);
        for (uint32_t i = 0; i < n; i++)
            PPC_STORE_U16(chars + i * 2, uint16_t(text.c_str()[i]));
        PPC_STORE_U32(params, chars);
        PPC_STORE_U32(params + 4, n);
        PPC_STORE_U32(params + 8, n);
        CallScript(ctx, base, player, "ConsoleCommand", params);
        Log("Console: %s: %s", text.c_str(), Text(base, params + 16).c_str());
        ctx = saved;
    }

    // SOTL_COMMANDS, from the player's own tick.
    void TimedCommands(PPCContext& ctx, uint8_t* base, uint32_t player)
    {
        struct Step { double at; std::string text; };
        static std::vector<Step> steps = [] {
            std::vector<Step> r;
            const char* e = std::getenv("SOTL_COMMANDS");
            std::string all = e ? e : "";
            for (size_t p = 0; p < all.size();)
            {
                size_t q = std::min(all.find(';', p), all.size()), c = all.find(':', p);
                if (c < q)
                    r.push_back({ std::atof(all.c_str() + p), all.substr(c + 1, q - c - 1) });
                p = q + 1;
            }
            return r;
        }();
        static const auto start = std::chrono::steady_clock::now();
        static size_t next = 0;
        static bool busy = false;
        if (busy || next >= steps.size() || std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < steps[next].at)
            return;
        busy = true;
        CallScript(ctx, base, player, "EnableCheats", 0);
        Command(ctx, base, player, steps[next++].text);
        busy = false;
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

namespace sotl::script
{
    // Walks a class (or struct) and what it is made from: UStruct super +0x3C, first field +0x44,
    // UField next +0x40, UProperty offset +0x58, UBoolProperty mask / UStructProperty struct +0x78.
    Property Find(PPCContext& ctx, uint8_t* base, uint32_t type, const char* name)
    {
        static std::unordered_map<std::string, Property> found;
        auto [it, fresh] = found.try_emplace(std::to_string(type) + name);
        if (fresh)
        {
            for (uint32_t c = type; c && !it->second.offset; c = PPC_LOAD_U32(c + 0x3C))
                for (uint32_t f = PPC_LOAD_U32(c + 0x44); f; f = PPC_LOAD_U32(f + 0x40))
                    if (Name(ctx, base, PPC_LOAD_U64(f + kObjectName)) == name)
                    {
                        it->second = { PPC_LOAD_U32(f + 0x58), PPC_LOAD_U32(f + 0x78) };
                        break;
                    }
            Log("Script: %s is at +%X (%X)", name, it->second.offset, it->second.extra);
        }
        return it->second;
    }

    const std::string& NameOf(PPCContext& ctx, uint8_t* base, uint32_t object) { return Name(ctx, base, PPC_LOAD_U64(object + kObjectName)); }
    void Call(PPCContext& ctx, uint8_t* base, uint32_t object, const char* function, uint32_t params) { CallScript(ctx, base, object, function, params); }
    void Command(PPCContext& ctx, uint8_t* base, uint32_t player, const char* text)
    {
        CallScript(ctx, base, player, "EnableCheats", 0);
        ::Command(ctx, base, player, text);
    }
}

PPC_FUNC(sub_8232D6B0)
{
    static const std::string trace = [] { const char* e = std::getenv("SOTL_TRACE_SCRIPT"); return std::string(e ? e : ""); }();
    static const bool fix = !std::getenv("SOTL_NO_TITLE_FIX");
    const std::string& event = Name(ctx, base, ctx.r4.u64);
    if (fix && ctx.r3.u32 && event == "Activated")
        TitleFade(ctx, base, ctx.r3.u32);
    if (uint32_t(ctx.lr) == 0x82B73788)
        script::MouseTurn(ctx, base, ctx.r3.u32);
    static const bool commands = std::getenv("SOTL_COMMANDS") != nullptr;
    if (event == "PlayerTick")
    {
        if (commands)
            TimedCommands(ctx, base, ctx.r3.u32);
        script::CheatTick(ctx, base, ctx.r3.u32);
    }
    if (!trace.empty() && (trace == "*" || ("," + trace + ",").find("," + event + ",") != std::string::npos))
        Log("Script: %s.%s (from %X)", Path(ctx, base, ctx.r3.u32).c_str(), event.c_str(), uint32_t(ctx.lr));
    __imp__sub_8232D6B0(ctx, base);
}
#endif
