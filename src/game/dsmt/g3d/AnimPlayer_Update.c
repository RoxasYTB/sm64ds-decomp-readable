#include "Ov007Model.h"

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
            case 0:
                animPlayer->framePos += animPlayer->speed;
                if (animPlayer->framePos > last)
                    hit = 2;
                else if (animPlayer->framePos < 0)
                    hit = 1;
                break;
            case 1:
                break;
            case 2:
                break;
            }
            if (hit != 0) {
                switch (animPlayer->loopMode) {
                case 0:
                    animPlayer->state = 2;
                    break;
                case 1:
                    if (hit == 1)
                        hit = 2;
                    else
                        hit = 1;
                    break;
                case 2:
                    animPlayer->speed *= -1;
                    break;
                }
                if (hit == 1)
                    last = 0;
                animPlayer->framePos = last;
            }
        } else {
            animPlayer->flags = flags & ~1;
        }
    }
    animPlayer->frame = animPlayer->framePos >> 12;
}
