# Hand-over notes

Spec Ops: The Line, European disc (En, De, It), title ID 54540843, media ID 26721823, image base 0x82000000, Unreal
Engine 3. Runtime, launcher and tools come from Dead to Rights: Retribution 0.2.0, by way of Afro Samurai 0.2.0.

| Functions hooked | File | Why |
|---|---|---|
| sub_8232D6B0 | sotl_script.cpp | FindFunctionChecked: every event the engine sends to scripts and levels. Title screen fix, cheats, mouse aim, test commands |
| sub_823AA248 | sotl_movies.cpp | startup logos |
| sub_823A9530, sub_823A9BF8, sub_82C6F3C0 | sotl_movies.cpp | PlayMovie, StopMovie and the levels' film step: a film asked for while another plays is played after it |
| sub_8264C2C8 | sotl_camera.cpp | GetFOVAngle: field of view, view while aiming, ultrawide |
| sub_82BD90C8 | sotl_camera.cpp | the matrix the markers go by (it builds its own from the game's angle) |
| sub_826496A8, sub_8286C700 | sotl_effects.cpp | CalcSceneView and the new view: effect strengths, wider picture |
| sub_824D4640 | sotl_effects.cpp | camera shake |

The head of each file says how it works and where the values are. The button prompts need no hook: prompts.cpp and
sotl_prompt_icons.h draw them into the game's own textures as they load.

Causes worth knowing
- **Title screen without "Press Start"**, about every second start: the title level opens in two rounds and loads faster than
  its own four second fade (sotl_script.cpp).
- **The Edge stayed black from the chapter list**: its film is asked for before the loading film ends, and was dropped.
- Text and settings are in `SRGame\CookedXenon\Coalesced_*.bin`. The game knows the files' sizes, so a changed copy must be
  exactly as long (sotl_words.cpp).
- One-hit kills raise the damage done. Lowering the enemies' health made the epilogue's soldiers attack.
- The game's angle is 70 degrees in play, 60 aiming, 65 in story scenes.
- Ultrawide: the HUD is narrowed as its draws go by (`FrNarrowHud` in the Xenia patch, by vertex shader and matrix). Pieces
  that touch a side of the picture are left alone. Films, the title and loading pictures are shown 16:9.
- Reconfiguring CMake puts the Xenia patch back: regenerate `patches/xenia-sotl.patch` after any edit there.
- After a new hook, add it to `ci/stub_ppc` (configure a second build folder with `-DSOTL_CI_STUB=ON` to check).

Unreal's objects: name +0x2C, outer +0x28, class +0x34. Class or struct: parent +0x3C, first field +0x44. Field: next +0x40,
place in the object +0x58, a boolean's mask +0x78. ProcessEvent is at +252 of the function table. `sotl_script.h` finds
fields by name, so few places are written down.

Launcher and F1 menu
- Pictures in `launcher/art` come from `tools/make_menu_art.py` and the project's artwork; nothing is from the game.
- `launcher/gameart.h` draws the letters at run time with Bahnschrift, which Windows has. No font is shipped. Without it:
  Arial, narrowed.
- The same look is written twice: `launcher/menu_ui.h` (GDI+) and `runtime/src/gpu/xenia_bridge.cpp` (ImGui).

Tests: `SOTL_AUTOPRESS` with `SOTL_AUTOPRESS_DELAY`; `SOTL_COMMANDS="12:open TheLine_P?mission=SP_Desert01_p?GAME=SRAssets.YGameInfo_SP_Content"`
gives the game a console command after so many seconds (that one opens a level); `SOTL_TEST_VOLUME=5` plays quietly (percent);
`SOTL_DUMP_FRAMES`, `SOTL_CAMERA_LOG=1`, `SOTL_EFFECTS_LOG=1`, `SOTL_TRACE_MOVIES=1`, `SOTL_TRACE_SCRIPT=<name>`.
Fixes that can be turned off: `SOTL_NO_TITLE_FIX=1`, `SOTL_NO_MOVIE_RETRY=1`, `SOTL_NO_DATA_PATCH=1`.

Button pictures follow the device in use; with both in use at once the one that has the lead keeps it until it has rested for half a
second (`NoteDevice` in `input.cpp`; test step `DEVICE:0`, `1` or `2` for both).

Played by the user: the opening into chapter 4 in one session of 54 minutes; Resume Game goes on from there.

Not checked: chapters 4 to 15 from start to finish, 32:9 and a real ultrawide monitor, markers over enemies (their place is
calculated, one came up in a test at 16:9 only), squad god mode saving somebody, DLC, multiplayer, sound by ear, handhelds, Linux.

## After 0.1.0: the second long session

- **Crash after 84 minutes.** Unreal keeps every level and sound file open, and the C runtime allows 512 at once. `fs.cpp` raises it to 8192. `SOTL_FILE_LIMIT=512 SOTL_HOLD_FILES=485` brings the crash back. A file that is there but can't be opened is logged.
- **Scrambled squares on floors and walls until a reload.** Unreal tidies its texture memory with draws that write to memory (memexport). With shaders compiled in the background, such a draw was left out if its shader wasn't ready, and nothing made up for it. The submission now waits for its shaders when it holds one (`sotl_wait_for_pipelines`, Xenia patch). `SOTL_NO_EXPORT_WAIT=1` is the old way. The console command `TEXTUREDEFRAG` tidies at once. Dropping every such draw gave the same kind of squares as in the user's pictures.
- **Red glow in SP_DollsHouse (burning street): not settled.** Visibility questions are answered "all of it" (1000 samples), so flares may shine through things. F1, Effects, "Test: hide flares behind things" measures them instead (`SOTL_REAL_OCCLUSION=1` from the start). It isn't saved. The pictured flare was not reached in a test. Walker's red arms are there with it on and off.
- **Grid of dots round sparks and flames at 1440p and 4K** (fire room, SP_Bridge_03_FireRoom). The glow's shrink and blur passes sample two guest pixels apart and count on the filter for what lies between; with resolution scaling it covers less. Those 15 shaders now take scale x scale samples for each one (`SotlWideSamples` in `dxbc_shader_translator_fetch.cc`). `SOTL_OLD_GLOW=1` is the old way. 720p is unchanged.
- **Flashing fire in the same room: not settled.** The glow is not the reason: flicker standing still is about the same with the old and the new one. Walking on, big sheets of flame appear in one picture and fade in about 0.15 s. That is the same at 30 and 120 FPS, at 720p and 1440p, and with measured visibility, so it may be the game's own; there is no original to compare with. At the cut before the room, one dark picture shows inside the white flash of the flare; not looked into.
- Recording a moment: `SOTL_DUMP_FROM=<seconds>` starts the pictures late, `SOTL_DUMP_SMALL=<n>` keeps every n-th pixel, `SOTL_DUMP_INTERVAL` is in milliseconds.
- The user played the whole game through (confirmed 31 December 2026).
