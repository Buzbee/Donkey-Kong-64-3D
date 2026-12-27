#include <cstdint>
#include <cstring>
#include <cstdio>
#include <string>
#include <atomic>
#include <thread>
#include <chrono>
#include <algorithm>
#include <cmath>

#include "recomp.h"
#include "librecomp/overlays.hpp"
#include "librecomp/addresses.hpp"
#include "donk_config.h"
#include "recompinput/recompinput.h"
#include "recompui/recompui.h"
#include "recompui/renderer.h"
#include "donk_sound.h"
#include "donk_draw.h"
#include "librecomp/helpers.hpp"
#include "librecomp/config.hpp"
#include <filesystem>
#include "../patches/input.h"
#include "../patches/graphics.h"
#include "../patches/sound.h"
#include "../patches/options.h"
#include "ultramodern/ultramodern.hpp"
#include "ultramodern/config.hpp"
#include "../lib/N64ModernRuntime/thirdparty/xxHash/xxh3.h"

extern "C" void recomp_update_inputs(uint8_t* rdram, recomp_context* ctx) {
    recompinput::poll_inputs();
}

extern "C" void recomp_puts(uint8_t* rdram, recomp_context* ctx) {
    PTR(char) cur_str = _arg<0, PTR(char)>(rdram, ctx);
    u32 length = _arg<1, u32>(rdram, ctx);

    for (u32 i = 0; i < length; i++) {
        fputc(MEM_B(i, (gpr)cur_str), stdout);
    }
}

extern "C" void recomp_exit(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::quit();
}

extern "C" void recomp_error(uint8_t* rdram, recomp_context* ctx) {
    std::string str{};
    PTR(u8) str_ptr = _arg<0, PTR(u8)>(rdram, ctx);

    for (size_t i = 0; MEM_B(str_ptr, i) != '\x00'; i++) {
        str += (char)MEM_B(str_ptr, i);
    }

    recompui::message_box(str.c_str());
    assert(false);
    ultramodern::error_handling::quick_exit(__FILE__, __LINE__, __FUNCTION__);
}

extern "C" void recomp_get_gyro_deltas(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    // TODO: use controller number
    recompinput::get_gyro_deltas(0, x_out, y_out);
}

extern "C" void recomp_get_mouse_deltas(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    recompinput::get_mouse_deltas(x_out, y_out);
}

extern "C" void recomp_powf(uint8_t* rdram, recomp_context* ctx) {
    float a = _arg<0, float>(rdram, ctx);
    float b = ctx->f14.fl; //_arg<1, float>(rdram, ctx);

    _return(ctx, std::pow(a, b));
}

extern "C" void recomp_get_target_framerate(uint8_t* rdram, recomp_context* ctx) {
    int frame_divisor = _arg<0, u32>(rdram, ctx);

    _return(ctx, ultramodern::get_target_framerate(60 / frame_divisor));
}

extern "C" void recomp_get_window_resolution(uint8_t* rdram, recomp_context* ctx) {
    int width, height;
    recompui::get_window_size(width, height);

    gpr width_out = _arg<0, PTR(u32)>(rdram, ctx);
    gpr height_out = _arg<1, PTR(u32)>(rdram, ctx);

    MEM_W(0, width_out) = (u32)width;
    MEM_W(0, height_out) = (u32)height;
}

// With stereoscopic 3D, RT64 draws each eye at its own shape: half the window's width with SbS (Full), at most 16:9
// with the other modes. The game's widescreen code (the aspect ratio and the HUD's bounds) has to lay out for that
// shape, not the whole window's, or pieces anchored to a side land outside what the eye shows.
static void get_eye_window_size(int &width, int &height) {
    recompui::get_window_size(width, height);
    if (width <= 0 || height <= 0) {
        return;
    }
    switch (dk64::get_stereo_mode()) {
        case dk64::StereoMode::Off:
            break;
        case dk64::StereoMode::SideBySideFull:
            width /= 2;
            break;
        default:
            width = std::min(width, (height * 16) / 9);
            break;
    }
}

