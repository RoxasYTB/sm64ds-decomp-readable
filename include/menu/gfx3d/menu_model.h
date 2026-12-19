#ifndef OV007_MODEL_H
#define OV007_MODEL_H

#include "base_types.h"
#include "engine/math/matrix_types.h"

struct ModelComponents;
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

typedef struct Ov007AnimPlayer {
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
    static Ov007AnimPlayer* create(void);
    void reset();
    void Start(int anim, int loop_mode, int frameCount, int start_frame, int speed);
    void Update();
#endif
} Ov007AnimPlayer;

#define OV007_MODEL_HALF_RATE_FILL 0x02
#define OV007_MODEL_CROSSFADE      0x04
#define OV007_MODEL_SKIP_TEXPAL    0x08

typedef struct Ov007Model {
    struct ModelComponents* model;

    union Matrix4x3* transforms;

    union Matrix4x3* next_transforms;
    void* blend_buffer;
    s32 num_bone_anims;
    struct BCAFile** bone_anims;
    Ov007AnimPlayer* bone_anim;
    s32 num_tex_srt_anims;
    struct BTAFile** tex_srt_anims;
    Ov007AnimPlayer* tex_srt_anim;
    s32 num_tex_seq_anims;
    struct BTPFile** tex_seq_anims;
    Ov007AnimPlayer* tex_seq_anim;
    Vector3 pos;
    Vector3 scale;
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    char pad_52[2];

    union Matrix4x3 matrix;

    s32* material_tex_params;
    Ov007AnimPlayer* blend_anim;

    s16 blend_frames;
    s16 blend_frame_count;
    char pad_90[4];

    s32 visible;

    s32 anim_tick;

    s32 flags;
} Ov007Model;

typedef char Ov007AnimPlayerSizeMustBe0x1c[sizeof(Ov007AnimPlayer) == 0x1c ? 1 : -1];
typedef char Ov007ModelSizeMustBe0xa0[sizeof(Ov007Model) == 0xa0 ? 1 : -1];

#endif
