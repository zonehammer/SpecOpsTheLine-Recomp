// Spec Ops: The Line: the mouse turning the view 1:1, and the field of view.
//
// Each frame YPlayerController's native UpdateRotation (sub_82B733F0) makes this frame's turn from
// the stick, after its curve, ramp and pull towards enemies, as whole Unreal angles (65536 to a
// circle), and hands it to the script event YProcessViewRotation (float DeltaTime, rotator
// out_ViewRotation, rotator DeltaRot { pitch, yaw, roll }), its parameters at +128 of its stack.
// That puts it on the view within the limits of what the player is doing (ApplyViewLimits). The
// mouse goes in when it looks that event up (sotl_script.cpp), so cover, guns and the like still
// limit it, and nothing else touches it.
//
// The engine asks for the view's angle, in degrees across, with sub_8264C2C8, the script function
// PlayerController.GetFOVAngle, and makes the picture and what is worth drawing from the answer.
// SOTL_CAMERA_LOG=1 logs both.
//
// Ultrawide: the 16:9 picture is shown stretched to the wider shape, so the view sees that much
// more to the sides. sub_8286C700 (the new view, sotl_effects.cpp) gets the projection matrix and
// works out from it what is worth drawing.
//
// Markers over people and things are placed with a matrix the camera makes itself, sub_82BD90C8
// (YCamera.GetWorldViewProjection). It gets the same field of view as the picture. It stays 16:9:
// the HUD is narrowed into the middle 16:9 (FrNarrowHud in the Xenia patch), markers with it, and
// that puts them where the wider picture shows their target.
#include "game.h"
#if GAME_SOTL
#include "gpu/renderer.h"
#include "input.h"
#include "log.h"
#include "options.h"
#include "ppc_context.h"
#include "sotl_script.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>

using namespace sotl;

namespace
{
    using Clock = std::chrono::steady_clock;
    constexpr uint32_t kDeltaRot = 128 + 16;
    constexpr double kDeg = 3.14159265358979 / 180, kUnit = 65536.0 / 360;
    double s_fov = options::kGameCameraFov;   // what the game last asked for in play

    double s_zoomOut = 1;                     // how much wider we show it (1: as asked)

    float LoadF(uint8_t* base, uint32_t a)
    {
        uint32_t u = PPC_LOAD_U32(a);
        float f;
        std::memcpy(&f, &u, 4);
        return f;
    }
    bool LogOn()
    {
        static const bool on = std::getenv("SOTL_CAMERA_LOG") != nullptr;
        return on;
    }
    double Half(double degrees) { return std::tan(degrees * kDeg / 2); }

    // In play the camera looks from the player's own soldier; a story scene has a camera of its own.
    bool PlayView(PPCContext& ctx, uint8_t* base, uint32_t player)
    {
        const uint32_t type = script::ClassOf(base, player);
        const auto pawn = script::Find(ctx, base, type, "Pawn"), camera = script::Find(ctx, base, type, "PlayerCamera");
        const uint32_t p = pawn.offset ? PPC_LOAD_U32(player + pawn.offset) : 0;
        const uint32_t c = camera.offset ? PPC_LOAD_U32(player + camera.offset) : 0;
        if (!p || !c)
            return false;
        const auto target = script::Find(ctx, base, script::ClassOf(base, c), "ViewTarget");   // its first member is who
        return target.offset && PPC_LOAD_U32(c + target.offset) == p;
    }
}