extern "C" void recomp_get_target_aspect_ratio(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::renderer::GraphicsConfig graphics_config = ultramodern::renderer::get_graphics_config();
    float original = _arg<0, float>(rdram, ctx);
    int width, height;
    get_eye_window_size(width, height);

    switch (graphics_config.ar_option) {
        case ultramodern::renderer::AspectRatio::Original:
        default:
            _return(ctx, original);
            return;
        case ultramodern::renderer::AspectRatio::Expand:
            _return(ctx, std::max(static_cast<float>(width) / height, original));
            return;
    }
}

extern "C" void recomp_get_bgm_volume(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, dk64::get_bgm_volume() / 2.5f);
}

extern "C" void recomp_get_sfx_volume(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, dk64::get_sfx_volume() / 2.5f);
}

extern "C" void recomp_get_draw_distance(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, dk64::get_draw_distance() * 50.0f);
}

// The 3DS build's Models row; the desktop keeps the full models.
extern "C" void recomp_get_low_models(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, (s32)0);
}

// The 3DS build's Language row (its translations are built in); the
// desktop loads them as mods.
extern "C" void recomp_get_language(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, (s32)0);
}

// DK64-side stereo_runtime_tick pushes a single classification bool per frame:
// 1 = scene should use reduced convergence (menu / cutscene / minigame),
// 0 = full user-configured convergence. The host applies the scale in
// apply_pending_stereo_config().
extern "C" void recomp_stereo_set_low_convergence_scene(uint8_t* rdram, recomp_context* ctx) {
    const s32 active = _arg<0, s32>(rdram, ctx);
    recompui::renderer::set_stereo_runtime_low_convergence(active != 0);
}

// 1 while the first-person camera is live and the aiming reticle is on screen.
// The renderer only looks for the reticle while this is set.
extern "C" void recomp_stereo_set_first_person(uint8_t* rdram, recomp_context* ctx) {
    const s32 active = _arg<0, s32>(rdram, ctx);
    recompui::renderer::set_stereo_runtime_first_person(active != 0);
}

// The 3DS renders on its GPU and fills the framebuffer on request for the
// fairy camera; RT64 keeps RDRAM's framebuffers up to date itself.
extern "C" void recomp_fb_readback(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

// Mods are built into the patches only where there is no mod loader (the
// 3DS); here they are mods.
extern "C" void recomp_get_builtin_mods(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, 0u);
}

// Particle bursts are thinned only on the 3DS (patches/particles_3ds.c);
// here every particle is drawn.
extern "C" void recomp_get_particle_divisor(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, 1);
}

// The game's chunk cull against the frustum widened to the screen is the
// 3DS build's (patches_main.c, DK64_3DS); here every chunk in front of the
// camera is drawn.
extern "C" void recomp_get_chunk_cull(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, 0);
}

// The HUD on the touch screen is the 3DS build's (patches/hud_3ds.c); here
// it stays where the game draws it.
extern "C" void recomp_get_hud_on_bottom(uint8_t* rdram, recomp_context* ctx) {
    _return<s32>(ctx, 0);
}

