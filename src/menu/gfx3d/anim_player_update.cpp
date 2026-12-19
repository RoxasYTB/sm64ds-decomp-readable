#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

#define HIT_BELOW_START 1
#define HIT_PAST_END 2

void MenuAnimPlayer::refresh_frame()
{
    if (anim == -1)
        return;
    {
        int flags = this->flags;
        if ((flags & 1) == 0) {
            int last = (frameCount - 1) << 12;
            int hit = 0;
            switch (state) {
                case ANIM_STATE_PLAYING:
                    frame_pos += speed;
                    if (frame_pos > last)
                        hit = HIT_PAST_END;
                    else if (frame_pos < 0)
                        hit = HIT_BELOW_START;
                    break;
                case ANIM_STATE_HELD:
                    break;
                case ANIM_STATE_STOPPED:
                    break;
            }
            if (hit != 0) {
                switch (loop_mode) {
                    case ANIM_LOOP_ONCE:
                        state = ANIM_STATE_STOPPED;
                        break;
                    case ANIM_LOOP_WRAP:
                        if (hit == HIT_BELOW_START)
                            hit = HIT_PAST_END;
                        else
                            hit = HIT_BELOW_START;
                        break;
                    case ANIM_LOOP_PING_PONG:
                        speed *= -1;
                        break;
                }
                if (hit == HIT_BELOW_START)
                    last = 0;
                frame_pos = last;
            }
        } else {
            this->flags = flags & ~1;
        }
    }
    frame = frame_pos >> 12;
}
