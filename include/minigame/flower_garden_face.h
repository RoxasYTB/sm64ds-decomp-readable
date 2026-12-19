#ifndef FLOWERFACE_H
#define FLOWERFACE_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_animated.h"

struct FallingPetal {
    FallingPetal();
    ~FallingPetal();

    void set_model(BMDFile *model);
    void spawn(const VecFx32 *pos, const VecFx32 *vel);
    void Update();
    void Draw();
    void update_matrix();

    Vector3 m_pos;
    Vector3 m_vel;
    Vector3 m_accel;
    Vector3 m_axis;
    s32 m_rot[4];
    s32 m_active;
    dExtSimpleModel_c m_model;
    s16 m_life;
    u8 pad_96[0x2];
};

struct FlowerFace {
    typedef void (FlowerFace::*state_fn)();

    FlowerFace();
    ~FlowerFace();

    int Load();
    void Update();
    void Draw();
    void Reset();
    int is_idle();
    void play_idle();
    void play_petal_pulled();
    void state_pick();
    void play_like();
    void play_hate();
    void StateIdle();
    void state_like();
    void state_hate();

    void (FlowerFace::*m_state)();
    static const int PETAL_NUM = 22;
    FallingPetal m_petals[PETAL_NUM];

    dExtAnmModel_c m_model;
    ModelFile m_model_file;
    ModelFile m_petal_file;
    AnimFile m_wait_anim;

    AnimFile m_pick_anim;
    AnimFile m_like_anim;
    AnimFile m_hate_anim;
};

typedef char FallingPetalSizeMustBe0x98[sizeof(FallingPetal) == 0x98 ? 1 : -1];
typedef char FlowerFaceSizeMustBe0xdac[sizeof(FlowerFace) == 0xdac ? 1 : -1];

#endif
