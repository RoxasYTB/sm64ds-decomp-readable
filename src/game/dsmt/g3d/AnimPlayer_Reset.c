#include "Ov007Model.h"
#include "Ov007MenuMem.h"

extern void AnimPlayer_Reset(Ov007AnimPlayer *animPlayer);

/* Allocates an animation player and resets it (AnimPlayer_Reset). */
void *AnimPlayer_Create(void) {
    void *c = MenuMem_Alloc(0, sizeof(Ov007AnimPlayer));
    AnimPlayer_Reset(c);
    return c;
}

/* Frees an animation player (Model_Destroy, on model teardown).
 * Long-branch veneer: long_calls emits the pooled `ldr ip,[pc]; bx ip`
 * absolute tail-call; bracketed because the pragma is positional. */
#pragma long_calls on
void AnimPlayer_Free(void *animPlayer) {
    MenuMem_Free(animPlayer);
}
#pragma long_calls off

/* The 0x1c-byte animation player AnimPlayer_Create allocates and this
 * function resets. state, anim, frame and frameCount are named as in
 * Model_Update; the rest from AnimPlayer_Start (which starts an
 * animation) and AnimPlayer_Update (which ticks one). */
/* Resets a player: stopped (state 2), one-shot, no animation, at frame 0.
 */
void AnimPlayer_Reset(Ov007AnimPlayer *animPlayer) {
    animPlayer->state = ANIM_STATE_STOPPED;
    animPlayer->loopMode = 0;
    animPlayer->flags = 1;
    animPlayer->anim = -1;
    animPlayer->prevAnim = -1;
    animPlayer->frame = 0;
    animPlayer->frameCount = 0;
    animPlayer->framePos = 0;
    animPlayer->speed = 0;
}
