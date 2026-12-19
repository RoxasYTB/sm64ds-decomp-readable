enum daObjSeesaw_c_AssetId {
    ASSET_OBJ_SEESAW_BMD = 0x048a,
    ASSET_OBJ_SEESAW_KCL = 0x048b,
    ASSET_B_SI_SO_BMD = 0x05a5,
    ASSET_B_SI_SO_KCL = 0x05a6,
    ASSET_KM1_SHISO_BMD = 0x0657,
    ASSET_KM1_SHISO_KCL = 0x0658,
    ASSET_KM2_YOKOSHISO_BMD = 0x066d,
    ASSET_KM2_YOKOSHISO_KCL = 0x066e,
    ASSET_KM3_SHISO_BMD = 0x0685,
    ASSET_KM3_SHISO_KCL = 0x0686,
    ASSET_KM3_YOKOSHISO_BMD = 0x0687,
    ASSET_KM3_YOKOSHISO_KCL = 0x0688,
    ASSET_RC_SHISO_BMD = 0x06ad,
    ASSET_RC_SHISO_KCL = 0x06ae
};

#pragma defer_codegen off

#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/platform/seesaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_SEESAW = 0x1c,
    ACTOR_BOMB_SEESAW = 0x27,
    ACTOR_RC_SEESAW = 0x80,
    ACTOR_KM1_SEESAW = 0x85,
    ACTOR_KM2_YOKOSEESAW = 0x8f,
    ACTOR_KM3_SEESAW = 0x95,
    ACTOR_KM3_YOKOSEESAW = 0x96,
    ACTOR_PLAYER = 0xbf
};

enum { kFlagOffScreen = 8 };

enum { kMaxPitch = 0x2000 };

enum { kMegaPoundScale = 0x2000 };

enum { kTiltSound = NCS_SE_SCL_BRIDGESLOPE };
#define SEESAW_WEIGHT_PARAM_MASK 3
#define SEESAW_SPRING_RATE 6
#define SEESAW_SPRING_DAMPING 3
#define SEESAW_SPRING_LIMIT 3
#define SEESAW_TILT_SOUND_SPEED 0xa
#define SEESAW_RISE_RATE 0xa3
#define SEESAW_FALL_RATE 0x51
#define SEESAW_VARIANT_KM1 2
#define SEESAW_VARIANT_KM2_YOKO 3
#define SEESAW_VARIANT_KM3 4
#define SEESAW_VARIANT_KM3_YOKO 5
#define SEESAW_VARIANT_RC 6

extern const int sSeesawWeightScales[4] = {0x1000, 0x800, 0x1800, 0x1000};

struct SeesawAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

extern SeesawAssets sSeesawAssets[7];

daObjSeesaw_c::~daObjSeesaw_c() {}

int daObjSeesaw_c::GetActorWeight(dActor_c *other) {
    int scale = sSeesawWeightScales[other->param1 & SEESAW_WEIGHT_PARAM_MASK];
    unsigned isPlayer = (other->actorID == ACTOR_PLAYER);
    if (isPlayer == 0)
        return scale;
    if (((daPly_c *)other)->mIsMega != 0)
        scale = kMegaPoundScale;
    return scale;
}

void daObjSeesaw_c::OnGroundPounded(dActor_c &other) {
    dActor_c *b = &other;
    Vector3 *bPos = &b->mPos;
    int dist = Vec3_Dist(&mPos, bPos);
    s16 angle = Vec3_HorzAngle(&mPos, bPos);
    int weight;
    s16 diff;

    mPoundedThisFrame = 1;
    weight = GetActorWeight(b);
    diff = AngleDiff(angle, mAngle.y);

    mAngle.x += (s16)(FX_MUL(FX_MUL(dist, weight), FX_CosIdx((u16)diff >> 4)) / 0x1000);
    if (mAngle.x > kMaxPitch)
        mAngle.x = kMaxPitch;
    if (mAngle.x < -kMaxPitch)
        mAngle.x = -kMaxPitch;
}

int daObjSeesaw_c::SpringAngle(short *angle, short *speed, int target, short thresh, short accel,
                               short mult) {
    short old = *angle;
    *angle += *speed;
    if (*angle == target ||
        ((*angle - target) * (old - target) < 0 && *speed > -thresh && *speed < thresh)) {
        *angle = target;
        *speed = 0;
        return 1;
    }
    if (*angle >= target)
        accel = -accel;
    if (*speed * accel < 0)
        accel *= mult;
    *speed += accel;
    return 0;
}

void daObjSeesaw_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjSeesaw_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sSeesawAssets[mVariant].modelFile->Release();
    sSeesawAssets[mVariant].clsnFile->Release();
    return 1;
}

