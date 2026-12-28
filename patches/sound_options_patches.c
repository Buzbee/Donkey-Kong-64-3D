#include "common_structs.h"
#include "debug_config.h"
#include "input.h"
#include "sound.h"
#include "options.h"

extern s8 D_global_asm_80745840;
extern s8 D_global_asm_8074583C;
extern void func_global_asm_8060A398(s32 arg0);
// Defined in stereo_runtime.c.
extern void stereo_note_first_person_frame(void);
extern void func_global_asm_80737B58(u8 arg0, u16 arg1);
RECOMP_DECLARE_EVENT(recomp_on_file_start());
RECOMP_DECLARE_EVENT(recomp_on_new_file_start());
RECOMP_DECLARE_EVENT(recomp_on_dirty_file_start());
RECOMP_DECLARE_EVENT(recomp_on_flag_check(s16 *flag, u8 *flag_type));
RECOMP_DECLARE_EVENT(recomp_on_flag_change(s16 *flag, u8 *target_state, u8 *flag_type));

void AlterVolumes(void) {
    s32 i;
    s8 new_bgm_vol;
    s8 new_sfx_vol;

    //@recomp: Music Volume
    new_bgm_vol = recomp_get_bgm_volume();
    if (D_global_asm_80745840 != new_bgm_vol) {
        D_global_asm_80745840 = new_bgm_vol;
        func_global_asm_8060A398(0);
        func_global_asm_8060A398(2);
    }
    new_sfx_vol = recomp_get_sfx_volume();
    if (D_global_asm_8074583C != new_sfx_vol) {
        D_global_asm_8074583C = new_sfx_vol;
        for (i = 0; i < 4; i++) {
            func_global_asm_80737B58(i, new_sfx_vol * 625);
        }
    }
}

extern u16 D_global_asm_80744734[];
extern u8 isFlagSet(s16 flagIndex, u8 flagType);
extern void setFlag(s16 flagIndex, u8 newValue, u8 flagType);
extern void func_global_asm_805FF378(Maps nextMap, s32 nextExit);
extern void func_global_asm_80712524(Maps newMap, s32 cutsceneIndex);
extern Maps current_map;
extern u8 game_mode;