// The 3DS build's Tag Anywhere buttons follow the adventure
// (patches/builtin_mods.c); here the mods are mods.
extern "C" void recomp_set_in_adventure(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

// The 3DS build's D-pad is the stick in the arcade games
// (patches/builtin_mods.c); here the controller is mapped by the player.
extern "C" void recomp_set_arcade_game(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

// The 3DS's touch screen takes the main menu's leaves as the picture behind
// its HUD (patches/hud_3ds.c); RT64 has no touch screen.
extern "C" void recomp_set_hud_leaves(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

// The 3DS renderer finds the bonus games' crosshair by its texture and
// pauses the match for the race arrows (patches/aim_3ds.c); RT64 does not.
extern "C" void recomp_stereo_set_aim_textures(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

// The 3DS renderer's low convergence in the bonus barrel games
// (patches/stereo_runtime.c); the desktop has its own low-convergence scenes.
extern "C" void recomp_stereo_set_scene_convergence(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram; (void)ctx;
}

extern "C" void recomp_get_story_skip(uint8_t* rdram, recomp_context* ctx) {
    switch (dk64::get_story_skip()) {
        case dk64::StorySkipMode::Off:
            _return(ctx, 0);
            return;
        case dk64::StorySkipMode::IntroStory:
            _return(ctx, 1);
            return;
        case dk64::StorySkipMode::VanillaOn:
            _return(ctx, 2);
            return;
    }
}

extern "C" void recomp_get_camera_type(uint8_t* rdram, recomp_context* ctx) {
    switch (dk64::get_camera_type()) {
        case dk64::CameraTypeMode::Free:
            _return(ctx, 0);
            return;
        case dk64::CameraTypeMode::Follow:
            _return(ctx, 1);
            return;
        case dk64::CameraTypeMode::BetterFree:
            _return(ctx, 2);
            return;
        case dk64::CameraTypeMode::Analog:
            _return(ctx, 3);
            return;
    }
}

extern "C" void recomp_get_cannon_wall_marker(uint8_t* rdram, recomp_context* ctx) {
    (void)rdram;
    _return(ctx, dk64::get_cannon_wall_marker() == dk64::CannonWallMarkerMode::On ? 1 : 0);
}

extern "C" void recomp_get_lightning_frequency(uint8_t* rdram, recomp_context* ctx) {
    switch (dk64::get_lightning_flash()) {
        case dk64::LightningFlashMode::Off:
            _return(ctx, 0);
            return;
        case dk64::LightningFlashMode::Reduced:
            _return(ctx, 10);
            return;
        case dk64::LightningFlashMode::Vanilla:
            _return(ctx, 1);
            return;
    }
}

extern "C" void recomp_get_cutscene_bordering(uint8_t* rdram, recomp_context* ctx) {
    switch (dk64::get_cutscene_borders()) {
        case dk64::CutsceneBordersMode::Off:
            _return(ctx, 0);
            return;
        case dk64::CutsceneBordersMode::On:
            _return(ctx, 40);
            return;
    }
}

extern "C" void recomp_get_mp_enabled(uint8_t* rdram, recomp_context* ctx) {
    switch (dk64::get_multiplayer_enabled()) {
        case dk64::MultiplayerEnabled::Off:
            _return(ctx, 0);
            return;
        case dk64::MultiplayerEnabled::On:
            _return(ctx, 1);
            return;
    }
}

extern "C" void recomp_get_ui_bounds(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::renderer::GraphicsConfig graphics_config = ultramodern::renderer::get_graphics_config();
    int width, height;
    get_eye_window_size(width, height);
    switch (graphics_config.ar_option) {
        case ultramodern::renderer::AspectRatio::Original:
        default:
            width = 320;
            break;
        case ultramodern::renderer::AspectRatio::Expand:
            width = (width * 240) / height;
            if (width < 320) {
                width = 320;
            }
            break;
    }
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);
    *x_out = width;
    *y_out = 240;
    return;
}

extern "C" void recomp_get_ui_pillar(uint8_t* rdram, recomp_context* ctx) {
    ultramodern::renderer::GraphicsConfig graphics_config = ultramodern::renderer::get_graphics_config();
    int width, height, delta;
    get_eye_window_size(width, height);
    switch (graphics_config.ar_option) {
        case ultramodern::renderer::AspectRatio::Original:
        default:
            width = 320;
            break;
        case ultramodern::renderer::AspectRatio::Expand:
            width = (width * 240) / height;
            if (width < 320) {
                width = 320;
            }
            break;
    }
    delta = 0;
    switch (graphics_config.hr_option) {
        default:
        case ultramodern::renderer::HUDRatioMode::Original:
            delta = (width - 320) / 2;
            break;
        case ultramodern::renderer::HUDRatioMode::Clamp16x9:
            delta = (width - 426) / 2;
            break;
        case ultramodern::renderer::HUDRatioMode::Clamp16x10:
            delta = (width - 384) / 2;
            break;
        case ultramodern::renderer::HUDRatioMode::Full:
            delta = 0;
            break;
    }
    if (delta < 0) {
        delta = 0;
    }
    _return(ctx, delta);
    return;
}

extern "C" void recomp_get_analog_cam_sensitivity(uint8_t* rdram, recomp_context* ctx) {
    _return<uint32_t>(ctx, dk64::get_analog_cam_sensitivity());
}


extern "C" void recomp_time_us(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, static_cast<u32>(std::chrono::duration_cast<std::chrono::microseconds>(ultramodern::time_since_start()).count()));
}

extern "C" void recomp_load_overlays(uint8_t * rdram, recomp_context * ctx) {
    u32 rom = _arg<0, u32>(rdram, ctx);
    PTR(void) ram = _arg<1, PTR(void)>(rdram, ctx);
    u32 size = _arg<2, u32>(rdram, ctx);

    load_overlays(rom, ram, size);
}

extern "C" void recomp_high_precision_fb_enabled(uint8_t * rdram, recomp_context * ctx) {
    _return(ctx, static_cast<s32>(recompui::renderer::RT64HighPrecisionFBEnabled()));
}

extern "C" void recomp_get_resolution_scale(uint8_t* rdram, recomp_context* ctx) {
    _return(ctx, ultramodern::get_resolution_scale());
}

extern "C" void recomp_get_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_camera_invert_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_analog_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_third_person_camera_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_swimming_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_swimming_invert_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_first_person_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_first_person_invert_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_gyro_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_gyro_invert_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_mouse_inverted_axes(uint8_t* rdram, recomp_context* ctx) {
    s32* x_out = _arg<0, s32*>(rdram, ctx);
    s32* y_out = _arg<1, s32*>(rdram, ctx);

    dk64::CameraInvertMode mode = dk64::get_mouse_invert_mode();

    *x_out = (mode == dk64::CameraInvertMode::InvertX || mode == dk64::CameraInvertMode::InvertBoth);
    *y_out = (mode == dk64::CameraInvertMode::InvertY || mode == dk64::CameraInvertMode::InvertBoth);
}

extern "C" void recomp_get_right_analog_inputs(uint8_t* rdram, recomp_context* ctx) {
    float* x_out = _arg<0, float*>(rdram, ctx);
    float* y_out = _arg<1, float*>(rdram, ctx);

    // Don't return right analog inputs while game input is disabled.
    if (recompinput::game_input_disabled()) {
        *x_out = 0.0f;
        *y_out = 0.0f;
        return;
    }

    // TODO: Use controller number.
    recompinput::get_right_analog(0, x_out, y_out);
}

extern "C" void recomp_set_right_analog_suppressed(uint8_t* rdram, recomp_context* ctx) {
    s32 suppressed = _arg<0, s32>(rdram, ctx);

    recompinput::set_right_analog_suppressed(suppressed);
}

constexpr uint32_t k1_to_phys(uint32_t addr) {
    return addr & 0x1FFFFFFF;
}

extern "C" void osPiReadIo_recomp(RDRAM_ARG recomp_context * ctx) {
    uint32_t devAddr = recomp::rom_base | ctx->r4;
    gpr dramAddr = ctx->r5;
    uint32_t physical_addr = k1_to_phys(devAddr);

    if (physical_addr > recomp::rom_base) {
        // cart rom
        recomp::do_rom_pio(PASS_RDRAM dramAddr, physical_addr);
    } else {
        // sram
        assert(false && "SRAM ReadIo unimplemented");
    }

    ctx->r2 = 0;
}

extern "C" void osPfsInit_recomp(uint8_t * rdram, recomp_context* ctx) {
    ctx->r2 = 11; // PFS_ERR_DEVICE
}

// u32 rom_addr, void *ram_addr, u32 size
extern "C" void recomp_load_overlays_by_rom(uint8_t* rdram, recomp_context* ctx) {
    u32 rom_addr = _arg<0, u32>(rdram, ctx);
    PTR(void) ram_addr = _arg<1, PTR(void)>(rdram, ctx);
    u32 size = _arg<2, u32>(rdram, ctx);

    load_overlays(rom_addr, ram_addr, size);
}

extern "C" void recomp_abort(uint8_t* rdram, recomp_context* ctx) {
    std::string msg = _arg_string<0>(rdram, ctx);
    recompui::message_box(msg.c_str());
    assert(false);
    ultramodern::error_handling::quick_exit(__FILE__, __LINE__, __FUNCTION__);
}

extern "C" void recomp_xxh3(uint8_t* rdram, recomp_context* ctx) {
    PTR(void) data = _arg<0, PTR(void)>(rdram, ctx);
    u32 size = _arg<1, u32>(rdram, ctx);
    XXH3_state_t xxh3;
    XXH3_64bits_reset(&xxh3);

    // Hash 1 byte at a time to account for byteswapping.
    for (size_t i = 0; i < size; i++) {
        XXH3_64bits_update(&xxh3, TO_PTR(u8, data + i), 1);
    }

    uint64_t ret = XXH3_64bits_digest(&xxh3);
    
    ctx->r2 = (int32_t)(ret >> 32);
    ctx->r3 = (int32_t)(ret >> 0);
}

//map compressed rom address -> decompressed rom address, then load the overlay
extern "C" void load_dk64_overlay(uint32_t compressed_rom, int32_t ram_addr, uint32_t size) {
    uint32_t decompressed_rom = 0;
    switch (compressed_rom) {
        case 0x113F0: //global_asm
            decompressed_rom = 0x2000000;
            ram_addr = 0x805FB300;
            size = 0x165D50;
            break;
        case 0xCBE70: //menu
            decompressed_rom = 0x2165D50;
            ram_addr = 0x80024000;
            size = 0xFF10;
            break;
        case 0xD4B00: //multiplayer
            decompressed_rom = 0x2175C60;
            ram_addr = 0x80024000;
            size = 0x3100;
            break;
        case 0xD6B00: //minecart
            decompressed_rom = 0x2178D60;
            ram_addr = 0x80024000;
            size = 0x4E10;
            break;
        case 0xD9A40: //bonus
            decompressed_rom = 0x217DB70;
            ram_addr = 0x80024000;
            size = 0x9EF0;
            break;
        case 0xDF600: //race
            decompressed_rom = 0x2187A60;
            ram_addr = 0x80024000;
            size = 0xC160;
            break;
        case 0xE6780: //critter
            decompressed_rom = 0x2193BC0;
            ram_addr = 0x80024000;
            size = 0x61B0;
            break;
        case 0xEA0B0: //boss
            decompressed_rom = 0x2199D70;
            ram_addr = 0x80024000;
            size = 0x12DC0;
            break;
        case 0xF41A0: //arcade
            decompressed_rom = 0x21ACB30;
            ram_addr = 0x80024000;
            size = 0x26C00;
            break;
        case 0xFD2F0: //jetpac
            decompressed_rom = 0x21D3730;
            ram_addr = 0x80024000;
            size = 0xAC30;
            break;
    }
    if (decompressed_rom != 0) {
        load_overlays(decompressed_rom, ram_addr, size);
    }
}

extern "C" void boot_osPiRawStartDma(uint8_t* rdram, recomp_context* ctx) {
    uint32_t direction = ctx->r4;
    uint32_t device_address = ctx->r5;
    gpr rdram_address = ctx->r6;
    uint32_t size = ctx->r7;

    assert(direction == 0); // Only reads

    printf("boot_osPiRawStartDma: Rom %08X, Ram %08X, Size: %08X\n", device_address, rdram_address, size);

    // Complete the DMA synchronously (the game immediately waits until it's done anyways)
    recomp::do_rom_read(rdram, rdram_address, device_address + recomp::rom_base, size);
}

extern "C" void __f_to_ull_recomp(uint8_t * rdram, recomp_context * ctx) {
    uint64_t ret = (uint64_t)ctx->f12.fl;
    ctx->r2 = (int32_t)(ret >> 32);
    ctx->r3 = (int32_t)(ret >> 0);
}

extern "C" void __osSpSetStatus_recomp(RDRAM_ARG recomp_context * ctx) {
    //assert(false && "SRAM ReadIo unimplemented");
}

extern "C" void osViGetCurrentMode_recomp(uint8_t* rdram, recomp_context* ctx) {
    constexpr gpr os_vi_curr_ptr_addr = 0xFFFFFFFF80010190ull;
    const gpr vi_curr_ctx = (gpr)(int32_t)MEM_W(0, os_vi_curr_ptr_addr);

    if (vi_curr_ctx == 0) {
        ctx->r2 = 0;
        return;
    }

    const gpr modep = (gpr)(int32_t)MEM_W(0x8, vi_curr_ctx);
    if (modep == 0) {
        ctx->r2 = 0;
        return;
    }

    ctx->r2 = MEM_BU(0x3, modep);
}

// Temporary logs for the Gloomy Galleon cannon, written to dk64_cannon_log.txt in the working directory (the game
// has no console to print to). One line a frame for each cannonball in the air (us.toml's hook on
// func_global_asm_806960A4): its position, speeds and heading, to compare a real shot with the cannon reticle's
// prediction. One line for each permanent flag the game sets (the hook on setFlag): to find which flags the cannon
// game's banana and cannonball use. A word in RDRAM is read as it is, a halfword with its address xor 2.
static std::atomic<uint32_t> g_hook_calls[6];

static FILE* cannon_log_file() {
    // In the app's folder (where the config and saves are), not the working directory, which depends on how the game
    // was started.
    static FILE* file = std::fopen((recomp::get_config_path() / "dk64_cannon_log.txt").string().c_str(), "w");
    return file;
}

// Called at start-up: writes the log's first line, and, in the working directory, a note of where the log is, so a
// missing log can be told apart from hooks that never fire. Temporary.
void dk64_cannon_log_start() {
    FILE* log = cannon_log_file();
    const std::string where = (recomp::get_config_path() / "dk64_cannon_log.txt").string();
    if (log != nullptr) {
        std::fprintf(log, "[start] build %s %s\n", __DATE__, __TIME__);
        std::fflush(log);
    }
    // How many times each hook has run, every few seconds while that changes: tells hooks that never run from hooks
    // whose lines are filtered out.
    std::thread([]() {
        uint32_t last[6] = {};
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(3));
            uint32_t now[6];
            bool changed = false;
            for (int i = 0; i < 6; i++) { now[i] = g_hook_calls[i]; changed |= now[i] != last[i]; last[i] = now[i]; }
            if (changed) {
                if (FILE* f = cannon_log_file()) {
                    std::fprintf(f, "[hooks] cannonball=%u setFlag=%u isFlagSet=%u spawnActor=%u cannonRoutine=%u renderActor73=%u\n", now[0], now[1], now[2], now[3], now[4], now[5]);
                    std::fflush(f);
                }
            }
        }
    }).detach();
    if (FILE* note = std::fopen("dk64_cannon_log_where.txt", "w")) {
        std::fprintf(note, "%s (%s)\n", where.c_str(), log != nullptr ? "opened" : "could not open");
        std::fclose(note);
    }
}

