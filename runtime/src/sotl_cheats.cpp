// Spec Ops: The Line: cheats, all through variables the game has for them. Set again on every tick
// of the player, because levels, deaths and cutscenes make new objects or clear them.
//
// - God mode: Controller.bGodMode, which Pawn.InGodMode answers with.
// - Squad god mode: the same for Lugo and Adams.
// - Endless ammo: YGamePawn.m_consumesNoAmmunition, for guns (no reloading) and grenades.
// - One-hit kills: the damage you do counts 1000 times (Pawn.DamageScaling, which
//   YGameInfo.ReduceDamage applies). Taking the enemies' health away instead made the soldiers in
//   the epilogue, who only fight if you do, attack at once.
// - Unlock chapters: YProfileSettings.UnlockAllMissions, kept in the save. Looked at again and
//   again, because pressing Start with a new save resets the profile. The menu's own copy of the
//   progress ("PlayerProgress") is taken when the title level loads, so it is set as well.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "options.h"
#include "sotl_script.h"

#include <chrono>
#include <cstdlib>
#include <unordered_map>

using namespace sotl;
using namespace sotl::script;

namespace
{
    bool SetFlag(PPCContext& ctx, uint8_t* base, uint32_t object, const char* name, bool on)
    {
        Property p = object ? Find(ctx, base, ClassOf(base, object), name) : Property{};
        if (!p.offset)
            return false;
        uint32_t old = PPC_LOAD_U32(object + p.offset), now = on ? old | p.extra : old & ~p.extra;
        if (now != old)
            PPC_STORE_U32(object + p.offset, now);
        return true;
    }

    uint32_t Pointer(PPCContext& ctx, uint8_t* base, uint32_t object, const char* name)
    {
        Property p = object ? Find(ctx, base, ClassOf(base, object), name) : Property{};
        return p.offset ? PPC_LOAD_U32(object + p.offset) : 0;
    }

    int Team(PPCContext& ctx, uint8_t* base, uint32_t pawn)
    {
        PPCContext saved = ctx;
        ctx.r1.u64 -= 0x100;
        uint32_t params = ctx.r1.u32 + 0x80;
        PPC_STORE_U32(params, 0xFF000000);
        Call(ctx, base, pawn, "GetTeamNum", params);
        int team = PPC_LOAD_U8(params);
        ctx = saved;
        return team;
    }

    void Said(bool now, bool& before, const char* name)
    {
        if (now != before)
            Log("Cheat: %s %s", name, now ? "on" : "off");
        before = now;
    }
}

static void UnlockChapters(PPCContext& ctx, uint8_t* base, uint32_t player)
{
    static auto s_next = std::chrono::steady_clock::now();
    if (std::chrono::steady_clock::now() < s_next)
        return;
    s_next = std::chrono::steady_clock::now() + std::chrono::milliseconds(200);

    constexpr uint32_t kLast = 16;      // the epilogue
    PPCContext saved = ctx;
    ctx.r1.u64 -= 0x200;
    const uint32_t params = ctx.r1.u32 + 0x80;
    auto call = [&](uint32_t object, const char* function, uint32_t a = 0, uint32_t b = 0, uint32_t c = 0, uint32_t d = 0) {
        for (int i = 0; i < 0x40; i += 4)
            PPC_STORE_U32(params + i, 0);
        PPC_STORE_U32(params, a), PPC_STORE_U32(params + 4, b), PPC_STORE_U32(params + 8, c), PPC_STORE_U32(params + 12, d);
        Call(ctx, base, object, function, params);
        return PPC_LOAD_U32(params);
    };
    if (uint32_t profile = call(player, "GetProfile"); profile && call(profile, "GetMissionProgressByNumber") != kLast)
    {
        call(profile, "UnlockAllMissions");
        const bool done = call(profile, "GetMissionProgressByNumber") == kLast;
        static bool s_said = false;
        if (done || !s_said)
            Log("Cheat: chapters %s", done ? "unlocked" : "not unlocked yet, the profile isn't ready");
        s_said = true;
        if (done)
        {
            call(player, "SaveProfile");
            if (uint32_t game = Pointer(ctx, base, Pointer(ctx, base, player, "WorldInfo"), "Game"))
            {
                static const char kKey[] = "PlayerProgress";
                const uint32_t text = params + 0x80;
                for (uint32_t i = 0; i < sizeof(kKey); i++)
                    PPC_STORE_U16(text + i * 2, kKey[i]);
                call(game, "SetPersistenDataINT", text, sizeof(kKey), sizeof(kKey), kLast);
            }
        }
    }
    ctx = saved;
}

