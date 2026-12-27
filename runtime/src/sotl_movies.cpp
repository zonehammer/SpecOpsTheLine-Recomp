// Spec Ops: The Line: the legal text and the makers' logos at the start (about 25 seconds).
//
// The engine plays them in sub_823AA248 unless its command line says "nostartupmovies". With
// skip_intro they are left out the same way; the game loads behind a black screen meanwhile.
#include "game.h"
#if GAME_SOTL
#include "log.h"
#include "options.h"

#include "ppc_context.h"

#include <cstdlib>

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
#endif