extern "C" void dk64_cannonball_log(uint8_t* rdram) {
    g_hook_calls[0]++;
    FILE* log = cannon_log_file();
    if (log == nullptr) {
        return;
    }
    auto word = [&](uint32_t addr) { return *reinterpret_cast<uint32_t*>(rdram + (addr & 0x7FFFFFFFu)); };
    auto half = [&](uint32_t addr) { return *reinterpret_cast<uint16_t*>(rdram + ((addr & 0x7FFFFFFFu) ^ 2u)); };
    auto real = [&](uint32_t addr) { uint32_t w = word(addr); float f; std::memcpy(&f, &w, 4); return f; };
    const uint32_t actor = word(0x807FBB40u);
    std::fprintf(log, "[cannonball] t=%u pos=%.2f %.2f %.2f vy=%.3f fwd=%.3f yaw=%d flags=%04x floor=%.2f\n",
        word(0x8076A068u), real(actor + 0x7C), real(actor + 0x80), real(actor + 0x84), real(actor + 0xC0),
        real(actor + 0xB8), (int)(int16_t)half(actor + 0xEE), (unsigned)half(actor + 0x6A), real(actor + 0xA4));
    std::fflush(log);
}

// The Galleon cannon's aim, from the cannon's own routine (func_global_asm_806822FC, run every frame the cannon is
// in use): the heading is a 12-bit angle at +8 of the struct at actor+0x174, and the launch pitch is the camera's
// elevation (focus minus position, the camera struct's floats at 0x210.. and 0x228..), with the speed in a float at
// 0x8074E808. The shot starts at the muzzle and moves by (fwd*sin, vy, fwd*cos)*0.025 a frame, then loses 2.5 of vy
// (the first frame included, 6 logged shots matched to 0.012). Logs the predicted flight at most twice a second, to
// compare with the [cannonball] lines of the shot that follows. Temporary.
static void cannon_aim_log(uint8_t* rdram, int counter) {
    g_hook_calls[counter]++;
    FILE* log = cannon_log_file();
    if (log == nullptr) {
        return;
    }
    auto word = [&](uint32_t addr) { return *reinterpret_cast<uint32_t*>(rdram + (addr & 0x7FFFFFFFu)); };
    auto half = [&](uint32_t addr) { return *reinterpret_cast<uint16_t*>(rdram + ((addr & 0x7FFFFFFFu) ^ 2u)); };
    auto byte = [&](uint32_t addr) { return rdram[(addr & 0x7FFFFFFFu) ^ 3u]; };
    auto real = [&](uint32_t addr) { uint32_t w = word(addr); float f; std::memcpy(&f, &w, 4); return f; };
    const uint32_t frame = word(0x8076A068u);
    static uint32_t last_frame = 0;
    if (frame - last_frame < 30) {
        return;
    }
    last_frame = frame;
    const uint32_t actor = word(0x807FBB40u);
    const uint32_t state = word(actor + 0x174);
    const uint32_t cam = word(0x807FC924u);
    const int mode = byte(actor + 0x154);
    const int yaw = (int)(int16_t)half(state + 8) & 0xFFF;
    const double dx = real(cam + 0x228) - real(cam + 0x210), dy = real(cam + 0x22C) - real(cam + 0x214),
                 dz = real(cam + 0x230) - real(cam + 0x218);
    const double pitch = std::atan2(dy, std::hypot(dx, dz));
    const double speed = real(0x8074E808u);
    const double ang = yaw / 4096.0 * 6.283185307179586;
    double fwd = speed * std::cos(pitch), vy = speed * std::sin(pitch);
    double x = 1311.96, y = 1630.50, z = 3022.11;
    // The first place the flight is at a wall plane (the three walls seen in the shots: z 3321, x 1115, z 2745) or
    // at the height of the water, whichever it reaches first.
    const char* what = "none";
    double hx = x, hy = y, hz = z;
    for (int i = 0; i < 600; i++) {
        x += fwd * 0.025 * std::sin(ang);
        z += fwd * 0.025 * std::cos(ang);
        y += vy * 0.025;
        vy = std::max(vy - 2.5, -220.0);
        hx = x; hy = y; hz = z;
        if (z >= 3321.0) { what = "wall z=3321"; break; }
        if (x <= 1115.0) { what = "wall x=1115"; break; }
        if (z <= 2745.0) { what = "wall z=2745"; break; }
        if (y <= 1446.0) { what = "water"; break; }
    }
    std::fprintf(log, "[aim] t=%u mode=%d yaw=%d pitch=%.2f speed=%.1f cam=%.1f,%.1f,%.1f -> %s at %.1f %.1f %.1f\n",
        frame, mode, yaw, pitch * 57.29577951308232, speed, dx, dy, dz, what, hx, hy, hz);
    std::fflush(log);
}

