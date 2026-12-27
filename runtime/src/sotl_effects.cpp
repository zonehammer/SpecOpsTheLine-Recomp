// Spec Ops: The Line: how strong the picture's effects are.
//
// Each level, area and moment has its PostProcessSettings. The engine blends them into the player's
// CurrentPPInfo.LastSettings, and sub_826496A8 (ULocalPlayer::CalcSceneView) hands those to the new
// view (sub_8286C700). The view keeps only their address and the effects read them when the frame is
// set up, so it gets a copy of ours with the strengths laid over.
// SOTL_EFFECTS_LOG=1 logs what the view got.
//
// Hits, explosions, firing, sandstorms and running shake the camera with camera animations, all of
// them added to the view { place, rotation, angle } by sub_824D4640 (ACamera::ApplyCameraModifiers).
#include "game.h"
#if GAME_SOTL
#include "gpu/renderer.h"
#include "log.h"
#include "memory.h"
#include "options.h"
#include "ppc_context.h"
#include "sotl_script.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace sotl;

namespace
{
    constexpr int kSettings = 84;   // where the settings are among the arguments on the stack
    constexpr int kProjection = 148;
    uint32_t s_player = 0;
    bool LogOn()
    {
        static const bool on = std::getenv("SOTL_EFFECTS_LOG") != nullptr;
        return on;
    }
    float LoadF(uint8_t* base, uint32_t a)
    {
        uint32_t u = PPC_LOAD_U32(a);
        float f;
        std::memcpy(&f, &u, 4);
        return f;
    }
}

extern "C" void __imp__sub_826496A8(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_826496A8)
{
    s_player = ctx.r3.u32;
    __imp__sub_826496A8(ctx, base);
    s_player = 0;
}

namespace
{
    void StoreF(uint8_t* base, uint32_t a, float f)
    {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        PPC_STORE_U32(a, u);
    }
}

extern "C" void __imp__sub_8286C700(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_8286C700)
{
    // Ultrawide (sotl_camera.cpp): the projection's x is the first number of each of its rows.
    if (const float wide = renderer::PictureWide(); s_player && wide > 1.01f)
        if (const uint32_t projection = PPC_LOAD_U32(ctx.r1.u32 + kProjection))
            for (int i = 0; i < 64; i += 16)
                StoreF(base, projection + i, LoadF(base, projection + i) / wide);
    PPCContext c = ctx;
    const auto info = s_player ? script::Find(c, base, script::ClassOf(base, s_player), "CurrentPPInfo") : script::Property{};
    const auto last = info.offset ? script::Find(c, base, info.extra, "LastSettings") : script::Property{};
    if (!info.offset || PPC_LOAD_U32(ctx.r1.u32 + kSettings) != s_player + info.offset + last.offset)
        return __imp__sub_8286C700(ctx, base);
    // The last few frames' copies stay as they are: a picture may still be made from them.
    static constexpr uint32_t kCopies = 16, kRoom = 0x400;
    static uint32_t s_copies = 0, s_next = 0;
    const uint32_t size = PPC_LOAD_U32(last.extra + 0x48);
    if (!s_copies)
        s_copies = SystemAlloc(kCopies * kRoom);
    if (!s_copies || size > kRoom)
        return __imp__sub_8286C700(ctx, base);
    const uint32_t at = s_copies + s_next++ % kCopies * kRoom;
    std::memcpy(base + at, base + s_player + info.offset + last.offset, size);
    PPC_STORE_U32(ctx.r1.u32 + kSettings, at);
    auto field = [&](const char* name) { return at + script::Find(c, base, last.extra, name).offset; };

    auto mix = [&](uint32_t a, int percent, float none) {   // none: without the effect
        const float v = LoadF(base, a);
        StoreF(base, a, none + (v - none) * percent / 100.0f);
    };
    mix(field("Bloom_Scale"), options::Bloom(), 0);
    mix(field("DOF_MaxNearBlurAmount"), options::DofStrength(), 0);
    mix(field("DOF_MaxFarBlurAmount"), options::DofStrength(), 0);
    mix(field("MotionBlur_Amount"), options::MotionStrength(), 0);
    for (int i = 0; i < 12; i += 4)
    {
        mix(field("Scene_HighLights") + i, options::ColourStrength(), 1);
        mix(field("Scene_MidTones") + i, options::ColourStrength(), 1);
        mix(field("Scene_Shadows") + i, options::ColourStrength(), 0);
    }
    mix(field("Scene_Desaturation"), options::ColourStrength(), 0);
    if (LogOn())
    {
        static std::string s_said;
        std::string s;
        for (const char* f : { "Bloom_Scale", "DOF_MaxNearBlurAmount", "DOF_MaxFarBlurAmount", "MotionBlur_Amount", "MotionBlur_MaxVelocity", "Scene_Desaturation" })
        {
            char t[64];
            std::snprintf(t, sizeof t, " %s %.1f", f, LoadF(base, field(f)));
            s += t;
        }
        for (const char* f : { "Scene_HighLights", "Scene_MidTones", "Scene_Shadows" })
        {
            char t[64];
            std::snprintf(t, sizeof t, " %s %.2f/%.2f/%.2f", f + 6, LoadF(base, field(f)), LoadF(base, field(f) + 4), LoadF(base, field(f) + 8));
            s += t;
        }
        if (s != s_said)
            Log("Effects:%s", (s_said = s).c_str());
    }
    __imp__sub_8286C700(ctx, base);
}

// r3 = camera, f1 = seconds, r5 = the view.
extern "C" void __imp__sub_824D4640(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_824D4640)
{
    const uint32_t view = ctx.r5.u32;
    float place[3], angle = LoadF(base, view + 24);
    int32_t turn[3];
    for (int i = 0; i < 3; i++)
    {
        place[i] = LoadF(base, view + i * 4);
        turn[i] = int32_t(PPC_LOAD_U32(view + 12 + i * 4));
    }
    __imp__sub_824D4640(ctx, base);
    const float share = options::ShakeStrength() / 100.0f;
    if (LogOn())
    {
        static float s_most = 0;
        float most = 0;
        for (int i = 0; i < 3; i++)
            most = std::max(most, std::fabs(int16_t(PPC_LOAD_U32(view + 12 + i * 4) - turn[i]) * 360 / 65536.0f));
        if (most > s_most * 1.1f)
            Log("Effects: the camera shakes by up to %.2f degrees, shown at %d%%", s_most = most, options::ShakeStrength());
    }
    if (share == 1)
        return;
    for (int i = 0; i < 3; i++)
    {
        StoreF(base, view + i * 4, place[i] + (LoadF(base, view + i * 4) - place[i]) * share);
        const int32_t by = int16_t(PPC_LOAD_U32(view + 12 + i * 4) - turn[i]);   // the short way round
        PPC_STORE_U32(view + 12 + i * 4, uint32_t(turn[i] + int32_t(std::lround(by * share))));
    }
    StoreF(base, view + 24, angle + (LoadF(base, view + 24) - angle) * share);
}
#endif