// @recomp: Level Intro Story Skip reads
RECOMP_PATCH s32 func_global_asm_8068ABE0(s16 arg0) {
    s16 cutsceneIndex;
    s32 sp20;
    s32 found;
    s32 i;
    Maps map;
    s32 exit; // 20

    cutsceneIndex = -1;
    i = 0, found = 0;
    while (!found && i < 8) {
        if (current_map == D_global_asm_80744734[i]) {
            found = 1;
        } else {
            i++;
        }
    }
    if (found) {
        if (!isFlagSet(PERMFLAG_LEVEL_ENTERED_JAPES + i, FLAG_TYPE_PERMANENT)) {
            exit = 0;
            switch (arg0) {
                case 0x7:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0xF;
                    break;
                case 0x26:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x10;
                    break;
                case 0x1A:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x11;
                    break;
                case 0x1E:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x12;
                    break;
                case 0x30:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x13;
                    break;
                case 0x48:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x14;
                    break;
                case 0x57:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x15;
                    exit = 0x15;
                    break;
                case 0x11:
                    map = MAP_HELM_LEVEL_INTROS_GAME_OVER;
                    cutsceneIndex = 0x16;
                    break;
            }
            if (cutsceneIndex != -1) {
                setFlag(PERMFLAG_LEVEL_ENTERED_JAPES + i, TRUE, FLAG_TYPE_PERMANENT);
                //@recomp: change story_skip to the function read
                if (recomp_get_story_skip() == 2) {
                    func_global_asm_805FF378(arg0, exit);
                    return TRUE;
                } else {
                    func_global_asm_80712524(map, cutsceneIndex);
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

extern OSTime D_global_asm_807445B8;
extern u8 D_global_asm_80755350;
extern void func_global_asm_806C9AE0(void);
extern void func_global_asm_80731030(void);
extern void func_global_asm_8060DC3C(u8 fileIndex, s32 arg1);
extern u8 current_character_index[];
extern s32 func_global_asm_8060C6B8(s32 arg0, u8 arg1, u8 arg2, u8 fileIndex);
extern u8 current_file;
extern s32 D_global_asm_80755338;
extern s32 D_global_asm_8075533C;
extern void func_global_asm_805FF4D8(Maps map, s32 exit);

void fixHelmMedalsBug(void) {
    s32 i;
    
    if (isFlagSet(0x302, FLAG_TYPE_PERMANENT)) { // BoM Shut Down
        for (i = 0; i < 5; i++) {
            setFlag(0x4B + i, TRUE, FLAG_TYPE_TEMPORARY);
        }
    }
}

// @recomp: Intro Story Story Skip Read
RECOMP_PATCH void func_global_asm_807144B8(s8 arg0) {
    Maps map;
    s32 exit;

    D_global_asm_807445B8 = osGetTime();
    D_global_asm_80755350 = 0;
    func_global_asm_806C9AE0();
    func_global_asm_80731030(); // clearTemporaryFlags()
    func_global_asm_8060DC3C(arg0, 1);
    current_character_index[0] = 0; // DK
    //@recomp: change story_skip to the function read
    if (func_global_asm_8060C6B8(0xD, 0, 0, current_file) || (recomp_get_story_skip() > 0)) {
        // Flag: Isles: Escape Cutscene
        if (isFlagSet(PERMFLAG_CUTSCENE_ISLES_FTCS, FLAG_TYPE_PERMANENT)) {
            map = MAP_DK_ISLES_OVERWORLD;
            exit = 0;
        } else {
            map = MAP_TRAINING_GROUNDS;
            exit = 1;
        }
    } else {
        D_global_asm_80755338 = 1;
        map = MAP_DK_ISLES_DK_THEATRE;
        D_global_asm_8075533C = 0;
        exit = 0;
    }
    recomp_on_file_start();
    if (func_global_asm_8060C6B8(0xD, 0, 0, current_file)) {
        recomp_on_dirty_file_start();
        fixHelmMedalsBug();
    } else {
        recomp_on_new_file_start();
    }
    func_global_asm_805FF4D8(map, exit); // initMapChange()
    game_mode = GAME_MODE_ADVENTURE;
}

extern s32 D_global_asm_807FBB64;
extern int gameIsInDKTVMode(void);

// @recomp: Camera Type
RECOMP_PATCH u8 func_global_asm_80621174(s32 arg0, PlayerAdditionalActorData *arg1, Actor *arg2) {
    // Formatting is off here for better manual formatting. Whitespace doesn't affect the match here.
    // clang-format off
    return (arg2->control_state == 0x5B) ||
           ((D_global_asm_807FBB64 & 0x04000004) && (arg2->unkB8 != 0.0f)) ||
           (D_global_asm_807FBB64 & 0x08000000) ||
           (arg1->unkAC & 4) ||
           ((arg1->unkAC & 8) && (arg2->unkB8 != 0.0f)) ||
           ((recomp_get_camera_type() == 1) && (arg2->unkB8 != 0.0f) && (gameIsInDKTVMode() == 0)) ||
           (arg1->unkF0_u8[3] == 0xA) ||
           (arg1->unkF0_u8[3] == 0xD) ||
           (arg1->unkF0_u8[3] == 5) ||
           (arg1->unkF0_u8[3] == 0xC) ||
           (arg1->unkFC && (arg2->unkB8 != 0.0f)) ||
           (arg2->control_state == 0x6E) ||
           (arg2->unk58 == 8);
    // clang-format on
}

extern Actor *gCurrentPlayer;
const u8 default_scheme_maps[] = {
    MAP_KROOL_BARREL_LANKY_MAZE,
    MAP_MAD_MAZE_MAUL_HARD,
    MAP_MAD_MAZE_MAUL_EASY,
    MAP_MAD_MAZE_MAUL_NORMAL,
    MAP_STASH_SNATCH_EASY,
    MAP_STASH_SNATCH_NORMAL,
    MAP_STASH_SNATCH_INSANE,
    MAP_STEALTHY_SNOOP_VERY_EASY,
    MAP_STEALTHY_SNOOP_EASY,
    MAP_STEALTHY_SNOOP_NORMAL,
    MAP_STEALTHY_SNOOP_HARD,
};

u8 analog_cam_enabled(void) {
    // Whether to use the analog camera control scheme or otherwise
    u32 i;
    
    for (i = 0; i < sizeof(default_scheme_maps); i++) {
        if (current_map == (default_scheme_maps[i])) {
            return FALSE;
        }
    }
    return recomp_get_camera_type() == 3;
}

const u8 banned_analog_states[] = {
    // First person
    2,
    3,
    4,
    5,
    0x2C, // Throwing Orange
    0x3C, // Crouching
    0x5F, // Putting away gun
    0x60, // Pulling out gun
    0x62, // Aiming Gun
    0x64, // Taking photo
    0x65, // Taking photo (underwater)
    0x67, // Instrument
};

u8 get_analog_allowed(void) {
    // When using the analog control scheme, whether the stick does anything
    u32 i;

    if (!analog_cam_enabled()) {
        return FALSE;
    }
    if (gameIsInDKTVMode()) {
        return FALSE;
    }
    for (i = 0; i < sizeof(banned_analog_states); i++) {
        if (banned_analog_states[i] == gCurrentPlayer->control_state) {
            return FALSE;
        }
    }
    return TRUE;
}

f32 recomp_apply_per_axis_deadzone(f32 value) {
    const f32 per_axis_deadzone = 0.2f;
    if (value > per_axis_deadzone) {
        return (value - per_axis_deadzone) / (1.0f - per_axis_deadzone);
    }
    else if (value < -per_axis_deadzone) {
        return (value + per_axis_deadzone) / (1.0f - per_axis_deadzone);
    }
    else {
        return 0.0f;
    }
}

void recomp_analog_camera_get(f32 *x, f32 *y) {
    float input_x, input_y;
    s32 inverted_x, inverted_y;
    recomp_get_right_analog_inputs(&input_x, &input_y);
    recomp_get_analog_inverted_axes(&inverted_x, &inverted_y);
    *x = recomp_apply_per_axis_deadzone(input_x) * (inverted_x ? 1.0f : -1.0f);
    *y = recomp_apply_per_axis_deadzone(input_y) * (inverted_y ? -1.0f : 1.0f);
}

typedef struct Struct807FD610 {
    s32 unk0; // Timer that ticks up once per frame
    f32 unk4; // Probably float
    f32 unk8; // Probably float
    f32 unkC; // Probably float
    f32 unk10[4];
    s16 unk20[4];
    s16 unk28; // Used
    u16 unk2A; // Used, controller button bitfield
    u16 unk2C; // Used, controller button bitfield
    s8 unk2E; // Used
    s8 unk2F; // Used
    u8 unk30; // Used
    u8 unk31;
    s16 unk32;
} Struct807FD610;

extern Struct807FD610 D_global_asm_807FD610[];
extern PlayerAdditionalActorData *extra_player_info_pointer;
extern u8 cc_player_index;

// @recomp: Orbit Camera
RECOMP_PATCH void func_global_asm_806EA200(void) {
    s8 change = 0x2D;
    s8 require_new_input = 1;
    s8 cooldown = 0xB;
    s32 invX = 0;
    s32 invY = 0;
    s32 cam_type;

    if (analog_cam_enabled()) {
        return;
    }
    cam_type = recomp_get_camera_type();
    if (cam_type == 2) {
        cooldown = 5;
        change = 5 * (cooldown - 2);
        require_new_input = 0;
    }
    recomp_get_analog_inverted_axes(&invX, &invY);
    if (invX) {
        change = -change;
    }
    CameraPaad *CaaD = extra_player_info_pointer->unk104->AAD_as_array[0];
    if (((D_global_asm_807FD610[cc_player_index].unk2C & L_CBUTTONS) || (!require_new_input)) && (CaaD->unkF1 < 3)) {
        CaaD->unkB0 -= change;
        CaaD->unkF1 = cooldown;
    }
}

RECOMP_PATCH void func_global_asm_806EA26C(void) {
    s8 change = 0x2D;
    s8 require_new_input = 1;
    s8 cooldown = 0xB;
    s32 invX = 0;
    s32 invY = 0;
    s32 cam_type;

    if (analog_cam_enabled()) {
        return;
    }
    cam_type = recomp_get_camera_type();
    if (cam_type == 2) {
        cooldown = 5;
        change = 5 * (cooldown - 2);
        require_new_input = 0;
    }
    recomp_get_analog_inverted_axes(&invX, &invY);
    if (invX) {
        change = -change;
    }
    CameraPaad *CaaD = extra_player_info_pointer->unk104->AAD_as_array[0];
    if (((D_global_asm_807FD610[cc_player_index].unk2C & R_CBUTTONS) || (!require_new_input)) && (CaaD->unkF1 < 3)) {
        CaaD->unkB0 += change;
        CaaD->unkF1 = cooldown;
    }
}

void func_global_asm_8062217C(Actor*, s16);
s16 playSound(s16 arg0, s32 arg1, f32 arg2, f32 arg3, u8 arg4, u8 arg5);
extern s32 D_global_asm_807FBB68;

// @recomp: Zoom out
RECOMP_PATCH void func_global_asm_806EA0A4(void) {
    PlayerAdditionalActorData *PaaD; // TODO: Probably not actually PaaD
    u16 temp;
    u8 phi_a0;

    if (analog_cam_enabled()) {
        return;
    }
    PaaD = extra_player_info_pointer->unk104->PaaD;
    if ((D_global_asm_807FBB64 & 1) && !(D_global_asm_807FBB68 & 2)) {
        phi_a0 = 2;
    } else {
        phi_a0 = 3;
    }
    if ((PaaD->unkEF) && ((D_global_asm_807FD610[cc_player_index].unk2C & (U_CBUTTONS | D_CBUTTONS)) == D_CBUTTONS) && ((PaaD->unkEE == phi_a0) || (PaaD->unkFC == 0))) {
        PaaD->unkF0_u8[0] = PaaD->unkEF;
        if (PaaD->unkEF < phi_a0) {
            PaaD->unkEF++;
        } else {
            PaaD->unkEF = 1;
        }
        func_global_asm_8062217C(extra_player_info_pointer->unk104, PaaD->unkEF);
        PaaD->unkEE = PaaD->unkEF;
        if (PaaD->unkEF != PaaD->unkF0) {
            temp = PaaD->unk8;
            if ((((temp == 0)) || (temp >= 0x96)) && (PaaD->unkF0_u8[3] != 2)) {
                playSound(0x27, 0x7FFF, 63.0f, 1.0f, 0, 0);
            }
        }
        PaaD->unkF0_u8[1] = 0xB;
        PaaD->unkF4_u8[2] = 0xF;
    }
}

void func_global_asm_8062217C(Actor*, s16);
int getFrameDelta(void);
RECOMP_PATCH void func_global_asm_8061D1FC(Actor* arg0) {
    CameraPaad* CaaD;
    f32 temp_f2;
    f32 var_f0;
    f32 var_f14;
    f32 dRStickX, dRStickY, ratio;

    CaaD = arg0->CaaD;
    temp_f2 = D_global_asm_807FD610[CaaD->unkFB].unk2F * 0.5;
    if (!(CaaD->unkAC & 0x2000) && !(D_global_asm_807FBB64 & 0x40)) {
        if ((CaaD->unk8) && ((s32) CaaD->unk8 < 0x9B) && (CaaD->unkEF)) {
            if (( CaaD->unkA == 0) || ((s32)  CaaD->unkA >= 0x9B)) {
                CaaD->unkF0 = CaaD->unkEE;
            }
            func_global_asm_8062217C(arg0, 1);
            CaaD->unkAC |= 8;
        } else {
            if ((CaaD->unkA) && ((s32) CaaD->unkA < 0x9B)) {
                if (CaaD->unkEF) {
                    if ((CaaD->unkF0) && (CaaD->unkEF != CaaD->unkF0)) {
                        func_global_asm_8062217C(arg0, CaaD->unkF0);
                    }
                    CaaD->unkAC &= ~8;
                }
            }
        }
    }
    if (temp_f2 > 20.0f) {
        var_f14 = temp_f2;
    } else {
        if (temp_f2 < -20.0f) {
            var_f0 = temp_f2;
        } else {
            var_f0 = 0.0f;
        }
        var_f14 = var_f0;
    }
    CaaD->unk98 = ((var_f14 - CaaD->unk98) * 0.05) + CaaD->unk98;
    CaaD->unkA0 += ((CaaD->unkA4 - CaaD->unkA0) * 0.2);
    if (CaaD->unkAC & 0x10) {
        arg0->distance_from_floor += ((300.0f - arg0->distance_from_floor) * 0.2);
    } else {
        arg0->distance_from_floor += ((CaaD->unkB8 - arg0->distance_from_floor) * 0.2);
    }
    if (analog_cam_enabled() && get_analog_allowed()) {
        recomp_analog_camera_get(&dRStickX, &dRStickY);
        dRStickX *= recomp_get_analog_cam_sensitivity() * -5.7f * getFrameDelta();
        dRStickY *= recomp_get_analog_cam_sensitivity() * 1.0f * getFrameDelta();
        if (CaaD->unkF3 != 2) {
            if (dRStickX != 0.0f) {
                CaaD->unkB0 = 0;
                CaaD->unkB2 += dRStickX;
                CaaD->unkF1 = 1; // Makes things snappy
            }
            if (dRStickY != 0.0f) {
                f32 ratio = (f32)CaaD->unkB8 / (f32)CaaD->unkA4;
                CaaD->unkA4 += dRStickY;
                CaaD->unkA4 = MAX(MIN(CaaD->unkA4, 300), 50);
                CaaD->unkB8 = MIN(CaaD->unkA4 * ratio, 300);
                CaaD->unkA0 = CaaD->unkA4;
                arg0->distance_from_floor = CaaD->unkB8;
                CaaD->unkF1 = 1; // Makes things snappy
            }
            return;
        }
    }
    if ((CaaD->unkB0) && (CaaD->unkF3 != 2)) {
        if (CaaD->unkB0 > 0) {
            CaaD->unkB0 -= 9;
            CaaD->unkB2 += 0x66;
            if (CaaD->unkB0 < 0) {
                CaaD->unkB0 = 0;
            }
        } else {
            CaaD->unkB0 += 9;
            CaaD->unkB2 -= 0x66;
            if (CaaD->unkB0 > 0) {
                CaaD->unkB0 = 0;
            }
        }
    } else if (CaaD->unkF3 == 2) {
        CaaD->unkB0 = 0;
        CaaD->unkF1 = 0;
    }
}

s32 func_global_asm_8062133C(Actor*, Actor*, f32*, f32*, f32*, f32);
void func_global_asm_80622334(Actor*, s16);
u8 func_global_asm_80671E00(f32 arg0, f32 arg1, f32 arg2, f32 arg3, s16 *arg4, s16 *arg5, u8 arg6, u16 arg7);
extern s32 D_global_asm_807FBB68;
extern u32 global_properties_bitfield;

RECOMP_PATCH void func_global_asm_80620628(Actor* arg0, s32 arg1, s16 arg2, u8 arg3) {
    CameraPaad* temp_s1;
    f32 temp_f24;
    s16 spBE;
    s16 temp_s0;
    s16 spBA;
    s16 spB8;
    f32 spB4;
    f32 spB0;
    f32 spAC;
    s16 spAA;
    u8 var_s3;
    u8 spA8;
    u8 var_s4;
    u8 spA6;
    u8 spA5;
    s16 spA2;
    f32 var_f30;
    Actor *temp_v1;

    temp_s1 = arg0->CaaD;
    temp_v1 = temp_s1->unk0;
    spBE = 0;
    spB8 = 0xFFF;
    spBA = 0;
    temp_s1->unkB2 = arg2;
    spAA = temp_s1->unkB2;
    spA5 = 0;
    spA6 = 0;
    spA2 = 0x80;
    var_f30 = 1.0f;
    if (temp_s1->unkAC & 0x80000) return;
    if (temp_s1->unkAC & 0x12000) return;
    if ((temp_s1->unkF3 != 1) && (temp_s1->unkF3 != 5)) return;
    if (D_global_asm_807FBB68 & 2) return;
    if (temp_s1->unkFF >= 4) return;
    if ((temp_v1->unk58 == 5) && (character_change_array[temp_s1->unkFB].unk2C0 != 1)) {
        var_f30 = 0.333f;
    }
    if (!analog_cam_enabled() || !get_analog_allowed()) {
        func_global_asm_8062217C(arg0, 1);
        temp_s1->unkB8 = 10.0f;
        arg0->distance_from_floor = 10.0f;
        temp_s1->unkA0 = 5.0f;
    }
    temp_f24 = var_f30 * 100.0f;
    temp_s1->unkAC |= 0x80000;
    do {
        spA8 = FALSE;
        var_s3 = func_global_asm_8062133C(arg0, temp_s1->unk0, &spB4, &spB0, &spAC, -1.0f) == 1;
        while (
            (temp_s1->unkA0 < temp_f24) &&
            (!var_s3) &&
            (
                var_s4 = func_global_asm_80671E00(spB4, spB0, spAC, 10.0f * var_f30, &spBA, &spB8, 1U, 0xBCU),
                !var_s4
            )
        ) {
            temp_s0 = temp_s1->unkB2;
            temp_s1->unkA0 += 10.0f * var_f30;
            arg0->distance_from_floor += var_f30 * 3.0f;
            var_s3 = func_global_asm_8062133C(arg0, temp_s1->unk0, &spB4, &spB0, &spAC, -1.0f) == 1;
            temp_s1->unkB2 = temp_s0;
        }
        if (var_s4) {
            temp_s1->unkA0 -= (var_f30 * 10.0f);
            arg0->distance_from_floor -= var_f30 * 3.0f;
        }
        if (((var_f30 * 60.0f) < temp_s1->unkA0) && (!var_s3)) {
            spA5 = 1;
        } else if (((var_s4) || (var_s3)) && (spBE < 0x1000)) {
            spA8 = TRUE;
            temp_s1->unkB2 = (((spA6 ? -1 : 1) * spA2) + spAA) & 0xFFF;
            spA6 ^= 1;
            if (!spA6) {
                spA2 += 0x80;
            }
            temp_s1->unkA0 = 5.0f;
            temp_s1->unkB8 = 10.0f;
            arg0->distance_from_floor = 10.0f;
            spBE += 0x80;
        }
    } while (spA8);
    if ((spA5) || ((spBE < 0x1000) && (!var_s3))) {
        temp_s1->unkA4 = temp_s1->unkA0;
        func_global_asm_80622334(arg0, temp_s1->unkA0);
    } else {
        temp_s1->unkFF += arg3;
        spB4 = character_change_array->unk21C;
        spB0 = character_change_array->unk220;
        spAC = character_change_array->unk224;
        if (!analog_cam_enabled() || !get_analog_allowed()) {
            func_global_asm_8062217C(arg0, 1);
        }
        temp_s1->unkA0 = temp_s1->unkA4;
        arg0->distance_from_floor = temp_s1->unkB8;
        temp_s1->unkB2 = spAA;
    }
    temp_s1->unkB0 = 0;
    temp_s1->unkAC |= 0x100000;
    temp_s1->unk38 = spB4;
    temp_s1->unk3C = spB0;
    temp_s1->unk40 = spAC;
    temp_s1->unkEE = temp_s1->unkEF;
    temp_s1->unkAC &= ~0x80000;
    temp_s1->unkC = -32768.0f;
    global_properties_bitfield |= 0x2000;
    arg0->unkB8 = 0.0f;
}

extern Actor *gCurrentActorPointer;
extern s16 D_global_asm_80753B34[];
extern s16 D_global_asm_80753B44[];
extern s16 D_global_asm_807FD584;
void func_global_asm_806DF494(s16 *arg0, s16 arg1, s16 arg2);
// @recomp: Swimming controls
RECOMP_PATCH void func_global_asm_806E6B98(void) {
    s16 phi_v0;
    s8 pad;
    s16 rot;
    s16 phi_a2;
    s8 stick_x, stick_y;
    s32 invX = 0;
    s32 invY = 0;

    phi_v0 = gCurrentActorPointer->y_rotation;
    phi_a2 = 0x10;
    stick_x = D_global_asm_807FD610[cc_player_index].unk2E;
    stick_y = D_global_asm_807FD610[cc_player_index].unk2F;
    recomp_get_swimming_inverted_axes(&invX, &invY);
    if (invX) stick_x = -stick_x;
    if (!invY) stick_y = -stick_y;
    if (D_global_asm_807FD610[cc_player_index].unk30 != 0) {
        if (current_character_index[cc_player_index] == 7) {
            phi_v0 -= (stick_x * 0.8);
        } else {
            phi_v0 -= (stick_x * 0.5);
        }
        gCurrentActorPointer->y_rotation = phi_v0 & 0xFFF;
        if (stick_x >= 0) {
            phi_v0 = 1;
        } else {
            phi_v0 = -1;
        }
        rot = phi_v0;
        rot *= D_global_asm_80753B34[D_global_asm_807FD584];
        rot &= 0xFFF;
    } else {
        rot = 0;
    }
    func_global_asm_806DF494(&gCurrentActorPointer->x_rotation, rot, phi_a2);
    rot = ((D_global_asm_80753B44[D_global_asm_807FD584] * stick_y) / 70);
    rot &= 0xFFF;
    if (current_character_index[cc_player_index] == 7) {
        phi_a2 = (ABS(0.5 * stick_y)) + 16.0;
    }
    func_global_asm_806DF494(&gCurrentActorPointer->z_rotation, rot, phi_a2);
}

extern s16 D_global_asm_80753B44[];
extern s16 D_global_asm_80753B54[];
extern s16 D_global_asm_80753B64[];

// @recomp: Stationary Swimming
RECOMP_PATCH void func_global_asm_806E65BC(void) {
    s32 phi_v0;
    s16 phi_a1;
    s16 phi_t1;
    s16 temp;
    s8 stick_x, stick_y;
    s32 invX = 0;
    s32 invY = 0;

    phi_v0 = gCurrentActorPointer->y_rotation;

    stick_x = D_global_asm_807FD610[cc_player_index].unk2E;
    stick_y = D_global_asm_807FD610[cc_player_index].unk2F;
    recomp_get_swimming_inverted_axes(&invX, &invY);
    if (invX) stick_x = -stick_x;
    if (!invY) stick_y = -stick_y;
    phi_t1 = 0x10;
    if (current_character_index[cc_player_index] == 7) {
        phi_t1 = 0x19;
    }
    if (D_global_asm_807FD610[cc_player_index].unk30) {
        gCurrentActorPointer->y_rotation = ((phi_v0 - (stick_x / 2)) & 0xFFF) & 0xFFF;
        phi_v0 = stick_x >= 0 ? 1 : -1; \
        phi_a1 = ((phi_v0 * D_global_asm_80753B54[D_global_asm_807FD584]) & 0xFFF & 0xFFF & 0xFFF);
    } else {
        phi_a1 = 0;
    }
    func_global_asm_806DF494(&gCurrentActorPointer->x_rotation, phi_a1, 0x10);
    if (stick_y) {
        temp = ((stick_y * D_global_asm_80753B44[D_global_asm_807FD584]) / 70) & 0xFFF & 0xFFF & 0xFFF;
        func_global_asm_806DF494(
            &gCurrentActorPointer->z_rotation, 
            temp,
            ABS(stick_y * 0.125) + phi_t1);
        return;
    }
    func_global_asm_806DF494(&gCurrentActorPointer->z_rotation, D_global_asm_80753B64[D_global_asm_807FD584], 0x10);
}

f32 func_global_asm_806EA2D8(void);

s32 invertAxis(s32 original_value, f32 dGyro, f32 dMouse, u8 invNormal, u8 invGyro, u8 invMouse) {
    if (original_value == 0) {
        if (dGyro != 0.0f) {
            if (invGyro) {
                return -dGyro;
            }
            return dGyro;
        } else if (dMouse != 0.0f) {
            if (invMouse) {
                return -dMouse;
            }
            return dMouse;
        }
    }
    if (invNormal) {
        return -original_value;
    }
    return original_value;
}

#ifdef DK64_3DS
// The gyro apart from the stick: getStickPosition leaves the stick as it
// is (no longer replaced by the gyro whenever it is centred) and keeps the
// gyro's turn in degrees, unrounded, for the callers to add - the yaw by
// its angle, the pitch by its angle through aim_3ds_raise (aim_3ds.c).
f32 aim_3ds_raise(f32 h, f32 dist, f32 deg);
#define AIM_GYRO_DEG_PER_STICK 0.08f   // the yaw's degrees per stick unit, which the 3DS bridge's gyro is scaled to
static f32 gyro_turn_deg = 0.0f;        // right
static f32 gyro_look_down_deg = 0.0f;
static f32 gyro_yaw_rest_first_person = 0.0f;
static f32 gyro_yaw_rest_cannon = 0.0f;

// The yaw is whole units, 4096 a turn: what a frame's turn leaves over is
// carried to the next, so a slow turn is not rounded away.
static s32 gyro_yaw_units(f32 deg, f32 *rest) {
    f32 units = (deg * 4096.0f / 360.0f) + *rest;
    s32 whole = (s32)units;
    *rest = units - (f32)whole;
    return whole;
}
#endif

void getStickPosition(s32 *x, s32 *y) {
    s32 invX = 0;
    s32 invY = 0;
    s32 invGyroX = 0;
    s32 invGyroY = 0;
    s32 invMouseX = 0;
    s32 invMouseY = 0;
    f32 dGyroX, dGyroY, dMouseX, dMouseY;

    recomp_get_first_person_inverted_axes(&invX, &invY);
    recomp_get_gyro_inverted_axes(&invGyroX, &invGyroY);
    recomp_get_mouse_inverted_axes(&invMouseX, &invMouseY);
    recomp_get_mouse_deltas(&dMouseX, &dMouseY);
    recomp_get_gyro_deltas(&dGyroY, &dGyroX);
#ifdef DK64_3DS
    // Signed as invertAxis would give them, before its round to s32.
    gyro_turn_deg = (invGyroX ? -dGyroX : dGyroX) * AIM_GYRO_DEG_PER_STICK;
    gyro_look_down_deg = (invGyroY ? dGyroY : -dGyroY) * AIM_GYRO_DEG_PER_STICK;
    dGyroX = 0.0f;
    dGyroY = 0.0f;
#endif
    *x = invertAxis(*x, dGyroX, dMouseX, invX, invGyroX, invMouseX);
    *y = invertAxis(*y, dGyroY, dMouseY, !invY, !invGyroY, !invMouseY);
}

// @recomp: First person controls
RECOMP_PATCH void func_global_asm_806EA628(void) {
    // This function only runs while the first-person camera is live, which makes
    // it the game's own statement that the reticle is on screen. It is a pulse
    // rather than a state, so stereo_runtime.c holds it for a couple of frames
    // and lets it lapse - that is what clears the flag when a pause or a
    // bananaport suspends first-person updates.
    stereo_note_first_person_frame();
    PlayerAdditionalActorData *temp_a0;
    s32 pad;
    f32 *temp_v0;
    s16 *temp_v1;
    s32 stick_x, stick_y;

    if (!(extra_player_info_pointer->unk1F0 & 0x8000)) {
        stick_x = D_global_asm_807FD610[cc_player_index].unk2E;
        stick_y = D_global_asm_807FD610[cc_player_index].unk2F;
        getStickPosition(&stick_x, &stick_y);
        temp_a0 = extra_player_info_pointer->unk104->additional_actor_data;
        temp_v1 = &temp_a0->unkB2;
        *temp_v1 -= (stick_x * 0.08 * func_global_asm_806EA2D8() * 4096.0) / 360.0;
#ifdef DK64_3DS
        *temp_v1 -= gyro_yaw_units(gyro_turn_deg * func_global_asm_806EA2D8(), &gyro_yaw_rest_first_person);
#endif
        temp_v0 = &temp_a0->unkB8;
        *temp_v0 += stick_y * 0.04 * func_global_asm_806EA2D8();
#ifdef DK64_3DS
        if (gyro_look_down_deg != 0.0f) {
            // The look point is 50 ahead, at 138 - unkB8 over the player's feet, and
            // the eye MAX(10, unk15E) over them (func_global_asm_806228BC).
            f32 eye;
            f32 h;
            if ((gCurrentActorPointer->control_state == 3) || (gCurrentActorPointer->control_state == 5)) {
                eye = MAX(0xF, gCurrentActorPointer->unk15E);
            } else if (current_map == MAP_FUNGI) {
                eye = MAX(0x16, gCurrentActorPointer->unk15E);
            } else {
                eye = MAX(0xA, gCurrentActorPointer->unk15E);
            }
            h = 138.0f - eye - *temp_v0;
            *temp_v0 = 138.0f - eye - aim_3ds_raise(h, 50.0f, -gyro_look_down_deg * func_global_asm_806EA2D8());
        }
#endif
        *temp_v1 &= 0xFFF;
        if (temp_a0->unkBC + 0x32 < *temp_v0) {
            *temp_v0 = temp_a0->unkBC + 0x32;
        } else if (*temp_v0 < temp_a0->unkBC - 0x50) {
            *temp_v0 = temp_a0->unkBC - 0x50;
        }
        extra_player_info_pointer->unk104->distance_from_floor = *temp_v0;
        gCurrentActorPointer->y_rotation = (temp_a0->unkB2 + 0x800) & 0xFFF;
    }
}

void func_global_asm_806A2A10(s32, s32, s32);
f32 func_global_asm_80612790(s16 arg0);
f32 func_global_asm_80612794(s16 arg0);
void func_global_asm_8061C2F0(Actor *camera, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, u8 arg7);
u8 func_global_asm_8061CB50(void);
void addActorToTextOverlayRenderArray(void *arg0, void *arg1, u8 arg2);
Gfx *func_global_asm_806FF01C(Gfx *dl, Actor *arg1);
Gfx *func_global_asm_806FEF7C(Gfx *dl, Actor *arg1);
void func_global_asm_8066E6C8(Actor *arg0, s32 arg1, u8 arg2);
Gfx *func_global_asm_8068DAF4(Gfx *dl, u8 *arg1);
s32 deleteActor(Actor*);
void func_global_asm_8063DA40(s16 arg0, s16 arg1);
s32 func_global_asm_8067ACDC(Actor *arg0, u16 arg1, s32 (*arg2)(Actor *));
void func_global_asm_806907F0(f32 x, f32 y, f32 z);
f32 func_global_asm_80611BB4(f32 arg0, f32 arg1);
void func_global_asm_806A2B08(Actor *arg0);
f32 func_global_asm_80612D10(f32 arg0);
f32 func_global_asm_80612D1C(f32 arg0);
void func_global_asm_8069084C(s16 arg0, s16 arg1, f32 arg2, s16 arg3, f32 arg4, f32 arg5, Actor *arg6);
void playSoundAtActorPosition(Actor *arg0, s16 arg1, u8 arg2, s16 arg3, u8 arg4);
void func_global_asm_80679200(Actor *arg0, Actor *arg1, s32 arg2, u8 arg3, s32 arg4, void *arg5);
void func_global_asm_8067A70C(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3, f32 arg4, u8 arg5, u8 arg6);
void func_global_asm_806CFF9C(Actor *arg0);
void renderActor(Actor *arg0, u8 arg1);
extern GlobalASMStruct35 D_global_asm_807FBB70;
extern f32 D_global_asm_8074E7F4;
extern f32 D_global_asm_8074E7F8;
extern f32 D_global_asm_8074E7FC;
extern f32 D_global_asm_8074E800;
extern f32 D_global_asm_8074E804;
extern f32 D_global_asm_8074E808;
extern u8 D_global_asm_8074E810;
extern Actor *gPlayerPointer;
extern Actor *gLastSpawnedActor;

typedef struct CannonGameAAD {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 unk3;
    Actor *unk4;
    s16 unk8;
} CannonGameAAD;


// @recomp: Cannon Wall Marker. The Gloomy Galleon cannon game: the ball only
// ever ends on a wall, the dock or the water, and the goal is to fire as the
// moving target passes the spot it will hit. Each aiming frame the flight is
// stepped the way the ball steps (func_global_asm_806960A4: position moves by
// (fwd*sin, vy, fwd*cos) * 0.025, then vy loses 2.5, down to -220) from the
// muzzle with the launch pitch the shot would get, and the first of the
// walls, the dock floor or the water it meets is marked on the screen.
extern Gfx *func_global_asm_806FEDB0(Gfx *dl, u8 arg1);
extern Gfx *displayImage(Gfx *dl, u16 textureIndex, s32 arg3, u32 codec, s32 width, s32 height, s16 x, s16 y, f32 xScale, f32 yScale, s32 arg11, f32 arg12);

#define CANNON_STEP_SCALE 0.025f
#define CANNON_GRAVITY 2.5f
#define CANNON_TERMINAL (-220.0f)
#define CANNON_MUZZLE_X 1311.96f
#define CANNON_MUZZLE_Z 3022.11f
// Logged landings: the ball stops on a dock at y~1615, splashes at y~1595.
#define CANNON_DOCK_Y 1618.0f
#define CANNON_WATER_SURFACE_Y 1595.0f
#define CANNON_MAX_STEPS 600
#define CANNON_DOCK_X0 1080.0f
#define CANNON_DOCK_Z0 2500.0f
#define CANNON_DOCK_CELL 20.0f
// The room's walls are not square to the axes, so the wall is a table: the
// horizontal distance from the muzzle at which the ball meets it, by aim yaw
// (12-bit). Every row is a logged impact. Between rows the distance is linear.
// The dock is a bitmap of 20-unit cells from (1080, 2500): bit = x cell, row = z cell.
static const s16 cannon_wall_yaw[54] = {24,68,94,109,134,155,212,247,289,400,433,805,1126,1177,1422,1491,1533,1672,1685,1840,1860,1918,1936,1974,2006,2075,2132,2283,2365,2484,2686,2709,2848,2874,2902,2933,2999,3028,3068,3138,3156,3170,3233,3303,3457,3488,3594,3734,3825,3922,3951,3998,4050,4084};
static const s16 cannon_wall_dist[54] = {301,298,299,314,303,311,267,323,308,269,257,200,213,212,243,259,280,348,341,442,464,480,487,491,486,486,486,374,328,296,219,207,191,188,195,194,196,202,208,212,203,206,192,188,187,198,216,241,266,312,310,303,300,297};
static const u32 cannon_dock_rows[42] = {0x000000,0x006F00,0x01EF00,0x05EF00,0x07FF00,0x02FF00,0x00FF00,0x00FE00,0x000E00,0x000C00,0x001800,0x000000,0x001800,0x001800,0x001800,0x001800,0x001800,0x001800,0x001800,0x001800,0x001800,0x001C00,0x003E00,0x007F00,0x007F00,0x007F80,0x007F80,0x005F00,0x003F00,0x003E00,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000,0x000000};

static u8 cannon_mark_valid = 0;
static f32 cannon_mark_x, cannon_mark_y, cannon_mark_z;

extern f32 func_global_asm_8062A850(void);

static f32 cannon_wall_distance(s32 yaw) {
    s32 n = (s32)(sizeof(cannon_wall_yaw) / sizeof(cannon_wall_yaw[0]));
    s32 i, y0, y1;
    f32 d0, d1;

    yaw &= 0xFFF;
    for (i = 0; i < n - 1; i++) {
        if (yaw <= cannon_wall_yaw[i + 1]) {
            break;
        }
    }
    if (yaw < cannon_wall_yaw[0]) {
        y0 = cannon_wall_yaw[n - 1] - 4096;
        y1 = cannon_wall_yaw[0];
        d0 = cannon_wall_dist[n - 1];
        d1 = cannon_wall_dist[0];
    } else if (i >= n - 1) {
        y0 = cannon_wall_yaw[n - 1];
        y1 = cannon_wall_yaw[0] + 4096;
        d0 = cannon_wall_dist[n - 1];
        d1 = cannon_wall_dist[0];
    } else {
        y0 = cannon_wall_yaw[i];
        y1 = cannon_wall_yaw[i + 1];
        d0 = cannon_wall_dist[i];
        d1 = cannon_wall_dist[i + 1];
    }
    if (y1 == y0) {
        return d0;
    }
    return d0 + (d1 - d0) * (f32)(yaw - y0) / (f32)(y1 - y0);
}

static u8 cannon_over_dock(f32 x, f32 z) {
    s32 cx = (s32)((x - CANNON_DOCK_X0) / CANNON_DOCK_CELL);
    s32 cz = (s32)((z - CANNON_DOCK_Z0) / CANNON_DOCK_CELL);

    if (x < CANNON_DOCK_X0 || z < CANNON_DOCK_Z0 || cx >= 24 || cz >= 42) {
        return 0;
    }
    return (cannon_dock_rows[cz] >> cx) & 1;
}

static void cannon_mark_predict(f32 x, f32 y, f32 z, s16 yaw, f32 pitch_deg) {
    f32 fwd = func_global_asm_80612D10(pitch_deg) * D_global_asm_8074E808;
    f32 vy = func_global_asm_80612D1C(pitch_deg) * D_global_asm_8074E808;
    f32 sx = func_global_asm_80612794(yaw) * fwd * CANNON_STEP_SCALE;
    f32 sz = func_global_asm_80612790(yaw) * fwd * CANNON_STEP_SCALE;
    f32 wall = cannon_wall_distance(yaw);
    s32 i;

    cannon_mark_valid = 0;
    for (i = 0; i < CANNON_MAX_STEPS; i++) {
        f32 nx = x + sx;
        f32 ny = y + vy * CANNON_STEP_SCALE;
        f32 nz = z + sz;
        f32 t = 1.0f;
        f32 dx = nx - CANNON_MUZZLE_X, dz = nz - CANNON_MUZZLE_Z;
        f32 hd = _sqrtf(dx * dx + dz * dz);
        u8 hit = 0;

        if (hd >= wall) {
            f32 ox = x - CANNON_MUZZLE_X, oz = z - CANNON_MUZZLE_Z;
            f32 hd0 = _sqrtf(ox * ox + oz * oz);
            t = (hd > hd0) ? (wall - hd0) / (hd - hd0) : 1.0f;
            if (t < 0.0f) {
                t = 0.0f;
            }
            hit = 1;
        }
        if (ny <= CANNON_DOCK_Y && y > CANNON_DOCK_Y && cannon_over_dock(nx, nz)) {
            f32 td = (y - CANNON_DOCK_Y) / (y - ny);
            if (!hit || td < t) {
                t = td;
            }
            hit = 1;
        }
        if (ny <= CANNON_WATER_SURFACE_Y) {
            f32 ty = (y - CANNON_WATER_SURFACE_Y) / (y - ny);
            if (!hit || ty < t) {
                t = ty;
            }
            hit = 1;
        }
        if (hit) {
            cannon_mark_x = x + (nx - x) * t;
            cannon_mark_y = y + (ny - y) * t;
            cannon_mark_z = z + (nz - z) * t;
            cannon_mark_valid = 1;
            return;
        }
        x = nx;
        y = ny;
        z = nz;
        vy -= CANNON_GRAVITY;
        if (vy < CANNON_TERMINAL) {
            vy = CANNON_TERMINAL;
        }
    }
}

// The marker, in the cannon's 2D overlay: the world point through the
// camera (eye, focus, up, vertical field of view, aspect) to the 320x240 grid
// the cannon's own crosshair (texture 0x38) sits on.
static Gfx *cannon_mark_overlay(Gfx *dl, Actor *arg1) {
    CharacterChange *cc = character_change_array;
    // The camera the scene is drawn from: func_global_asm_8062BF24 hands the
    // renderer unk21C..224 as the eye and unk234..23C as the target.
    f32 ex = cc->unk21C, ey = cc->unk220, ez = cc->unk224;
    f32 fx = cc->unk234 - ex, fy = cc->unk238 - ey, fz = cc->unk23C - ez;
    f32 px = cannon_mark_x - ex, py = cannon_mark_y - ey, pz = cannon_mark_z - ez;
    f32 flen, rx, rz, rlen, ux, uy, uz, depth, side, up, half_h, half_w, sx, sy;

    if (!cannon_mark_valid) {
        return dl;
    }
    flen = _sqrtf(fx * fx + fy * fy + fz * fz);
    if (flen < 0.001f) {
        return dl;
    }
    fx /= flen; fy /= flen; fz /= flen;
    // right = forward x world up, then the camera's up = right x forward
    rx = -fz; rz = fx;
    rlen = _sqrtf(rx * rx + rz * rz);
    if (rlen < 0.001f) {
        return dl;
    }
    rx /= rlen; rz /= rlen;
    ux = -fy * rz; uy = rz * fx - rx * fz; uz = rx * fy;
    depth = px * fx + py * fy + pz * fz;
    if (depth < 1.0f) {
        return dl;
    }
    side = px * rx + pz * rz;
    up = px * ux + py * uy + pz * uz;
    // The field of view is in degrees; the game's sine and cosine (80612D1C, 80612D10) take radians.
    half_h = func_global_asm_80612D1C(cc->unk28C * 0.5f * 0.017453292f) / func_global_asm_80612D10(cc->unk28C * 0.5f * 0.017453292f);
    half_w = half_h * cc->unk280 * func_global_asm_8062A850();
    sx = 160.0f + (side / (depth * half_w)) * 160.0f;
    sy = 120.0f - (up / (depth * half_h)) * 120.0f;
    if (sx < 0.0f || sx > 320.0f || sy < 0.0f || sy > 240.0f) {
        return dl;
    }
    dl = func_global_asm_806FEDB0(dl, arg1->PaaD->unk1A4);
    // A small dot: a 5x5 black square under a 3x3 yellow one, as fill rectangles.
    gDPPipeSync(dl++);
    gDPSetRenderMode(dl++, G_RM_NOOP, G_RM_NOOP2);
    gDPSetCycleType(dl++, G_CYC_FILL);
    gDPSetFillColor(dl++, 0x00010001);
    gDPFillRectangle(dl++, (s32)sx - 2, (s32)sy - 2, (s32)sx + 2, (s32)sy + 2);
    gDPPipeSync(dl++);
    gDPSetFillColor(dl++, 0xFFC1FFC1);
    gDPFillRectangle(dl++, (s32)sx - 1, (s32)sy - 1, (s32)sx + 1, (s32)sy + 1);
    gDPPipeSync(dl++);
    gDPSetCycleType(dl++, G_CYC_1CYCLE);
    return dl;
}

RECOMP_PATCH void func_global_asm_806822FC(void) {
    CannonGameAAD *temp_s1;
    Actor* sp58;
    f32 sp54;
    s32 i;
    f32 temp_f18;
    u8 sp4B;
    u8 sp4A;
    s32 pad[3];
    s32 stick_x, stick_y;

    temp_s1 = gCurrentActorPointer->AAD_as_array[0];
    sp4B = 0;
    sp4A = 0;
    if (!(gCurrentActorPointer->object_properties_bitfield & 0x10)) {
        gCurrentActorPointer->unk132 = 1;
        temp_s1->unk2 = 0U;
        temp_s1->unk8 = 0;
        temp_s1->unk1 = 0U;
        temp_s1->unk3 = 0U;
    }
    if ((gCurrentActorPointer->control_state == 2) || (gCurrentActorPointer->control_state == 3)) {
        stick_x = D_global_asm_807FD610[0].unk2E;
        stick_y = D_global_asm_807FD610[0].unk2F;
        getStickPosition(&stick_x, &stick_y);
        sp58 = temp_s1->unk4->PaaD->unk104;
        temp_s1->unk8 -= ((stick_x * 0.08 * D_global_asm_8074E7F8 * 4096.0) / 360.0);
#ifdef DK64_3DS
        temp_s1->unk8 -= gyro_yaw_units(gyro_turn_deg * D_global_asm_8074E7F8, &gyro_yaw_rest_cannon);
#endif
        temp_s1->unk8 &= 0xFFF;
        sp54 = func_global_asm_80612794(temp_s1->unk8) * D_global_asm_8074E7F4;
        temp_f18 = func_global_asm_80612790(temp_s1->unk8) * D_global_asm_8074E7F4;
        D_global_asm_8074E804 -= (stick_y * 0.04 * D_global_asm_8074E800);
#ifdef DK64_3DS
        if (gyro_look_down_deg != 0.0f) {
            // The look point is D_global_asm_8074E7F4 ahead and D_global_asm_8074E804 over the eye.
            D_global_asm_8074E804 = aim_3ds_raise(D_global_asm_8074E804, D_global_asm_8074E7F4,
                -gyro_look_down_deg * D_global_asm_8074E7F8);
        }
#endif
        if (D_global_asm_8074E804 > 50.0) {
            D_global_asm_8074E804 = 50.0f;
        }
        if (D_global_asm_8074E804 < -50.0) {
            D_global_asm_8074E804 = -50.0f;
        }
        func_global_asm_8061C2F0(sp58,
            gCurrentActorPointer->x_position,
            gCurrentActorPointer->y_position + D_global_asm_8074E7FC,
            gCurrentActorPointer->z_position,
            gCurrentActorPointer->x_position + sp54,
            gCurrentActorPointer->y_position + D_global_asm_8074E7FC + D_global_asm_8074E804,
            gCurrentActorPointer->z_position + temp_f18,
            0U
        );
        if (func_global_asm_8061CB50() == 0) {
            addActorToTextOverlayRenderArray(func_global_asm_806FF01C, gPlayerPointer, 3U);
            addActorToTextOverlayRenderArray(func_global_asm_806FEF7C, gPlayerPointer, 3U);
            if (recomp_get_cannon_wall_marker()) {
                CharacterChange *cc = character_change_array;
                // the launch pitch the shot would get (the firing code below)
                cannon_mark_predict(1311.96f, 1630.50f, 3022.11f, temp_s1->unk8,
                    func_global_asm_80611BB4(cc->look_at_at_y - cc->look_at_eye[1],
                        _sqrtf(SQ(cc->look_at_at_x - cc->look_at_eye[0]) + SQ(cc->look_at_at_z - cc->look_at_eye[2]))));
                addActorToTextOverlayRenderArray(cannon_mark_overlay, gPlayerPointer, 3U);
            }
        }
        func_global_asm_8066E6C8(gCurrentActorPointer, 0, 0U);
    } else {
        func_global_asm_8066E6C8(gCurrentActorPointer, 0, 1U);
    }
    if (temp_s1->unk2) {
        addActorToTextOverlayRenderArray(func_global_asm_8068DAF4, temp_s1, 3U);
    }
    if ((gCurrentActorPointer->unk11C) && (temp_s1->unk2) && (gCurrentActorPointer->unk11C->control_state == 5) && (temp_s1->unk1 == 0)) {
        temp_s1->unk1 = 0x1EU;
    }
    if (temp_s1->unk1) {
        temp_s1->unk1--;
        if (temp_s1->unk1 == 0) {
            sp4B = 1;
        }
    }
    for (i = 0; i < D_global_asm_807FBB70.unk254; i++) {
        if (D_global_asm_807FBB70.unk258[i] == 1) {
            temp_s1->unk3 = 1U;
            sp4A = temp_s1->unk3;
        }
    }
    if ((sp4B) || (sp4A)) {
        temp_s1->unk2 = 0U;
        if ((gCurrentActorPointer->control_state == 2) || (gCurrentActorPointer->control_state == 3)) {
            gCurrentActorPointer->control_state = 3;
        } else {
            gCurrentActorPointer->control_state = 0;
            gCurrentActorPointer->noclip_byte = 2;
        }
        if (gCurrentActorPointer->unk11C) {
            deleteActor(gCurrentActorPointer->unk11C);
            gCurrentActorPointer->unk11C = NULL;
        }
        if (sp4B) {
            func_global_asm_8063DA40(0x30, 0);
            func_global_asm_8063DA40(0x2F, 0);
            func_global_asm_8063DA40(0x31, 0);
        }
    }
    switch (gCurrentActorPointer->control_state) {
        case 0:
            gCurrentActorPointer->unk132 = 1;
            if ((D_global_asm_807FBB70.unk200 == 5) && (temp_s1->unk3 == 0)) {
                gCurrentActorPointer->control_state = 1;
                gCurrentActorPointer->unk132 = 2;
            }
            break;
        case 1:
            if (D_global_asm_807FBB70.unk200 == 4) {
                gCurrentActorPointer->control_state = 2;
                temp_s1->unk0 = 6U;
                temp_s1->unk4 = (Actor* ) D_global_asm_807FBB70.unk1FC;
                if (temp_s1->unk2 == 0) {
                    func_global_asm_8063DA40(0x30, 0xA);
                    temp_s1->unk2 = 1U;
                    func_global_asm_806A2A10(0xC8, 0x20, D_global_asm_8074E810);
                    func_global_asm_806A2B08(gLastSpawnedActor);
                    gCurrentActorPointer->object_properties_bitfield |= 0x200000;
                }
                gCurrentActorPointer->object_properties_bitfield &= ~4;
                gCurrentActorPointer->noclip_byte = 1;
            }
            break;
        case 2:
            if ((D_global_asm_807FD610[0].unk2C & 0x2000) && (!func_global_asm_8067ACDC(gCurrentActorPointer, 4U, NULL)) && (temp_s1->unk0)) {
                f32 temp_f0_3;
                f32 sp34;
                
                func_global_asm_806907F0(gCurrentActorPointer->position.f[0], gCurrentActorPointer->position.f[1] + D_global_asm_8074E7FC, gCurrentActorPointer->position.f[2]);
                temp_f0_3 = func_global_asm_80611BB4(
                    character_change_array->look_at_at_y - character_change_array->look_at_eye[1],
                    _sqrtf(
                        SQ(character_change_array->look_at_at_x - character_change_array->look_at_eye[0]) +
                        SQ(character_change_array->look_at_at_z - character_change_array->look_at_eye[2]) 
                    )
                );
                sp34 = func_global_asm_80612D1C(temp_f0_3) * D_global_asm_8074E808;
                func_global_asm_8069084C(0x4A, 0, 0.6f, temp_s1->unk8, func_global_asm_80612D10(temp_f0_3) * D_global_asm_8074E808, sp34, gCurrentActorPointer);
                playSoundAtActorPosition(gCurrentActorPointer, 0x17, 0xFFU, 0x7F, 0x19U);
                temp_s1->unk0--;
                if (temp_s1->unk0 == 0) {
                    gCurrentActorPointer->control_state = 3;
                }
            }
            break;
        case 3:
            if (!func_global_asm_8067ACDC(gCurrentActorPointer, 4U, NULL)) {
                func_global_asm_80679200(temp_s1->unk4, gCurrentActorPointer, 0x40, 1U, 0, NULL);
                func_global_asm_8067A70C(gCurrentActorPointer, temp_s1->unk4, gCurrentActorPointer->position.f[0], gCurrentActorPointer->position.f[1], gCurrentActorPointer->position.f[2] - 42.0f, 2U, 1U);
                temp_s1->unk4->object_properties_bitfield &= ~8;
                func_global_asm_806CFF9C(temp_s1->unk4);
                gCurrentActorPointer->object_properties_bitfield |= 4;
                gCurrentActorPointer->control_state = 0;
                gCurrentActorPointer->noclip_byte = 2;
            }
            break;
    }
    renderActor(gCurrentActorPointer, 0U);
}


Gfx *func_menu_8002F980(Gfx *, MenuAdditionalActorData *, u8 **, s8, s32 *, s32, f32 *, f32, s32);
s32 func_menu_800317E8(MenuAdditionalActorData *arg0, f32 arg1, f32 arg2, f32 *arg3, f32 *arg4, s32 arg5, s8 arg6, f32 arg7);
Gfx* printStyledText(Gfx* dl, s16 style, s16 x, s16 y, u8* string, u32 extraBitfield);
void func_menu_8002FD38(MenuAdditionalActorData*, s32, s32);
void func_menu_8002FC1C(Actor *, MenuAdditionalActorData *, s32);
void func_menu_8002FE08(MenuAdditionalActorData*, s32);
void func_global_asm_8060DEA8(void);
extern s8 D_global_asm_8074583C;
extern s8 D_global_asm_80745840;
extern s8 D_global_asm_80745844;
extern s16 D_menu_80033674;
extern u32 global_properties_bitfield;
extern u8 **label_string_pointer_array;

// @recomp: Sound DL
RECOMP_PATCH Gfx *func_menu_8002D520(Actor *arg0, Gfx *dl) {
    MenuAdditionalActorData *MaaD = arg0->MaaD;
    s32 sp60;
    s8 pad[4];
    f32 sp58;
    f32 sp54;
    f32 sp50;
    s16 pad4;
    s16 temp_f10;
    s8 pad3[2];
    s8 var_v0;
    char sp40[4];

    global_properties_bitfield &= ~0x10;
    func_menu_800317E8(MaaD, 160.0f, 20.0f, &sp58, &sp54, 2, 0, 1.5f);
    dl = printStyledText(dl, 1, 0x280, sp54 * 4.0f, label_string_pointer_array[32], 0x81U);
    dl = func_menu_8002F980(dl, MaaD, &label_string_pointer_array[33], 4, &sp60, 1, &sp50, 80.0f, -1);
    D_menu_80033674 = 0x3E8;
    func_menu_800317E8(MaaD, 160.0f, 150.0f, &sp58, &sp54, 2, 0, 1.5f);
    temp_f10 = sp54 * 4.0f;
    sp58 = (sp58 - sp50) * 4.0f;
    switch (sp60) {
        case 0:
            dl = printStyledText(dl, 1, sp58, temp_f10, label_string_pointer_array[D_global_asm_80745844 + 37], 0x81U);
            break;
        // case 1:
        // case 2:
        //     dl = printStyledText(dl, 1, sp58, temp_f10, label_string_pointer_array[40], 0x81U);
        //     var_v0 = sp60 == 1 ? D_global_asm_8074583C : D_global_asm_80745840;
        //     _sprintf(sp40, "%d", (var_v0 + 1) >> 1);
        //     dl = printStyledText(dl, 1, sp58, temp_f10 + 0x78, &sp40, 0x81U);
        //     break;
        // case 3:
        //     D_menu_80033674 = 0;
        //     break;
    }
    return dl;
}

extern s16 D_menu_80033670;
extern s8 D_global_asm_8074583C;
extern s8 D_global_asm_80745840;
extern s8 D_global_asm_80745844;

void func_global_asm_8060A398(s32);
void func_menu_80027E10(void);
void func_menu_8002907C(void);
void func_global_asm_8060C648(s32 arg0, u8 arg1, u8 arg2, u8 fileIndex, u32 arg4);

// @recomp: Sound screen code
RECOMP_PATCH void func_menu_8002CFA4(Actor *arg0, s32 arg1) {
    MenuAdditionalActorData *MaaD = arg0->MaaD;
    s8 sp23 = FALSE;

    func_menu_8002907C();
    if (MaaD->unk0 == 0.0f) {
        if (MaaD->unk4 == 0.0f) {
            switch (MaaD->unk17) {
                case 0:
                    if (!(D_menu_80033670 & 0x10) && (arg1 & 0x10)) {
                        D_global_asm_80745844++;
                        if (D_global_asm_80745844 > 2) {
                            D_global_asm_80745844 = 0;
                        }
                        sp23 = TRUE;
                    } else if (!(D_menu_80033670 & 0x20) && (arg1 & 0x20)) {
                        D_global_asm_80745844--;
                        if (D_global_asm_80745844 < 0) {
                            D_global_asm_80745844 = 2;
                        }
                        sp23 = TRUE;
                    }
                    if (sp23) {
                        func_menu_80027E10();
                    }
                    break;
                // case 1:
                //     if (arg1 & 0x10) {
                //         D_global_asm_8074583C++;
                //         playSound(0x2A0, 0x7FFF, 63.0f, 1.0f, 0, 0);
                //         if (D_global_asm_8074583C > 0x28) {
                //             D_global_asm_8074583C = 0x28;
                //         }
                //     } else if (arg1 & 0x20) {
                //         D_global_asm_8074583C--;
                //         playSound(0x2A0, 0x7FFF, 63.0f, 1.0f, 0, 0);
                //         if (D_global_asm_8074583C < 0) {
                //             D_global_asm_8074583C = 0;
                //         }
                //     }
                //     func_global_asm_80737B58(0, ((D_global_asm_8074583C * 0x61A8) / 40));
                //     func_global_asm_80737B58(1, ((D_global_asm_8074583C * 0x61A8) / 40));
                //     func_global_asm_80737B58(2, ((D_global_asm_8074583C * 0x61A8) / 40));
                //     func_global_asm_80737B58(3, ((D_global_asm_8074583C * 0x61A8) / 40));
                //     break;
                // case 2:
                //     if (arg1 & 0x10) {
                //         D_global_asm_80745840++;
                //         if (D_global_asm_80745840 >= 0x29) {
                //             D_global_asm_80745840 = 0x28;
                //         }
                //     } else if (arg1 & 0x20) {
                //         D_global_asm_80745840--;
                //         if (D_global_asm_80745840 < 0) {
                //             D_global_asm_80745840 = 0;
                //         }
                //     }
                //     func_global_asm_8060A398(0);
                //     func_global_asm_8060A398(2);
                //     break;
                // case 3:
                //     if (arg1 & 0x100) {
                //         D_global_asm_80745844 = 0;
                //         D_global_asm_8074583C = 0x28;
                //         D_global_asm_80745840 = 0x28;
                //         func_global_asm_80737B58(0, ((D_global_asm_8074583C * 0x61A8) / 40));
                //         func_global_asm_80737B58(1, ((D_global_asm_8074583C * 0x61A8) / 40));
                //         func_global_asm_80737B58(2, ((D_global_asm_8074583C * 0x61A8) / 40));
                //         func_global_asm_80737B58(3, ((D_global_asm_8074583C * 0x61A8) / 40));
                //         func_global_asm_8060A398(0);
                //         func_global_asm_8060A398(2);
                //         sp23 = 1;
                //         func_menu_80027E10();
                //     }
                //     break;
            }
            if (arg1 & 2) {
                if (func_global_asm_8060C6B8(0x1E, 0, 0, 0) != D_global_asm_80745844) {
                    func_global_asm_8060C648(0x1E, 0, 0, 0, D_global_asm_80745844);
                    func_global_asm_8060DEA8();
                }
                playSound(0x2C9, 0x7FFF, 63.0f, 1.0f, 0, 0);
                MaaD->unk16 = 0;
                MaaD->unk13 = 1;
            } else {
                func_menu_8002FD38(MaaD, 1, arg1);  // @recomp: Change to 1 option
            }
        }
        func_menu_8002FE08(MaaD, 1);  // @recomp: Change to 1 option
    }
    func_menu_8002FC1C(arg0, MaaD, 1);
    if (sp23) {
        playSound(0x74, 0x7FFF, 63.0f, 1.0f, 0, 0);
    }
}

extern s16 D_menu_80033674;
void func_global_asm_8060C8AC(u8 arg0);

// @recomp: Options DL
RECOMP_PATCH Gfx *func_menu_8002DBDC(Actor *arg0, Gfx *dl) {
    MenuAdditionalActorData *aaD;
    u32 sp68;
    f32 x;
    f32 sp60;
    f32 sp5C;
    s32 pad6;
    s16 y;
    s32 pad;
    s32 pad2;
    s32 pad3;
    s32 pad4;
    s32 pad5;
    s32 pad7;

    aaD = arg0->additional_actor_data;
    global_properties_bitfield &= ~0x10;
    func_menu_800317E8(aaD, 160.0f, 20.0f, &x, &sp60, 1, 0, 1.5f);
    dl = printStyledText(dl, 1, 640, sp60 * 4.0f, label_string_pointer_array[41], 0x81);
    dl = func_menu_8002F980(dl, aaD, &label_string_pointer_array[44], 1, &sp68, 1, &sp5C, 80.0f, -1);
    D_menu_80033674 = 1000;
    func_menu_800317E8(aaD, 160.0f, 150.0f, &x, &sp60, 2, 0, 1.5f);
    y = sp60 * 4.0f;
    x = (x - sp5C) * 4.0f;
    switch (sp68) {
        // case 0:
        //     dl = printStyledText(dl, 1, x, y + 64, label_string_pointer_array[47 + widescreen_enabled], 0x81);
        //     break;
        // case 1:
        //     dl = printStyledText(dl, 1, x, y + 64, label_string_pointer_array[49 + story_skip], 0x81);
        //     break;
        case 0:  // @recomp: Isolate to just resetting highscores
            D_menu_80033674 = 0;
            break;
        // case 3:
        //     dl = printStyledText(dl, 1, x, y + 64, label_string_pointer_array[52 + D_global_asm_80744530], 0x81);
        //     break;
        // case 4:
        //     dl = printStyledText(dl, 1, x, y + 64, label_string_pointer_array[51], 0x81);
        //     break;
    }
    return dl;
}

// @recomp: Options Code
extern u8 D_global_asm_80744530;
extern s16 D_global_asm_80744544;
extern u8 D_global_asm_807550C8;

RECOMP_PATCH void func_menu_8002D8AC(Actor *arg0, s32 arg1) {
    MenuAdditionalActorData *aaD;
    s8 optionChanged;
    s32 i;

    aaD = arg0->MaaD;
    optionChanged = FALSE;
    if (aaD->unk0 == 0.0f) {
        if (aaD->unk4 == 0.0f) {
            switch (aaD->unk17) {
                // case 0:
                //     if ((arg1 & 0x30) && !(D_menu_80033670 & 0x30)) {
                //         widescreen_enabled = 1 - widescreen_enabled;
                //         optionChanged = TRUE;
                //     }
                //     break;
                // case 1:
                //     if ((arg1 & 0x30) && !(D_menu_80033670 & 0x30)) {
                //         story_skip = 1 - story_skip;
                //         optionChanged = TRUE;
                //     }
                //     break;
                case 0:
                    if (arg1 & 0x100) {
                        func_global_asm_8060C8AC(0xFF);
                        playSound(0x23C, 0x7FFF, 63.0f, 1.0f, 0, 0);
                    }
                    break;
                // case 3:
                //     if ((arg1 & 0x30) && !(D_menu_80033670 & 0x30)) {
                //         D_global_asm_80744530 = 1 - D_global_asm_80744530;
                //         optionChanged = TRUE;
                //     }
                //     break;
                // case 4:
                //     if ((arg1 & 0x10) && !(D_menu_80033670 & 0x10)) {
                //         D_global_asm_807550C8++;
                //         optionChanged = TRUE;
                //     }
                //     if ((arg1 & 0x20) && !(D_menu_80033670 & 0x20)) {
                //         D_global_asm_807550C8--;
                //         optionChanged = TRUE;
                //     }
                //     D_global_asm_807550C8 &= 3;
                //     if (optionChanged) {
                //         for (i = 0; i < 101; i++) {
                //             func_global_asm_8061134C((label_string_pointer_array[i]));
                //         }
                //         func_global_asm_8061134C(label_string_pointer_array);
                //         func_menu_800324CC();
                //     }
                //     break;
            }
            if (arg1 & 2) {
                func_global_asm_8060C648(0x1F, 0, 0, 0, D_global_asm_807550C8);
                func_global_asm_8060C648(0x20, 0, 0, 0, D_global_asm_80744530);
                func_global_asm_8060DEA8();
                playSound(0x2C9, 0x7FFF, 63.0f, 1.0f, 0, 0);
                aaD->unk16 = 0;
                aaD->unk13 = 1;
            } else {
                func_menu_8002FD38(aaD, 1, arg1);
            }
        }
        func_menu_8002FE08(aaD, 1);
    }
    func_menu_8002FC1C(arg0, aaD, 1);
    // if (newly_pressed_input_copy & (U_CBUTTONS | D_CBUTTONS)) {
    //     D_global_asm_80744544 ^= 0x100;
    // }
    if (optionChanged) {
        playSound(0x74, 0x7FFF, 63.0f, 1.0f, 0, 0);
    }
}

u8 temporary_flag_block[0xE];
u8 *getFlagBlockAddress(u8 flagType);
void func_global_asm_807311C4(s16 index);
RECOMP_PATCH u8 isFlagSet(s16 flagIndex, u8 flagType) { // TODO: Can we use the FlagTypes enum? Needs to be a u8 to match
    u8 *flagBlock;
    s16 flagByte;
    
    if ((flagIndex == 0x1C) && (flagType == FLAG_TYPE_GLOBAL)) {
        // Multiplayer enabled global flag
        if (!recomp_get_mp_enabled()) {
            return FALSE;
        }
    }
    recomp_on_flag_check(&flagIndex, &flagType);
    if (flagIndex == -1) {
        return 0;
    }
    switch (flagType) {
        case FLAG_TYPE_PERMANENT:
        case FLAG_TYPE_GLOBAL:
            flagBlock = getFlagBlockAddress(flagType);
            break;
        case FLAG_TYPE_TEMPORARY:
            flagBlock = temporary_flag_block;
    }
    flagByte = flagIndex >> 3;
    return flagBlock[flagByte] >> (s16)(flagIndex - flagByte * 8) & 1;
}

RECOMP_PATCH void setFlag(s16 flagIndex, u8 newValue, u8 flagType) {
    u8 *flagBlock;
    s16 flagByte;
    s32 sp2C; // This is load bearing, cannot remove

    recomp_on_flag_change(&flagIndex, &newValue, &flagType);
    if (flagIndex != -1) {
        switch (flagType) {
            case FLAG_TYPE_PERMANENT:
            case FLAG_TYPE_GLOBAL:
                flagBlock = getFlagBlockAddress(flagType);
                break;
            case FLAG_TYPE_TEMPORARY:
                flagBlock = temporary_flag_block;
                break;
        }
        flagByte = flagIndex >> 3;
        if (newValue) {
            flagBlock[flagByte] |= 1 << (s16)(flagIndex - (flagByte * 8));
        } else {
            flagBlock[flagByte] &= ~(1 << (s16)(flagIndex - (flagByte * 8)));
        }
        if (newValue && (flagType == FLAG_TYPE_PERMANENT)) {
            func_global_asm_807311C4(flagIndex);
        }
    }
}

RECOMP_PATCH void func_global_asm_80731030(void) { // clearTemporaryFlags()
    s32 flagIndex;
    
    for (flagIndex = 0; flagIndex != 0xE; flagIndex++) {
        temporary_flag_block[flagIndex] = 0;
    }
}