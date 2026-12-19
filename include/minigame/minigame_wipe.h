#ifndef DWIPE_C_H
#define DWIPE_C_H

#define WIPE_STATE_IDLE    0
#define WIPE_STATE_OPENING 1
#define WIPE_STATE_OPEN    2
#define WIPE_STATE_CLOSING 3
#define WIPE_STATE_CLOSED  4
#define WIPE_TYPE_STAR   0
#define WIPE_TYPE_FADE   1
#define WIPE_TYPE_CIRCLE 2
#define WIPE_STAR_FRAMES 45
#define WIPE_FRAMES      60
#include "engine/display/fader_color.h"

#ifdef __cplusplus
struct dWipe_c : dFdColor_c {
    u8  unused_flag;

    u8  needs_cleanup;
    s32 state;
    s32 type;

    s32 pending_type;
    s32 wipe_interp;
    s32 wipe_speed;
    s32 wipe_accel;

    u8 type_pending;

    dWipe_c();

    virtual ~dWipe_c();
    virtual void advance_fade();

    virtual int set_backward_time(u32 frames, u32);
    virtual int set_forward_time(u32 frames, u32);
    virtual int  is_at_start();
    virtual int  is_at_end();
    virtual int  is_between_start_and_end();
    virtual void set_to_end();
    virtual void set_to_start();

    int set_type(int type);
    void Reset();
    void build_circle_table();
    void build_star_table();
    void build_table();
    void enable_windows();
    void disable_windows();
};

typedef char DWipeCSizeMustBe0x2c[sizeof(dWipe_c) == 0x2c ? 1 : -1];

extern dWipe_c g_scene_wipe;
#endif

#endif