int daObjSeesaw_c::Render() {
    mModel.Render(0);
    return 1;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

int daObjSeesaw_c::Behavior() {
    if (IsOffScreen(this)) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 1;
    }
    if (mPoundedThisFrame == 0) {
        SpringAngle(&mAngle.x, &mAngleXSpeed, 0, SEESAW_SPRING_RATE, SEESAW_SPRING_DAMPING, SEESAW_SPRING_LIMIT);
    }
    {
        int s = mAngleXSpeed;
        if (s < 0)
            s = (short)-s;
        if (s > SEESAW_TILT_SOUND_SPEED) {
            mTiltSound = Sound::PlayLong(mTiltSound, NCS_SEQARC_SCENE, kTiltSound, mCamSpacePos, 0);
        }
    }
    if (mAngle.x > kMaxPitch)
        mAngle.x = kMaxPitch;
    if (mAngle.x < -kMaxPitch)
        mAngle.x = -kMaxPitch;
    UpdateModelMatrix();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    mPoundedThisFrame = 0;
    return 1;
}

int daObjSeesaw_c::InitResources() {
    void *f;
    switch (actorID) {
    case ACTOR_SEESAW:
        mVariant = 0;
        break;
    case ACTOR_BOMB_SEESAW:
        mVariant = 1;
        break;
    case ACTOR_KM1_SEESAW:
        mVariant = SEESAW_VARIANT_KM1;
        break;
    case ACTOR_KM2_YOKOSEESAW:
        mVariant = SEESAW_VARIANT_KM2_YOKO;
        break;
    case ACTOR_KM3_SEESAW:
        mVariant = SEESAW_VARIANT_KM3;
        break;
    case ACTOR_KM3_YOKOSEESAW:
        mVariant = SEESAW_VARIANT_KM3_YOKO;
        break;
    case ACTOR_RC_SEESAW:
        mVariant = SEESAW_VARIANT_RC;
        break;
    }
    f = dExtSimpleModel_c::LoadFile(*sSeesawAssets[mVariant].modelFile);
    mModel.SetFile((BMD_File *)f, 1, -1);
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    {
        int i = mVariant;
        f = dBgW_Kc::LoadFile(*sSeesawAssets[i].clsnFile);
        mMeshCollider.SetFile((KCL_File *)f, mClsnMat, FX32_CONST(1.0), mAngle.y,
                              *sSeesawAssets[i].clps);
    }

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)&StoodOnCallback);
    return 1;
}

void daObjSeesaw_c::OnStoodOn(dActor_c *other) {
    Vector3 *op = &other->mPos;
    int dist = Vec3_Dist(&mPos, op);
    int ang = Vec3_HorzAngle(&mPos, op);
    mPoundedThisFrame = 1;
    int r = GetActorWeight(other);

    mAngle.x += mAngleXSpeed;
    int x = FX_MUL(dist, r);
    s16 d = (s16)AngleDiff(ang, mAngle.y);
    int y = FX_MUL(x, FX_CosIdx((u16)d >> 4));

    int acc;
    if (mAngleXSpeed * x < 0)
        acc = FX_MUL(y, SEESAW_RISE_RATE);
    else
        acc = FX_MUL(y, SEESAW_FALL_RATE);

    s16 dv = acc / 0x1000;
    mAngleXSpeed += dv;
    s16 lim = FX_MUL(r, FX32_CONST(50)) / FX32_CONST(1);
    if (mAngleXSpeed > lim)
        mAngleXSpeed = lim;
    if (mAngleXSpeed < -lim)
        mAngleXSpeed = -lim;
}

#pragma push
#pragma long_calls on
void daObjSeesaw_c::StoodOnCallback(void *collider, daObjSeesaw_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma pop

daObjSeesaw_c *daObjSeesaw_c_classInit_RC_SEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_KM3_YOKOSEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_KM3_SEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_KM2_YOKOSEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_KM1_SEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_BOMB_SEESAW() {
    return new daObjSeesaw_c();
}

daObjSeesaw_c *daObjSeesaw_c_classInit_SEESAW() {
    return new daObjSeesaw_c();
}

ModelFile gObjSeesawModelFile(ASSET_OBJ_SEESAW_BMD);
ModelFile gBSiSoModelFile(ASSET_B_SI_SO_BMD);
ModelFile gKm1ShisoModelFile(ASSET_KM1_SHISO_BMD);
ModelFile gKm2YokoshisoModelFile(ASSET_KM2_YOKOSHISO_BMD);
ModelFile gKm3ShisoModelFile(ASSET_KM3_SHISO_BMD);
ModelFile gKm3YokoshisoModelFile(ASSET_KM3_YOKOSHISO_BMD);
ModelFile gRcShisoModelFile(ASSET_RC_SHISO_BMD);
ClsnFile gObjSeesawCollisionFile(ASSET_OBJ_SEESAW_KCL);
ClsnFile gBSiSoCollisionFile(ASSET_B_SI_SO_KCL);
ClsnFile gKm1ShisoCollisionFile(ASSET_KM1_SHISO_KCL);
ClsnFile gKm2YokoshisoCollisionFile(ASSET_KM2_YOKOSHISO_KCL);
ClsnFile gKm3ShisoCollisionFile(ASSET_KM3_SHISO_KCL);
ClsnFile gKm3YokoshisoCollisionFile(ASSET_KM3_YOKOSHISO_KCL);
ClsnFile gRcShisoCollisionFile(ASSET_RC_SHISO_KCL);