extern "C" void dk64_cannon_aim_log(uint8_t* rdram) { cannon_aim_log(rdram, 4); }

// The same from renderActor (run for every actor each frame; a0 is the actor): only the Galleon cannon's (actor id 73,
// at +0x58) counts, in case the cannon's own routine's hook never runs.
extern "C" void dk64_cannon_render_log(uint8_t* rdram, recomp_context* ctx) {
    const uint32_t actor = (uint32_t)ctx->r4;
    if (actor < 0x80000000u || actor >= 0x80800000u) {
        return;
    }
    const uint16_t id = *reinterpret_cast<uint16_t*>(rdram + ((actor + 0x58) & 0x7FFFFFFFu ^ 2u));
    if (id == 73) {
        cannon_aim_log(rdram, 5);
    }
}

extern "C" void dk64_flag_log(uint8_t* rdram, recomp_context* ctx) {
    g_hook_calls[1]++;
    FILE* log = cannon_log_file();
    if (log == nullptr || (uint8_t)ctx->r6 != 0) {
        return;
    }
    const uint32_t frame = *reinterpret_cast<uint32_t*>(rdram + (0x8076A068u & 0x7FFFFFFFu));
    std::fprintf(log, "[setFlag] t=%u flag=0x%X value=%u\n", frame, (unsigned)(uint16_t)ctx->r4, (unsigned)(uint8_t)ctx->r5);
    std::fflush(log);
}