// SOTL_TRACE_HEALTH=1: every change of an enemy's health.
static void TraceHealth(PPCContext& ctx, uint8_t* base, uint32_t player)
{
    static std::unordered_map<uint32_t, float> seen;
    int left = 500;
    for (uint32_t p = Pointer(ctx, base, Pointer(ctx, base, player, "WorldInfo"), "PawnList"); p && left--; p = Pointer(ctx, base, p, "NextPawn"))
    {
        Property health = Find(ctx, base, ClassOf(base, p), "m_health");
        if (!health.offset)
            continue;
        PPCRegister value;
        value.u32 = PPC_LOAD_U32(p + health.offset + Find(ctx, base, health.extra, "m_currentValue").offset);
        auto [it, fresh] = seen.try_emplace(p, value.f32);
        if (fresh)
            Log("Health: %08X, team %d: starts with %.0f", p, Team(ctx, base, p), value.f32);
        if (!fresh && it->second != value.f32)
            Log("Health: %08X, team %d: %.0f, was %.0f", p, Team(ctx, base, p), value.f32, it->second);
        it->second = value.f32;
    }
}

void sotl::script::CheatTick(PPCContext& ctx, uint8_t* base, uint32_t player)
{
    static bool s_busy = false, s_god = false, s_squad = false, s_ammo = false, s_oneHit = false, s_chapters = false;
    if (s_busy)
        return;
    static const bool trace = std::getenv("SOTL_TRACE_HEALTH") != nullptr;
    if (trace)
    {
        s_busy = true;
        TraceHealth(ctx, base, player);
        s_busy = false;
    }
    const bool god = options::GodMode(), squad = options::SquadGod(), ammo = options::InfiniteAmmo(), oneHit = options::OneHitKills(),
               chapters = options::UnlockChapters();
    if (!(god || squad || ammo || oneHit || chapters || s_god || s_squad || s_ammo || s_oneHit))
        return;
    s_busy = true;
    const uint32_t pawn = Pointer(ctx, base, player, "Pawn");
    if (pawn)
    {
        if (god || s_god)
            SetFlag(ctx, base, player, "bGodMode", god);
        if (ammo || s_ammo)
            SetFlag(ctx, base, pawn, "m_consumesNoAmmunition", ammo);
        if (oneHit || s_oneHit)
            if (Property scale = Find(ctx, base, ClassOf(base, pawn), "DamageScaling"); scale.offset)
                PPC_STORE_U32(pawn + scale.offset, oneHit ? 0x447A0000 : 0x3F800000);   // 1000 : 1
        if (squad || s_squad)
        {
            int left = 500;
            for (uint32_t p = Pointer(ctx, base, Pointer(ctx, base, player, "WorldInfo"), "PawnList"); p && left--; p = Pointer(ctx, base, p, "NextPawn"))
                if (p != pawn && Team(ctx, base, p) == 0)
                {
                    const uint32_t mate = Pointer(ctx, base, p, "Controller");
                    static uint32_t s_seen[2];   // one line for each of the two, not one a frame
                    if (squad && mate && mate != s_seen[0] && mate != s_seen[1])
                    {
                        s_seen[1] = s_seen[0], s_seen[0] = mate;
                        Log("Cheat: squad member %08X protected", p);
                    }
                    SetFlag(ctx, base, mate, "bGodMode", squad);
                }
        }
        Said(god, s_god, "god mode");
        Said(squad, s_squad, "squad god mode");
        Said(ammo, s_ammo, "endless ammo");
        Said(oneHit, s_oneHit, "one-hit kills");
    }
    if (chapters)
        UnlockChapters(ctx, base, player);
    Said(chapters, s_chapters, "unlock chapters");
    s_busy = false;
}
#endif
