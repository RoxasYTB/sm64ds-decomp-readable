enum daObjFl_KomaU_c_AssetId { ASSET_FL_KOMA_U_BMD = 0x05f7, ASSET_FL_KOMA_U_KCL = 0x05f8 };

#include "engine/collision/surface_params.h"
#include "game/actors/object/lava_firebar.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define OBJ_FL_KOMA_U_NUM_COLLIDERS 8

#define OBJ_FL_KOMA_U_CLSN_SCALE 0x199
#define OBJ_FL_KOMA_U_FLAMES_PER_SIDE 4
#define OBJ_FL_KOMA_U_FLAME_SPACING 0x96000L
#define OBJ_FL_KOMA_U_FLAME_INNER 0x64000L

#define MFLAG_OFF_SCREEN 0x8

enum daObjFl_KomaU_c_ActorId {
    ACTOR_PLAYER = 191,
};

#pragma defer_codegen off

struct FileTable {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern const FileTable sFlKomaUFiles;

daObjFl_KomaU_c::~daObjFl_KomaU_c() {}

s32 daObjFl_KomaU_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sFlKomaUFiles.model->Release();
    sFlKomaUFiles.collision->Release();
    return 1;
}

s32 daObjFl_KomaU_c::Render() {
    mModel.Render(0);
    return 1;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

s32 daObjFl_KomaU_c::Behavior() {
    mAngle.y -= DEG(1.40625);

    if (IsOffScreen(this)) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 1;
    }

    UpdateModelPosAndRotY();
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);

    for (int i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++) {
        Vector3 in;
        Vector3 out;

        in.z = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        in.x = 0;
        in.y = 0;

        in.z = i < OBJ_FL_KOMA_U_FLAMES_PER_SIDE ? (i - OBJ_FL_KOMA_U_FLAMES_PER_SIDE) * OBJ_FL_KOMA_U_FLAME_SPACING - OBJ_FL_KOMA_U_FLAME_INNER : (i - (OBJ_FL_KOMA_U_FLAMES_PER_SIDE - 1)) * OBJ_FL_KOMA_U_FLAME_SPACING + OBJ_FL_KOMA_U_FLAME_INNER;

        MTX_MultVec43(&in, &gScratchMtx, &out);
        VEC_Add(&out, &mPos, &out);

        mColliders[i].pos = out;

        u32 id = mColliders[i].otherOwner;
        if (id != 0) {
            dActor_c *actor = dActor_c::FindWithID(id);
            if (actor != 0 && IsPlayerActor(actor))
                ((daPly_c *)actor)->Burn();
        }

        out.y += FX32_CONST(100);
        mParticleID[0][i] =
            Particle::System::New(mParticleID[0][i], kPtclFireBarA, out.x, out.y, out.z, 0, 0);
        mParticleID[1][i] =
            Particle::System::New(mParticleID[1][i], kPtclFireBarB, out.x, out.y, out.z, 0, 0);

        mColliders[i].Clear();
        mColliders[i].Update();
    }

    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjFl_KomaU_c::InitResources() {
    int i;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sFlKomaUFiles.model), 1, -1);
    for (i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++)
        mColliders[i].Init(mPos, FX32_CONST(75), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sFlKomaUFiles.collision), mClsnMat, OBJ_FL_KOMA_U_CLSN_SCALE,
                          mAngle.y, *sFlKomaUFiles.clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    return 1;
}

daObjFl_KomaU_c *daObjFl_KomaU_c_classInit() {
    return new daObjFl_KomaU_c();
}

ModelFile gFlKomaUModelFile(ASSET_FL_KOMA_U_BMD);
ClsnFile gFlKomaUCollisionFile(ASSET_FL_KOMA_U_KCL);

CLPS_Block sFlKomaUClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

extern const FileTable sFlKomaUFiles = {&gFlKomaUModelFile, &gFlKomaUCollisionFile,
                                              &sFlKomaUClpsBlock};