// ctx is still UpdateRotation's.
void sotl::script::MouseTurn(PPCContext& ctx, uint8_t* base, uint32_t player)
{
    const uint32_t turn = ctx.r1.u32 + kDeltaRot;
    double dx = 0, dy = 0;
    if (!options::MouseAim() || !options::MouseNative() || !TakeLookDelta(dx, dy) || (!dx && !dy))
        return;
    const auto ignore = script::Find(ctx, base, script::ClassOf(base, player), "bIgnoreLookInput");
    if (ignore.offset && PPC_LOAD_U8(player + ignore.offset))
        return;
    // Sensitivity 100: 0.035 degrees per mouse count; less when zoomed in, so that the same
    // movement covers the same distance on the screen.
    const double zoom = std::min(1.0, Half(std::max(s_fov, 5.0)) / Half(options::kGameCameraFov));
    const double k = options::MouseSensitivity() / 100.0 * 0.035 * kUnit * zoom;
    static double s_restX = 0, s_restY = 0;   // parts of a unit, kept for the next frame
    const double right = dx * k + s_restX, up = dy * k * (options::MouseInvertY() ? 1 : -1) + s_restY;
    const int32_t yaw = int32_t(std::lround(right)), pitch = int32_t(std::lround(up));
    s_restX = right - yaw;
    s_restY = up - pitch;
    PPC_STORE_U32(turn, PPC_LOAD_U32(turn) + uint32_t(pitch));
    PPC_STORE_U32(turn + 4, PPC_LOAD_U32(turn + 4) + uint32_t(yaw));
    static std::atomic<bool> s_said{ false };
    if (!s_said.exchange(true))
        Log("Mouse: turns the view directly");
    if (LogOn())
        Log("Mouse: %+.0f %+.0f -> %+.3f %+.3f deg (view %.1f)", dx, dy, yaw / kUnit, pitch / kUnit, s_fov);
}

extern "C" void __imp__sub_8264C2C8(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_8264C2C8)
{
    const uint32_t player = ctx.r3.u32, from = uint32_t(ctx.lr);
    __imp__sub_8264C2C8(ctx, base);
    const double asked = ctx.f1.f64;
    PPCContext after = ctx;
    const bool play = PlayView(after, base, player);
    if (LogOn())
    {
        static Clock::time_point s_last{};
        static double s_asked = 0;
        static bool s_play = false;
        const auto rotation = script::Find(after, base, script::ClassOf(base, player), "Rotation");
        if (std::fabs(asked - s_asked) > 1 || play != s_play || Clock::now() - s_last > std::chrono::milliseconds(500))
        {
            s_asked = asked, s_play = play, s_last = Clock::now();
            Log("Camera: %s %.2f across (from %X), turn %.2f tilt %.2f", play ? "play" : "scene", asked, from,
                int32_t(PPC_LOAD_U32(player + rotation.offset + 4)) / kUnit, int32_t(PPC_LOAD_U32(player + rotation.offset)) / kUnit);
        }
    }
    // Ultrawide: not the title and the menus behind it, nor a film.
    static uint32_t s_type = 0;
    static bool s_menu = false;
    if (const uint32_t type = script::ClassOf(base, player); type != s_type)
        s_type = type, s_menu = script::NameOf(after, base, type).find("_Menu") != std::string::npos;
    if (!s_menu && !script::FilmShown(after, base))
        renderer::NoteGameplayView();
    renderer::NoteStoryScene(!play);
    s_zoomOut = 1;
    if (!play || asked < 5 || asked > 170)
        return;
    s_fov = asked;
    constexpr double kOwn = options::kGameCameraFov, kAiming = 60;
    const int fov = options::CameraFov(), aim = options::AimView();
    double k = fov == options::kGameCameraFov ? 1 : Half(fov) / Half(kOwn);
    k *= 1 + (aim / 100.0 - 1) * std::clamp((kOwn - asked) / (kOwn - kAiming), 0.0, 1.0);
    if (k != 1)
    {
        ctx.f1.f64 = float(std::min(2 / kDeg * std::atan(Half(asked) * k), 150.0));
        s_zoomOut = Half(ctx.f1.f64) / Half(asked);
    }
    static int s_shown = 0;
    if (LogOn() && int(ctx.f1.f64) != s_shown)
        Log("Camera: %.2f shown as %.2f", asked, double(s_shown = int(ctx.f1.f64)));
}

extern "C" void __imp__sub_82BD90C8(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_82BD90C8)
{
    const uint32_t matrix = ctx.r4.u32;
    __imp__sub_82BD90C8(ctx, base);
    if (s_zoomOut == 1)
        return;
    for (uint32_t row = matrix; row < matrix + 64; row += 16)
        for (uint32_t at = row; at < row + 8; at += 4)
        {
            const float f = float(LoadF(base, at) / s_zoomOut);
            uint32_t u;
            std::memcpy(&u, &f, 4);
            PPC_STORE_U32(at, u);
        }
    static bool s_said = false;
    if (!s_said)
        s_said = true, Log("Camera: markers follow the wider view (%.3f)", s_zoomOut);
}
#endif
