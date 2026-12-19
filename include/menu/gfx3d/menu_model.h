#ifndef OV007_MODEL_H
#define OV007_MODEL_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

struct ModelParts;
struct BCAFile;
struct BTAFile;
struct BTPFile;

#define ANIM_STATE_PLAYING 0
#define ANIM_STATE_HELD    1
#define ANIM_STATE_STOPPED 2
#define ANIM_LOOP_ONCE      0
#define ANIM_LOOP_WRAP      1
#define ANIM_LOOP_PING_PONG 2
#define ANIM_SPEED_NORMAL   0x1000

typedef struct MenuAnimPlayer {
    s32 state;

    s32 loop_mode;

    s32 flags;

    volatile s16 anim;

    s16 prev_anim;
    u16 frame;
    u16 frameCount;

    s32 frame_pos;
    s32 speed;
#ifdef __cplusplus
    static MenuAnimPlayer* create(void);
    void reset();
    void kick_off(int anim, int loop_mode, int frameCount, int start_frame, int speed);
    void refresh_frame();
#endif
} MenuAnimPlayer;

#define OV007_MODEL_HALF_RATE_FILL 0x02
#define OV007_MODEL_CROSSFADE      0x04
#define OV007_MODEL_SKIP_TEXPAL    0x08

typedef struct MenuModel {
    struct ModelParts* model;

    union Mat4x3* transforms;

    union Mat4x3* next_transforms;
    void* blend_buffer;
    s32 num_bone_anims;
    struct BCAFile** bone_anims;
    MenuAnimPlayer* bone_anim;
    s32 num_tex_srt_anims;
    struct BTAFile** tex_srt_anims;
    MenuAnimPlayer* tex_srt_anim;
    s32 num_tex_seq_anims;
    struct BTPFile** tex_seq_anims;
    MenuAnimPlayer* tex_seq_anim;
    FxVec3 pos;
    FxVec3 scale;
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    char pad_52[2];

    union Mat4x3 matrix;

    s32* material_tex_params;
    MenuAnimPlayer* blend_anim;

    s16 blend_frames;
    s16 blend_frame_count;
    char pad_90[4];

    s32 visible;

    s32 anim_tick;

    s32 flags;
} MenuModel;

typedef char Ov007AnimPlayerSizeMustBe0x1c[sizeof(MenuAnimPlayer) == 0x1c ? 1 : -1];
typedef char Ov007ModelSizeMustBe0xa0[sizeof(MenuModel) == 0xa0 ? 1 : -1];

#endif
