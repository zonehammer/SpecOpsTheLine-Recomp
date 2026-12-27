# Hand-over notes

Spec Ops: The Line, disc for USA and Europe (En, Fr, Es, It), title ID 54540843, media ID 5ECF6978, entry
829495C8, image base 0x82000000, 692 files. Template: Afro Samurai 0.2.0.

| Functions hooked | File | Why |
|---|---|---|
| sub_8263DE00 | sotl_dlc.cpp | reading the DLC's list: takes one extra word out of a version 4 list (in memory only) |
| sub_828A4828 | sotl_fps.cpp | the game's step: even steps near the wanted rate |
| sub_8252E4C8 | sotl_movies.cpp | "are there startup logos?" (ffIsIntroSplashAvailable) |
| sub_82580AB8, sub_8289AF80 | sotl_camera.cpp | mouse 1:1; field of view, aiming view, ultrawide cameras |
| sub_825C9BA8, sub_825E0A28, sub_825E4A30 | sotl_cheats.cpp | cheats for the one the camera follows; hits; start any chapter (tests) |
| sub_822903D0 and the filters listed in the file | sotl_effects.cpp | strength of glow, blurs, colours, camera shake |
| sub_82779D08 | sotl_words.cpp | neutral wording, in memory only |

The head of each file says how it works and where the values are. Prompts: prompts.cpp, sotl_prompt_icons.h.

Causes worth knowing
- The game goes by the clock (main loop sub_8291E168, update sub_8291E050), so any frame rate runs at the right speed;
  walking and turning were measured the same at 30, 60 and 120.
- V-Sync at half the frame rate would come from pictures shown on every second vblank (`kVblanksPerFrame`, options.cpp).
- The camera conductor is *(8300EBEC): +444 camera, +848 / +864 where and what it looks at, +884 field of view, +892 shakers.
- A character: +24 control, +740 health, +1040 / +1044 tilt and turn, +1504 focus.
- Script functions have a table: function, hash of the name, factory, name.
- Reconfiguring CMake puts the Xenia patch back: regenerate `patches/xenia-sotl.patch` after any edit there.
- After a new hook, rebuild `ci/stub_ppc` from the undefined `sub_` symbols (llvm-nm).

Launcher and F1 menu
- Pictures in `launcher/art` come from `tools/make_menu_art.py` and the project's artwork. The letters are the game's own,
  read from the player's disc by `launcher/gameart.h` (font in `Packages/<language>/w_main_world.xen`: 87 pixels, DXT3,
  not tiled, bytes swapped); without the disc, Arial narrowed. The percent sign is cut off in the game's font and
  is completed there. None of it is in the repository.

Test switches: `SOTL_AUTOPRESS` with `SOTL_AUTOPRESS_DELAY`, `SOTL_CHAPTER=n` (0 to 11: which chapter a chosen level starts),
`SOTL_DUMP_FRAMES`, `SOTL_MOVE_LOG=1`, `SOTL_CAMERA_LOG=1`, `SOTL_EFFECTS_LOG=1`, `SOTL_NO_TEXT_PATCH=1`.

Not checked: whole chapters, bosses, fights above 60 FPS, camera shake at 0, sound by ear, long sessions, a real
ultrawide monitor, handhelds, Linux, clang-cl. One start in over two hundred hung once, without a cause found. On the main menu the
game's "Save Folder" prompt does nothing: saves always go to `game/hdd`.

## The GAC Pack

- Its list (`SOTLRDLCGACPACK01_data.bin`) is version 4, with one word more in its head than the disc's program expects,
  which read "0 entries". `sotl_dlc.cpp` closes the gap. `SOTL_NO_DLC_FIX=1` turns that off.
- The two Case files go back to the title screen. The disc's program looks for `w_dlc_chap01_fetm.xen` and
  `w_dlc_riot01_fetm.xen` in `d:\Packages`. Giving it the installed files was tried: loading stops in sub_82912048,
  because they hold classes the program doesn't have (chapter 5FB93691, D4326D90, EB76335D; Riot Control 71AEC420,
  247AEE0E, 2CCEBFD4, C7361B4C, B97BE7C0, DDB056FE, D4326D90) and newer versions of 54CC3BA6 and 867BD7AC. The online
  leaderboards' file stops it in the same place. They start in the game with Title Update #1 (next section).
- "Videos at 30 FPS" counts only films that fill the screen (`VideoFillsScreen` in `fs.cpp`): the menu's backdrop and
  the screens in the levels are films too, and stay open.
- 360 FPS runs at about 470 in the menu (a 240 Hz monitor); the game's speed goes by the clock. The other rates hold.

## The title update build

`tools/build.py --title-update [FILE]` (CMake `SOTL_TU1`, define `GAME_SOTL_TU1`) builds the disc's program with Title Update
#1 (media ID 5ECF6978) into `build-tu1`, from `config/SOTL_TU1_*.toml` and `generated/ppc_tu1`. `tools/title_update.py` takes
`default.xexp` out of the player's package and checks it; XenonRecomp applies it and writes
`game/title_update/default_tu1.xex`, which this build loads. Saves and DLC are in `game/hdd_tu1`, copied from `game/hdd` at
the first start.

- The updated program is 0x1220000 bytes, entry 82971500. 35,774 of the disc's 38,055 functions have the same code at another
  address. Everybody's function table has one entry fewer before "what they carry" (slot 384 is 380); the other places the
  hooks use inside objects are the same.
- Hooks are written with the disc's addresses. `runtime/src/game.h` renames the functions, and `SOTL_ADDR(disc, tu1)` gives
  the data. **A new hook needs its line there**, or in this build it replaces an unrelated function.
- sub_825E0A28 (hits) became the longer sub_826043E0, found through the same place in the function tables. The list fix
  (sub_8263DE00) isn't needed: the updated program reads version 4.
- The launcher's Add button gives a title update to Setup (`--update <folder> --repo <name> --extra <file>`), which builds
  it. Setup, its `--play` and later updates use `build-tu1` once `game/title_update/default.xexp` is there.
- The GitHub builds compile only the disc version; build this one by hand after changing a hook.
