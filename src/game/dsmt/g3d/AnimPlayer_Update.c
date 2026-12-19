#include "Ov007Model.h"

#define HIT_BELOW_START 1
#define HIT_PAST_END 2

/* Advances a player one tick. While playing, speed moves framePos; past
 * either end loopMode decides: one-shot stops, wrap jumps to the other end,
 * ping-pong negates speed and clamps. frame always follows framePos. */
void AnimPlayer_Update(Ov007AnimPlayer *animPlayer) {
    if (animPlayer->anim == -1)
        return;
    {
        int flags = animPlayer->flags;
        if ((flags & 1) == 0) {
            int last = (animPlayer->frameCount - 1) << 12;
            int hit = 0; /* 1 ran below 0, 2 ran past the last frame */
            switch (animPlayer->state) {
            case ANIM_STATE_PLAYING:
                animPlayer->framePos += animPlayer->speed;
                if (animPlayer->framePos > last)
                    hit = HIT_PAST_END;
                else if (animPlayer->framePos < 0)
                    hit = HIT_BELOW_START;
                break;
            case ANIM_STATE_HELD:
                break;
            case ANIM_STATE_STOPPED:
                break;
            }
            if (hit != 0) {
                switch (animPlayer->loopMode) {
                case ANIM_LOOP_ONCE:
                    animPlayer->state = ANIM_STATE_STOPPED;
                    break;
                case ANIM_LOOP_WRAP:
                    if (hit == HIT_BELOW_START)
                        hit = HIT_PAST_END;
                    else
                        hit = HIT_BELOW_START;
                    break;
                case ANIM_LOOP_PING_PONG:
                    animPlayer->speed *= -1;
                    break;
                }
                if (hit == HIT_BELOW_START)
                    last = 0;
                animPlayer->framePos = last;
            }
        } else {
            animPlayer->flags = flags & ~1;
        }
    }
    animPlayer->frame = animPlayer->framePos >> 12;
}
