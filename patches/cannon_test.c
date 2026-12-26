// Temporary, for testing the Galleon cannon's landing reticle on a save whose Chunky banana from the cannon game is
// already collected: the game then makes the cannonball inert (permanent flag 0x9A, see the ball's set-up in
// code_9DD70.c), so there is nothing to carry to the cannon. This keeps that ball live in Gloomy Galleon. Everything
// else the function does is the game's own. Removed once the reticle is settled.
#include "common_structs.h"

extern Maps current_map;
void func_global_asm_8066E6C8(Actor *arg0, s32 arg1, u8 arg2);

RECOMP_PATCH void func_global_asm_8068A2FC(Actor *actor) {
    if (actor->unk58 == ACTOR_CANNON_BALL && current_map == MAP_GALLEON) {
        return;
    }
    actor->shadow_opacity = 0;
    actor->object_properties_bitfield &= ~0x8000;
    actor->noclip_byte = 1;
    actor->unk138 = 0;
    actor->control_state = 0x63;
    func_global_asm_8066E6C8(actor, 0, 0);
}
