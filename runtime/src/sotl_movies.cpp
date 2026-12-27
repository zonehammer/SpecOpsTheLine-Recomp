// Spec Ops: The Line: films.
//
// 1. The Edge (SP_Gorge01_P) opened from the chapter list stayed black for ever. Its opening film
//    (03a_transition) is asked for about 0.2 s before the engine takes the loading film away, and
//    PlayMovie drops a request while another film plays. The level then waits for the end of a film
//    that never started. A dropped request from the levels' film action (YSeqAct_FullscreenMoviePlayer)
//    is kept and made again once the player is free. SOTL_NO_MOVIE_RETRY turns this off,
//    SOTL_TRACE_MOVIES logs every start and stop.
// 2. The legal text and the makers' logos at the start (about 25 seconds).
//
// The engine plays them in sub_823AA248 unless its command line says "nostartupmovies". With
// skip_intro they are left out the same way; the game loads behind a black screen meanwhile.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "options.h"

#include "ppc_context.h"
#include "sotl_script.h"

#include <cstdlib>
#include <string>

extern "C" void __imp__sub_823AA248(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_823AA248)
{
    if (sotl::options::SkipIntro() && !std::getenv("SOTL_NO_SKIP_INTRO"))
    {
        sotl::Log("Skip intro: no legal text and logos");
        return;
    }
    __imp__sub_823AA248(ctx, base);
}

extern "C" void __imp__sub_823A9530(PPCContext& ctx, uint8_t* base);
extern "C" void __imp__sub_823A9BF8(PPCContext& ctx, uint8_t* base);

namespace
{
    const bool s_trace = std::getenv("SOTL_TRACE_MOVIES") != nullptr;

    std::string Wide(uint8_t* base, uint32_t at)
    {
        std::string r;
        for (int i = 0; at && i < 80; i++)
        {
            uint16_t c = PPC_LOAD_U16(at + i * 2);
            if (!c)
                break;
            r += char(c);
        }
        return r;
    }

    // The movie on screen, by the object's own name string (+28); empty when none was played yet.
    std::string Current(uint8_t* base, uint32_t movie) { return PPC_LOAD_U32(movie + 32) ? Wide(base, PPC_LOAD_U32(movie + 28)) : ""; }
}

// Whether the player can take a new film: the engine's "movie finished" event, asked without waiting.
static bool PlayerFree(PPCContext& ctx, uint8_t* base, uint32_t movie)
{
    PPCContext saved = ctx;
    ctx.r3.u64 = PPC_LOAD_U32(movie + 8);
    ctx.r4.u64 = 0;
    PPC_CALL_INDIRECT_FUNC(PPC_LOAD_U32(PPC_LOAD_U32(ctx.r3.u32) + 20));
    bool isFree = ctx.r3.u32 != 0;
    ctx = saved;
    return isFree;
}

bool sotl::script::FilmShown(PPCContext& ctx, uint8_t* base)
{
    const uint32_t movie = PPC_LOAD_U32(0x8369B488);   // GFullScreenMovie
    return movie && !PlayerFree(ctx, base, movie);
}

// The film request that was dropped (game thread only).
static struct { bool set; uint32_t movie, mode, name, arg6, arg7, arg8; } s_dropped;

// PlayMovie(object, mode, name, first frame, start, end): answers nothing when another film still plays.
PPC_FUNC(sub_823A9530)
{
    if (s_trace)
        sotl::Log("Movie: play \"%s\", mode %08X, last one \"%s\"", Wide(base, ctx.r5.u32).c_str(), ctx.r4.u32, Current(base, ctx.r3.u32).c_str());
    s_dropped.set = !PlayerFree(ctx, base, ctx.r3.u32);
    if (s_dropped.set)
        s_dropped = { true, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32, ctx.r8.u32 };
    __imp__sub_823A9530(ctx, base);
}

// YSeqAct_FullscreenMoviePlayer, every frame until its film (name at +244) is over.
extern "C" void __imp__sub_82C6F3C0(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_82C6F3C0)
{
    static const bool off = std::getenv("SOTL_NO_MOVIE_RETRY") != nullptr;
    if (s_dropped.set && !off && s_dropped.name == PPC_LOAD_U32(ctx.r3.u32 + 244) &&
        !PPC_LOAD_U32(s_dropped.movie + 232) && PlayerFree(ctx, base, s_dropped.movie))
    {
        PPCContext saved = ctx;
        auto d = s_dropped;
        sotl::Log("Movie: \"%s\" was asked for while another film played; playing it now", Wide(base, d.name).c_str());
        ctx.r3.u64 = d.movie;
        ctx.r4.u64 = d.mode;
        ctx.r5.u64 = d.name;
        ctx.r6.u64 = d.arg6;
        ctx.r7.s64 = int32_t(d.arg7);
        ctx.r8.s64 = int32_t(d.arg8);
        sub_823A9530(ctx, base);
        ctx = saved;
    }
    __imp__sub_82C6F3C0(ctx, base);
}

// StopMovie(object, seconds it must have been shown, wait for its end, stop now)
PPC_FUNC(sub_823A9BF8)
{
    if (s_trace)
        sotl::Log("Movie: stop \"%s\", after %.2f s, %u, %u", Current(base, ctx.r3.u32).c_str(), ctx.f1.f64, ctx.r5.u32, ctx.r6.u32);
    __imp__sub_823A9BF8(ctx, base);
}
#endif
