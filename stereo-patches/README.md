# Stereo patches

Patches over three submodules, applied by `CMakeLists.txt` when it configures (`apply_stereo_patch`). A submodule that
already has one is left alone; one it does not fit stops the configure with the reason. Each is made with `git diff` at
the commit this repository pins.

* `rt64_stereo_extras.patch` over `lib/rt64` (oneup03's rt64-3D, `DK64-3D`):
  * the stereo modes Cross-eye, Side by Side (Full) and Row Interlaced Reversed (`StereoMode::CrossEye`,
    `SideBySideFull`, `RowInterlacedReversed`, appended after `LeiaSR` so saved values keep their meaning);
  * 3D Gamma (`stereoGamma`, 100..200), applied in the compose shader with the ghost reduction;
  * Side by Side (Full): each eye is rendered at the shape of half the window and shown whole, with no 16:9 crop, and
    the UI is laid out at half the window's width (`RenderHookUILayout`, which the frontend reads to map the mouse);
  * the UI drawn once per eye: `RenderHookUIEye`. The left eye is drawn first, and reports through
    `SetRenderHookUIUsesDepth` whether any layer had depth; only then is the right eye drawn, into its own texture, and
    the compose shows one picture to each eye. Without depth both eyes show the one picture, as before.
* `RecompFrontend_stereo_extras.patch` over `lib/RecompFrontend` (oneup03's RecompFrontend3D, `DK64-3D`):
  * `Style::set_translate_z(z)`: an element's depth in stereo (an RmlUi `translateZ`). The UI renderer reads it from the
    element's transform and shifts the element's geometry sideways by `depth * scale` for the eye being drawn: toward the
    viewer (positive) the left eye sees it to the right, the right eye to the left. The scale is the separation
    fraction times 5, set by RT64;
  * the right eye's draw (`draw_hook_right_eye`): the frame the left draw updated, rendered again with the shift;
  * the mouse mapped back from the half it is in, for the halved layouts;
  * the 3D gamma carried to RT64 (`set_stereo_config`'s last argument, default 100 = off);
  * the stereo settings handed to RT64 on every screen update (`RT64Context::update_screen`), not only when the game
    sends a display list. Before the game starts (the launcher) no display list is sent, so without this the launcher
    was drawn in mono whatever the 3D mode;
  * a choice list wraps onto further lines (`Radio` is `flex-wrap: wrap`, held to the row's width in the config page): the
    3D mode list has eleven choices.

* `RecompFrontend_stereo_extras.patch` also adds the HUD Placement choice 16:10 (`HUDRatioMode::Clamp16x10`: the
  settings list, and RT64's manual HUD aspect of 16:10), for the 1920x1200 eyes of full-SbS glasses; the game's own HUD
  bounds (`recomp_get_ui_pillar`) take the same choice.
* `N64ModernRuntime_hud_16x10.patch` over `lib/N64ModernRuntime` (the Killklli fork): the `Clamp16x10` value of
  `HUDRatioMode`, appended after `Full` so saved values keep their meaning, and its name in the config file.

These are the Banjo-Kazooie port's patches (BanjoRecomp3D) moved onto this game's RT64 and RecompFrontend, which are
newer than Banjo's: three hunks needed merging by hand (the `stereoGamma` field, the per-eye aspect rule beside the
visible-span code, and the packed stereo word in `set_stereo_config`).

To change one: apply it, edit, and write it again with `git diff` in the submodule.

* `RecompFrontend_async_mod_discovery.patch` over `lib/RecompFrontend`, applied after the stereo one: the Find Mods tab fetches
  its mod list on a worker thread, half a second after the tab is built, instead of in the tab's constructor. Moving
  across the config tabs no longer waits for the network, and a tab passed in a moment never sends the request. The worker
  applies the list with the config context open and only if the panel still exists.

* `rt64_stereo_fallback_target.patch` over `lib/rt64`, applied after the extras: when a workload has no interpolation target
  (the first frames after a start, or a screen the game presents in a way RT64 cannot interpolate, such as the Nintendo
  logo), the right eye is drawn into the color image the workload drew last, so that eye is no longer left empty.

## N64ModernRuntime_save_states.patch

The runtime's save-state module (ultramodern/save_states.hpp and librecomp/save_states.hpp) and the clock, timer and
event hooks it needs, applied by CMakeLists.txt after N64ModernRuntime_hud_16x10.patch. The Graphics tab's Save States
option (src/game/save_states.cpp) uses it: F5 saves to the current slot, F7 loads it and F6 picks the next slot (1 to 9);
on a gamepad, both triggers save, both bumpers load, and Back with the D-pad right picks the next slot.

## RecompFrontend_save_state_hotkeys.patch

A Hotkeys section on the Controls tab (`GameInput::SAVE_STATE`, `LOAD_STATE`, `NEXT_STATE_SLOT`, listed apart from the
N64's, with their descriptions and defaults: F5, F7 and F6 on the keyboard, and on a controller both triggers, both
bumpers, and the left stick's click with the D-pad right). The two controller slots of an action are one two-button
combo; src/game/save_states.cpp reads them, with the three combo options of the Graphics tab (Together, or Hold First).

## rt64_rice_hash_live_matching.patch and RecompFrontend_game_file_extensions.patch

GLideN64 texture packs (`.htc`, `.hts`), applied by CMakeLists.txt after the launcher hover patch. The rt64 patch works out
each texture's Rice name as the game loads it and uses the pack's file for it when the pack's `rt64.json` has
`"autoPath": "rice"`. The RecompFrontend patch adds `recompui::register_mod_file_extension` and
`register_mod_scan_callback`, so the Mods menu installer copies `.htc` and `.hts` files in and calls the game before the
menu rescans. `src/game/gliden64_packs.cpp` is the game's side: it converts a pack, with prompts, into a Rice-named PNG pack
with an `rt64.json`.