// Which permanent flags the game reads, in order, and which actors it spawns (us.toml's hooks on isFlagSet and
// spawnActor): a flag is listed the first time it is read in each map (the actor spawns are not limited), to
// find what keeps the Galleon cannon's ball from appearing. Temporary.
extern "C" void dk64_flag_read_log(uint8_t* rdram, recomp_context* ctx) {
    g_hook_calls[2]++;
    FILE* log = cannon_log_file();
    if (log == nullptr || (uint8_t)ctx->r5 != 0) {
        return;
    }
    static bool seen[0x400];
    static uint32_t last_map = 0xFFFFFFFFu;
    const uint32_t frame = *reinterpret_cast<uint32_t*>(rdram + (0x8076A068u & 0x7FFFFFFFu));
    const uint32_t map = *reinterpret_cast<uint32_t*>(rdram + (0x8076A0A8u & 0x7FFFFFFFu));
    if (map != last_map) {
        std::memset(seen, 0, sizeof(seen));
        last_map = map;
        std::fprintf(log, "[map] t=%u map=%u\n", frame, map);
    }
    const uint16_t flag = (uint16_t)ctx->r4;
    if (flag < 0x400 && !seen[flag]) {
        seen[flag] = true;
        std::fprintf(log, "[isFlagSet] t=%u flag=0x%X\n", frame, (unsigned)flag);
        std::fflush(log);
    }
}

extern "C" void dk64_spawn_log(uint8_t* rdram, recomp_context* ctx) {
    g_hook_calls[3]++;
    FILE* log = cannon_log_file();
    if (log == nullptr) {
        return;
    }
    const uint32_t frame = *reinterpret_cast<uint32_t*>(rdram + (0x8076A068u & 0x7FFFFFFFu));
    std::fprintf(log, "[spawnActor] t=%u actor=%u\n", frame, (unsigned)(uint32_t)ctx->r4);
    std::fflush(log);
}
