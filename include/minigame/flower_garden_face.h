#ifndef FLOWERFACE_H
#define FLOWERFACE_H

#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_animated.h"

struct DriftingPetal {
    DriftingPetal();
    ~DriftingPetal();

    void set_model(BMDFile* model);
    void spawn(const VecFx32* pos, const VecFx32* vel);
    void refresh_frame();
    void draw_self();
    void update_matrix();

    FxVec3 m_pos;
    FxVec3 m_vel;
    FxVec3 m_accel;
    FxVec3 m_axis;
    s32 m_rot[4];
    s32 m_active;
    dExtSimpleModel_c m_model;
    s16 m_life;
    u8 pad_96[0x2];
};

struct GardenFlowerFace {
    typedef void (GardenFlowerFace::*state_fn)();

    GardenFlowerFace();
    ~GardenFlowerFace();

    int load();
    void refresh_frame();
    void draw_self();
    void reset();
    int is_idle();
    void play_idle();
    void play_petal_pulled();
    void state_pick();
    void play_like();
    void play_hate();
    void run_idle();
    void state_like();
    void state_hate();

    void (GardenFlowerFace::*m_state)();
    static const int PETAL_NUM = 22;
    DriftingPetal m_petals[PETAL_NUM];

    dExtAnmModel_c m_model;
    ModelFileRef m_model_file;
    ModelFileRef m_petal_file;
    AnimationFileRef m_wait_anim;

    AnimationFileRef m_pick_anim;
    AnimationFileRef m_like_anim;
    AnimationFileRef m_hate_anim;
};

typedef char FallingPetalSizeMustBe0x98[sizeof(DriftingPetal) == 0x98 ? 1 : -1];
typedef char FlowerFaceSizeMustBe0xdac[sizeof(GardenFlowerFace) == 0xdac ? 1 : -1];

#endif
