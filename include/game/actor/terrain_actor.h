#ifndef DBGACTOR_C_H
#define DBGACTOR_C_H
#include "base_types.h"

struct daPly_c;
struct player_;

#include "game/game_common.h"

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"

struct dBgActor_c : dActor_c {
    dExtSimpleModel_c mModel;
    dBgW_KcMbg mMeshCollider;

    Matrix4x3 mClsnMat;

    u8 mMegaKnockback;
    u8 mMegaKnockbackTimer;

    virtual ~dBgActor_c() {}

    virtual void Kill();

    dBgActor_c();

    void KillByMegaChar(daPly_c &player_);
    void UpdateModelMatrixAboutPivot(int);
    void UpdateClsnPosAndRot();
    void UpdateModelPosAndRotY();

    int IsClsnInRange(fx32, fx32);
    int IsClsnInRangeOnScreen(fx32, fx32);

    int UpdateKillByMegaChar(s16 a, s16 b, s16 c, fx32 d);
};

typedef char dBgActor_c_size_must_be_0x320[sizeof(dBgActor_c) == 0x320 ? 1 : -1];

#endif
