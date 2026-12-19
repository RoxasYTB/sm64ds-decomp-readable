enum daObjKey_c_AssetId {
    ASSET_KOOPA_KEY_BMD = 0x044d,
    ASSET_KOOPA_KEY_GET_BCA = 0x044e,
    ASSET_KOOPA_KEY_GET_DEMO_BCA = 0x044f,
    ASSET_KOOPA_KEY_OPEN_BCA = 0x0450,
    ASSET_KOOPA_KEY_W_GET_BCA = 0x0451,
    ASSET_LUIGI_KEY_BMD = 0x049c,
    ASSET_MARIO_KEY_BMD = 0x049d,
    ASSET_WARIO_KEY_BMD = 0x049e
};

#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "game/actors/item/key.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "menu/message/message_screen.h"
#include "msl/msl_core.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_KEY_STATE_FLY_TO_CENTER_STATE_TIMER_FRAMES_LIMIT 70
#define OBJ_KEY_STATE_STAR_JUMP_STATE_TIMER_FRAMES_LIMIT 30

#define OBJ_KEY_KIND_PARAM_MASK 7

#define OBJ_KEY_NUM_KINDS 8
#define OBJ_KEY_NUM_COLLECT_ANIMS 4
#define OBJ_KEY_BGM_DUCK_DIVISOR 15
#define OBJ_KEY_FLY_FRAMES 80
#define OBJ_KEY_TRAIL_OFFSET_SHIFT 3
#define OBJ_KEY_TRAIL_LIFT 13
#define OBJ_KEY_SAVE_FLAG_BIT_BASE 2
#pragma defer_codegen off

#define FLY_STEP_TAKE_CAMERA 0
#define FLY_STEP_FLY 1
#define FLY_STEP_BOUNCE 2
#define FLY_STEP_WAIT_TOUCH 3

#define JUMP_STEP_TAKE_CAMERA 0
#define JUMP_STEP_JUMP 1
#define JUMP_STEP_LAND 2
#define JUMP_STEP_RETURN_CAMERA 3
#define JUMP_STEP_WAIT_TOUCH 4
#define JUMP_STEP_COLLECTED 5

#define DROP_STEP_TAKE_CAMERA 0
#define DROP_STEP_FALL 1
#define DROP_STEP_WAIT_TOUCH 2

namespace Event { void SetBit(unsigned int bit); int ClearBit(unsigned int bit); }

namespace Sound {
void LoadAndSetMusic_Layer3(unsigned int musicId);
}

enum {
    ACTOR_OBJ_KEY = 0x11a,
    KEY_KIND_STAR = 7,
    ANIM_CARRY = 3,
    EVENT_KEY = 0x1d,
    FLAG_CAM_TAKEOVER = 0x4000000,
    FLAG_HIDE = 0x40000,
    HIT_PLAYER = 0x400000,
    CC_DISABLED = 1,
    FX_FALL = 0x81,
    FX_BURST_A = 0x82,
    FX_BURST_B = 0x83,
    SND_LAND = 0x36,
    SND_APPEAR = 0x57,
    MUSIC_KEY = 0x17,
    Y_LOOK = 0x64000,
    Y_SPARK = 0x1c000,
    Y_BONE = 0x48000,
    SPIN_FAST = 0x400,
    SPIN_STEP = 0x100,
    SCALE_STAR = 0x2000,
    SCALE_KEY = 0x3000,
    GRAVITY = -0x2000,
    TERMINAL_VY = -0x32000,
    POP_VY = 0x23000,
    STAR_CLSN_R = 0xa0000,
    KEY_CLSN_R = 0x48000,
    STAR_CC_H = 0xfa000,
    KEY_CC_H = 0x64000,
    CC_R = 0x50000,
    CC_FLAGS = 0x800003,
    CC_VULN = 0x8000,
    SHADOW_R = 0x96000,
    SHADOW_DEPTH = 0x3e8000,
    SHADOW_OPACITY = 15,
    BONE_Y_MUL = 35,
    ANIM_FLAGS = 0x40000000,
    ANIM_SPEED = 0x1000,
    JUMP_FRAMES = 30,
    JUMP_HEIGHT = 0x190000,
    JUMP_TARGET_Y = 0x64000,
    CAM_Y = 0x78000,
    LAND_Y = 0xa000,
    SND_FLY = 0x73,
    SND_BOUNCE = 0x74,
    FLY_VY = 0x50000,
    BOUNCE_VY = 0x41000,
    HOVER_Y = 0xc8000,
    CAM_STEP = 0x28000,
    FX_TRAIL_A = 0xb4,
    FX_TRAIL_B = 0xb5,
    FX_TRAIL_C = 0xb6
};

typedef void (daObjKey_c::*StateFunc)();

struct ObjKeyStateTable {
    StateFunc slots[8];

    u8 tailFill[0x14];

    ObjKeyStateTable()
    {
        slots[0] = &daObjKey_c::StateDrop;
        slots[1] = &daObjKey_c::StateDrop;
        slots[2] = &daObjKey_c::StateDrop;
        slots[3] = &daObjKey_c::StateStarJump;
        slots[4] = &daObjKey_c::StateDrop;
        slots[5] = &daObjKey_c::StateDrop;
        slots[6] = &daObjKey_c::StateDrop;
        slots[7] = &daObjKey_c::StateFlyToCenter;
    }
};

extern ObjKeyStateTable sKeyStates;

extern "C" {
extern dCamera_c *gCamera;
extern u32 gNextActorUpdateMask;
extern ModelFile *const sKeyModelFiles[];
extern AnimFile gPowerStarWaitAnimationFile;
extern AnimFile gKoopaKeyGetAnimationFile;
extern AnimFile gKoopaKeyGetDemoAnimationFile;
extern AnimFile gKoopaKeyOpenAnimationFile;
extern AnimFile gKoopaKeyWGetAnimationFile;
extern ModelFile gKoopaKeyModelFile;
extern ModelFile gLuigiKeyModelFile;
extern ModelFile gMarioKeyModelFile;
extern ModelFile gWarioKeyModelFile;
extern Vector3 sKeyStarColliderOffset;
extern VecFx32 sKeyColliderOffset;
extern ModelFile gPowerStarModelFile;
extern int gStageResourcesReady;
extern AnimFile *const sKeyAnimationFiles[];

extern int gMirrorLuigiRequest;
}
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);
extern void LoadKeyModels(int idx);

daObjKey_c::~daObjKey_c()
{
}

void daObjKey_c::AimArcTo(Vector3 *target, int height) {
    int dy = target->y - mPos.y;
    if (dy < 0)
        dy = -dy;
    {
        int s0 = cstd::sqrt(height);
        int s1 = cstd::sqrt(height + dy);
        int s2 = cstd::sqrt(height);
        dy = (s0 * JUMP_FRAMES) / (s1 + s2);
    }
    {
        int left = -(height << 1);
        int den = dy * dy;
        height = JUMP_FRAMES - dy;
        mVertAccel = left / den;
    }
    if (target->y >= mPos.y) {
        int a = mVertAccel;
        if (a < 0)
            a = -a;
        mSpeed.y = height * a;
    } else {
        int a = mVertAccel;
        if (a < 0)
            a = -a;
        mSpeed.y = (dy + 1) * a;
    }
    mTerminalVelocity = TERMINAL_VY;
    mHorzSpeed = Vec3_HorzDist(&mPos, target) / JUMP_FRAMES;
    mPrevAngle.y = Vec3_HorzAngle(&mPos, target);
}

void UnloadKeyModels(int kind) {
    if (kind >= OBJ_KEY_NUM_KINDS)
        return;
    gKeyModelFiles[kind]->Release();
    if (sKeyModelFiles[kind] == 0)
        return;
    sKeyModelFiles[kind]->Release();
}

void LoadKeyModels(int kind) {
    ModelFile *extra;
    if (kind >= OBJ_KEY_NUM_KINDS)
        return;
    dExtSimpleModel_c::LoadFile(*gKeyModelFiles[kind]);
    extra = sKeyModelFiles[kind];
    if (extra == 0)
        return;
    dExtSimpleModel_c::LoadFile(*extra);
}

void daObjKey_c::SetCollectAnim(int anim)
{
    if (anim == 0 || anim >= OBJ_KEY_NUM_COLLECT_ANIMS + 1) {
        mAnimID = 0;
        return;
    }
    mAnimID = anim;
    mAnmModel.SetAnim((BCA_File *)(sKeyAnimationFiles[anim]->filePtr), ANIM_FLAGS, ANIM_SPEED, 0);
}

void daObjKey_c::StateFlyToCenter()
{
    Vector3 v;
    Vector3 center1;
    Vector3 center2;
    dCamera_c *cam = gCamera;

    switch (mStep) {
    case FLY_STEP_TAKE_CAMERA:
        {
            Vector3 *lookAt;
            Vector3 *pos;
            Vector3 *camLookAt;
            mFlags |= FLAG_CAM_TAKEOVER;
            gNextActorUpdateMask |= FLAG_CAM_TAKEOVER;
            lookAt = &cam->lookAt;
            camLookAt = &mCamLookAt;
            mCamLookAt.x = lookAt->x;
            mCamLookAt.y = lookAt->y;
            mCamLookAt.z = lookAt->z;
            pos = &cam->pos;
            mSavedCamLookAt.x = camLookAt->x;
            mSavedCamLookAt.y = camLookAt->y;
            mSavedCamLookAt.z = camLookAt->z;
            mSavedCamPos.x = pos->x;
            mSavedCamPos.y = pos->y;
            mSavedCamPos.z = pos->z;
            cam->SetFlag_3();
            mStep++;
            Sound::ChangeMusicVolume(0, gMusicVolume / OBJ_KEY_BGM_DUCK_DIVISOR);
            break;
        }

    case FLY_STEP_FLY:
        {
        mStateTimer++;
        if (mStateTimer < OBJ_KEY_STATE_FLY_TO_CENTER_STATE_TIMER_FRAMES_LIMIT)
            break;
        mStep++;
        mStateTimer = 0;
        Sound::PlayBank3(SND_FLY, mCamSpacePos);
        center1.x = 0;
        center1.y = 0;
        center1.z = 0;
        mSpeed.y = FLY_VY;
        mHorzSpeed = Vec3_HorzDist(&mPos, &center1) / OBJ_KEY_FLY_FRAMES;
        mPrevAngle.y = Vec3_HorzAngle(&mPos, &center1);
        mBounceCount = 0;
        mVertAccel = GRAVITY;
        Message::EndTalk();
        break;
        }

    case FLY_STEP_BOUNCE:
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y = v.y + Y_LOOK;
        ApproachLinear(mCamLookAt, v, CAM_STEP);
        cam->SetLookAt(mCamLookAt);
        center2.x = 0;
        center2.y = 0;
        center2.z = 0;
        Vec3_ApproachHorz(&mPos, &center2, mHorzSpeed);
        if (mBounceCount == 0) {
            if (mSpeed.y < 0) {
                int floor = mHomePos.y;
                if (mPos.y < floor) {
                    mPos.y = floor;
                    mSpeed.y = BOUNCE_VY;
                    mHorzSpeed = 0;
                    mBounceCount++;
                    Sound::PlayBank3(SND_BOUNCE, mCamSpacePos);
                }
            }
        } else {
            if (mSpeed.y < 0) {
                int hover = mHomePos.y + HOVER_Y;
                if (mPos.y < hover) {
                    mPos.y = hover;
                    mSpeed.y = 0;
                    mVertAccel = 0;
                    mStep++;
                    mStateTimer = 0;
                    mdCcAcPos_c.flags &= ~CC_DISABLED;
                    cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                    mFlags &= ~FLAG_CAM_TAKEOVER;
                    gNextActorUpdateMask &= ~FLAG_CAM_TAKEOVER;
                }
            }
        }
        break;

    case FLY_STEP_WAIT_TOUCH:
        {
            u32 id = mdCcAcPos_c.otherOwner;
            dActor_c *found;
            if (id == 0)
                break;
            found = dActor_c::FindWithID(id);
            if (found == 0)
                break;
            if ((mdCcAcPos_c.hitFlags & HIT_PLAYER) == 0)
                break;
            CollectLastKey((daPly_c &)*found);
            return;
        }
    }

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mPrevAngle.y);
    MTX_Concat43(mAnmModel.data.transforms, &gScratchMtx, &gScratchMtx);
    v.x = gScratchMtx.t.x;
    v.y = gScratchMtx.t.y;
    v.z = gScratchMtx.t.z;
    VEC_Subtract(&v, &mPos, &v);
    Vec3_LslInPlace(&v, OBJ_KEY_TRAIL_OFFSET_SHIFT);
    VEC_Add(&v, &mPos, &v);
    v.y = mScale.x * OBJ_KEY_TRAIL_LIFT + v.y;
    mParticleID[0] = Particle::System::New(mParticleID[0], FX_TRAIL_A, v.x, v.y, v.z, 0, 0);
    mParticleID[1] = Particle::System::New(mParticleID[1], FX_TRAIL_B, v.x, v.y, v.z, 0, 0);
    mParticleID[2] = Particle::System::New(mParticleID[2], FX_TRAIL_C, v.x, v.y, v.z, 0, 0);
}

void daObjKey_c::StateStarJump()
{
    Vector3 v;
    Vector3 target;
    dCamera_c *cam = gCamera;

    if (mStep < JUMP_STEP_RETURN_CAMERA) {
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y = v.y + Y_SPARK;
        mParticleID[0] = Particle::System::New(mParticleID[0], FX_FALL, v.x, v.y, v.z, 0, 0);
    }
    if (mStep >= JUMP_STEP_LAND)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    switch (mStep) {
    case JUMP_STEP_TAKE_CAMERA:
        {
            Vector3 *lookAt;
            Vector3 *pos;
            daPly_c *player;
            s32 *playerPos;
            mFlags |= FLAG_CAM_TAKEOVER;
            gNextActorUpdateMask |= FLAG_CAM_TAKEOVER;
            lookAt = &cam->lookAt;
            mSavedCamLookAt.x = lookAt->x;
            pos = &cam->pos;
            mSavedCamLookAt.y = lookAt->y;
            mSavedCamLookAt.z = lookAt->z;
            mSavedCamPos.x = pos->x;
            mSavedCamPos.y = pos->y;
            mSavedCamPos.z = pos->z;
            cam->SetFlag_3();
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            v.y = v.y + Y_LOOK;
            cam->SetLookAt(v);
            player = ClosestPlayer();
            playerPos = &player->mPos.x;
            v.x = playerPos[0];
            v.y = playerPos[1];
            v.z = playerPos[2];
            v.y = v.y + CAM_Y;
            cam->SetPos(v);
            mJumpTarget.x = v.x;
            mJumpTarget.z = -v.z;
            mJumpTarget.y = JUMP_TARGET_Y;
            if (v.x >= -FX32_CONST(500))
                mJumpTarget.x = v.x - FX32_CONST(300);
            else
                mJumpTarget.x = v.x;
            {
                int az = v.z < 0 ? -v.z : v.z;
                if (az < FX32_CONST(200)) {
                    mJumpTarget.z = -v.z;
                    if (v.z >= 0)
                        mJumpTarget.z -= FX32_CONST(200);
                    else
                        mJumpTarget.z += FX32_CONST(200);
                } else {
                    mJumpTarget.z = -v.z;
                }
            }
            target.x = mJumpTarget.x;
            target.y = mJumpTarget.y;
            target.z = mJumpTarget.z;
            AimArcTo(&target, JUMP_HEIGHT);
            mStep++;
            return;
        }

    case JUMP_STEP_JUMP:
        cam->SetLookAt(v);
        if (Vec3_HorzDist(&mPos, &mJumpTarget) >= mHorzSpeed)
            return;
        mPos.x = mJumpTarget.x;
        mPos.y = mJumpTarget.y;
        mPos.z = mJumpTarget.z;
        mPos.y += LAND_Y;
        mSpeed.y = POP_VY;
        mVertAccel = GRAVITY;
        mHorzSpeed = 0;
        mStep++;
        return;

    case JUMP_STEP_LAND:
        cam->SetLookAt(v);
        if (mWithMeshClsn.JustHitGround()) {
            mSpeed.y = -mSpeed.y >> 1;
            PlayBank3SoundAtPosition(SND_LAND, &mCamSpacePos);
            return;
        }
        if (mWithMeshClsn.IsOnGround() == 0)
            return;
        mStep++;
        mdCcAcPos_c.flags &= ~CC_DISABLED;
        mParticleID[0] = 0;
        mStateTimer = 0;
        gMirrorLuigiRequest = 1;
        return;

    case JUMP_STEP_RETURN_CAMERA:
        {
        mStateTimer++;
        if (mStateTimer < OBJ_KEY_STATE_STAR_JUMP_STATE_TIMER_FRAMES_LIMIT)
            return;
        cam->SetLookAt(mSavedCamLookAt);
        cam->SetPos(mSavedCamPos);
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        mFlags &= ~FLAG_CAM_TAKEOVER;
        gNextActorUpdateMask &= ~FLAG_CAM_TAKEOVER;
        mStep++;
        return;
        }

    case JUMP_STEP_WAIT_TOUCH:
        {
            u32 id = mdCcAcPos_c.otherOwner;
            dActor_c *found;
            if (id == 0)
                return;
            found = dActor_c::FindWithID(id);
            if (found == 0)
                return;
            if ((mdCcAcPos_c.hitFlags & HIT_PLAYER) == 0)
                return;
            StartCollect((daPly_c &)*found);
            mStep++;
            return;
        }

    case JUMP_STEP_COLLECTED:
        {
        s32 *pos = &mPlayer->mPos.x;
        mPos.x = pos[0];
        mPos.y = pos[1];
        mPos.z = pos[2];
        mAngle.y = mPlayer->mAngle.y;
        mAnmModel.Advance();
        if (mAnmModel.Finished())
            mStep++;
        return;
        }
    }
}

void daObjKey_c::StateDrop()
{
    dCamera_c *cam = gCamera;
    Vector3 v;

    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    switch (mStep) {
    case DROP_STEP_TAKE_CAMERA:
        {
            Vector3 *lookAt = &cam->lookAt;
            Vector3 *pos = &cam->pos;
            mFlags |= FLAG_CAM_TAKEOVER;
            gNextActorUpdateMask |= FLAG_CAM_TAKEOVER;
            mSavedCamLookAt.x = lookAt->x;
            mSavedCamLookAt.y = lookAt->y;
            mSavedCamLookAt.z = lookAt->z;
            mSavedCamPos.x = pos->x;
            mSavedCamPos.y = pos->y;
            mSavedCamPos.z = pos->z;
            cam->SetFlag_3();
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            v.y = v.y + Y_LOOK;
            cam->SetLookAt(v);
            mStep++;
            return;
        }

    case DROP_STEP_FALL:
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y = v.y + Y_LOOK;
        cam->SetLookAt(v);
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y = v.y + Y_SPARK;
        mParticleID[0] = Particle::System::New(mParticleID[0], FX_FALL, v.x, v.y, v.z, 0, 0);
        if (mWithMeshClsn.JustHitGround()) {
            mSpeed.y = -mSpeed.y >> 1;
            PlayBank3SoundAtPosition(SND_LAND, &mCamSpacePos);
            return;
        }
        if (mWithMeshClsn.IsOnGround() == 0)
            return;
        cam->SetLookAt(mSavedCamLookAt);
        cam->SetPos(mSavedCamPos);
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        mFlags &= ~FLAG_CAM_TAKEOVER;
        gNextActorUpdateMask &= ~FLAG_CAM_TAKEOVER;
        mStep++;
        mdCcAcPos_c.flags &= ~CC_DISABLED;
        mParticleID[0] = 0;
        return;

    case DROP_STEP_WAIT_TOUCH:
        {
            u32 id = mdCcAcPos_c.otherOwner;
            dActor_c *found;
            if (id == 0)
                return;
            found = dActor_c::FindWithID(id);
            if (found == 0)
                return;
            if ((mdCcAcPos_c.hitFlags & HIT_PLAYER) == 0)
                return;
            StartCollect((daPly_c &)*found);
            mStep++;
            return;
        }
    }
}

void daObjKey_c::CollectLastKey(daPly_c &player) {
    (&player)->StartEndingFly();
    Event::SetBit(EVENT_KEY);
    MarkForDestruction();
}

void daObjKey_c::StartCollect(daPly_c &p) {
    daPly_c *player = &p;

    if (gSaveBlock.file.flags1 & (OBJ_KEY_SAVE_FLAG_BIT_BASE << mState))
        gNewStarCollected = 0;
    else
        gNewStarCollected = 1;
    gSaveBlock.file.flags1 |= (OBJ_KEY_SAVE_FLAG_BIT_BASE << mState);

    if (mState <= 1) {
        player->SetNoControlState(PLAYER_NOCTRL_KEY_EXIT, -1, 0);
        Sound::LoadAndSetMusic_Layer3(MUSIC_KEY);
    } else if (mState != KEY_KIND_STAR) {
        player->SetNoControlState(PLAYER_NOCTRL_KEY_EXIT, -1, 0);
        Sound::LoadAndSetMusic_Layer3(MUSIC_KEY);
    }

    SetCollectAnim(ANIM_CARRY);
    mPlayer = player;
    {
        s32 *pos = &mPlayer->mPos.x;
        mPos.x = pos[0];
        mPos.y = pos[1];
        mPos.z = pos[2];
        mAngle.y = mPlayer->mAngle.y;
        mFlags &= ~FLAG_HIDE;
        Event::SetBit(EVENT_KEY);
    }
}

void daObjKey_c::OnTurnIntoEgg(daPly_c &player) {
    unsigned isKey = (actorID == ACTOR_OBJ_KEY);
    if (isKey)
        return StartCollect(player);
    return CollectLastKey(player);
}

s32 daObjKey_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

void daObjKey_c::UpdateModelTransform()
{
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    if (sKeyModelFiles[mState] != 0 && mAnimID == 0) {
        Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
        mModel.mat4x3.t.x = mPos.x >> 3;
        mModel.mat4x3.t.y = (mPos.y + Y_LOOK) >> 3;
        mModel.mat4x3.t.z = mPos.z >> 3;
    }
    mShadowMatrix = IDENTITY_MATRIX4X3;
    mShadowMatrix.t.x = mPos.x >> 3;
    mShadowMatrix.t.y = mPos.y >> 3;
    mShadowMatrix.t.z = mPos.z >> 3;
    if (mAnmModel.file == gPowerStarWaitAnimationFile.filePtr)
        DropShadowRadHeight(mShadowModel, mShadowMatrix, SHADOW_R, SHADOW_DEPTH, SHADOW_OPACITY);
}

int daObjKey_c::CleanupResources()
{
    UnloadKeyModels(mState);
    (&gPowerStarWaitAnimationFile)->Release();
    if (mState != KEY_KIND_STAR) {
        (&gKoopaKeyGetAnimationFile)->Release();
        (&gKoopaKeyGetDemoAnimationFile)->Release();
        (&gKoopaKeyOpenAnimationFile)->Release();
        (&gKoopaKeyWGetAnimationFile)->Release();
    }
    Event::ClearBit(EVENT_KEY);
    return 1;
}

int daObjKey_c::Render()
{
    int hidden = (mFlags & FLAG_HIDE) != 0;
    if (hidden)
        return 1;
    if (mAnimID != 0) {
        mAnmModel.Render(0);
    } else {
        mAnmModel.Render(&mScale);
        if (sKeyModelFiles[mState] != 0 && mAnimID == 0)
            mModel.Render(0);
    }
    return 1;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daObjKey_c::Behavior()
{
    Vector3 vec;
    Vector3 offset7;
    Vector3 offset;
    int animID = mAnimID;

    if (animID != 0) {
        if (animID == ANIM_CARRY) {
            daPly_c *player = mPlayer;
            if (player != 0) {
                s32 *pos = &player->mPos.x;
                mPos.x = pos[0];
                mPos.y = pos[1];
                mPos.z = pos[2];
                mAngle.y = mPlayer->mAngle.y;
            }
            if (mAnmModel.Finished() == 0) {
                Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
                Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
                MTX_Concat43(mAnmModel.data.transforms, &gScratchMtx, &gScratchMtx);
                vec.x = gScratchMtx.t.x;
                vec.y = gScratchMtx.t.y;
                vec.z = gScratchMtx.t.z;
                VEC_Subtract(&vec, &mPos, &vec);
                Vec3_LslInPlace(&vec, OBJ_KEY_TRAIL_OFFSET_SHIFT);
                VEC_Add(&vec, &mPos, &vec);
                vec.y = mAnmModel.data.bones->scaleX * BONE_Y_MUL + vec.y;
                vec.y = vec.y - Y_BONE;
                mParticleID[0] =
                    Particle::System::New(mParticleID[0], FX_BURST_A, vec.x, vec.y, vec.z, 0, 0);
                mParticleID[1] =
                    Particle::System::New(mParticleID[1], FX_BURST_B, vec.x, vec.y, vec.z, 0, 0);
            }
        }

        mAnmModel.Advance();
        UpdateModelTransform();
        if (mAnmModel.Finished()) {
            if (IsActorID(this, ACTOR_OBJ_KEY)) {
                if (mAnmModel.file != gKoopaKeyGetDemoAnimationFile.filePtr)
                    MarkForDestruction();
            }
        }
        return 1;
    }

    if (UpdateYoshiEat(mWithMeshClsn)) {
        UpdateModelTransform();
        mdCcAcPos_c.Clear();
        return 1;
    }
    mEatingPlayer = 0;
    if (mSpinSpeed > SPIN_FAST)
        mSpinSpeed -= SPIN_STEP;
    else if (mSpinSpeed == 0)
        mSpinSpeed = SPIN_FAST;
    mAngle.y += mSpinSpeed;
    UpdatePos(0);
    (this->*sKeyStates.slots[mState])();
    UpdateModelTransform();
    mdCcAcPos_c.Clear();
    if (mState == KEY_KIND_STAR) {
        offset7.x = sKeyStarColliderOffset.x;
        offset7.y = sKeyStarColliderOffset.y;
        offset7.z = sKeyStarColliderOffset.z;
        mdCcAcPos_c.SetPosRelativeToActor(offset7);
    } else {
        offset.x = sKeyColliderOffset.x;
        offset.y = sKeyColliderOffset.y;
        offset.z = sKeyColliderOffset.z;
        mdCcAcPos_c.SetPosRelativeToActor(offset);
    }
    mdCcAcPos_c.Update();
    return 1;
}

int daObjKey_c::InitResources()
{
    Vector3 offset7;
    Vector3 offset;
    int kind = param1 & OBJ_KEY_KIND_PARAM_MASK;
    mState = kind;
    LoadKeyModels(mState);
    dExtFrameCtrl_c::LoadFile(*&gPowerStarWaitAnimationFile);

    if (mState == KEY_KIND_STAR) {
        if (mAnmModel.SetFile((BMD_File *)gPowerStarModelFile.filePtr, 1, 1) == 0)
            return 0;
        mAnmModel.SetAnim((BCA_File *)gPowerStarWaitAnimationFile.filePtr, ANIM_FLAGS, ANIM_SPEED, 0);
        mScale.x = SCALE_STAR;
        mScale.y = SCALE_STAR;
        mScale.z = SCALE_STAR;
        offset7.x = sKeyStarColliderOffset.x;
        offset7.y = sKeyStarColliderOffset.y;
        offset7.z = sKeyStarColliderOffset.z;
        mdCcAcPos_c.Init(this, offset7, CC_R, STAR_CC_H, CC_FLAGS, CC_VULN);
        mWithMeshClsn.Init(this, STAR_CLSN_R, 0, 0, 0);
        mSpinSpeed = SPIN_FAST;
        mVertAccel = 0;
        Sound::PlayBank3(SND_APPEAR, mCamSpacePos);
    } else {
        dExtFrameCtrl_c::LoadFile(*&gKoopaKeyGetAnimationFile);
        dExtFrameCtrl_c::LoadFile(*&gKoopaKeyGetDemoAnimationFile);
        dExtFrameCtrl_c::LoadFile(*&gKoopaKeyOpenAnimationFile);
        dExtFrameCtrl_c::LoadFile(*&gKoopaKeyWGetAnimationFile);
        if (mAnmModel.SetFile((BMD_File *)gKeyModelFiles[mState]->filePtr, 1, 1) == 0)
            return 0;
        {
            ModelFile *extra = sKeyModelFiles[mState];
            if (extra != 0) {
                if (mModel.SetFile((BMD_File *)extra->filePtr, 1, -1) == 0)
                    return 0;
            }
        }
        mAnmModel.SetAnim((BCA_File *)gPowerStarWaitAnimationFile.filePtr, ANIM_FLAGS, ANIM_SPEED, 0);
        mScale.x = SCALE_KEY;
        mScale.y = SCALE_KEY;
        mScale.z = SCALE_KEY;
        mSpeed.y = POP_VY;
        offset.x = sKeyColliderOffset.x;
        offset.y = sKeyColliderOffset.y;
        offset.z = sKeyColliderOffset.z;
        mdCcAcPos_c.Init(this, offset, CC_R, KEY_CC_H, CC_FLAGS, CC_VULN);
        mWithMeshClsn.Init(this, KEY_CLSN_R, 0, 0, 0);
        mVertAccel = GRAVITY;
        mSpinSpeed = 0;
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mWithMeshClsn.SetLimMovFlag();
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mStateTimer = 0;
    mStep = 0;
    mBounceCount = 0;
    mTerminalVelocity = TERMINAL_VY;
    mAnimID = 0;
    mPlayer = 0;
    mParticleID[0] = mParticleID[1] = mParticleID[2] = 0;
    if (gStageResourcesReady == 0)
        Event::ClearBit(EVENT_KEY);
    return 1;
}

daObjKey_c *daObjKey_c_classInit_LAST_STAR() {
    return new daObjKey_c();
}

daObjKey_c *daObjKey_c_classInit_OBJ_KEY() {
    return new daObjKey_c();
}

ModelFile gKoopaKeyModelFile(ASSET_KOOPA_KEY_BMD);
ModelFile gLuigiKeyModelFile(ASSET_LUIGI_KEY_BMD);
ModelFile gMarioKeyModelFile(ASSET_MARIO_KEY_BMD);
ModelFile gWarioKeyModelFile(ASSET_WARIO_KEY_BMD);
AnimFile gKoopaKeyGetAnimationFile(ASSET_KOOPA_KEY_GET_BCA);
AnimFile gKoopaKeyGetDemoAnimationFile(ASSET_KOOPA_KEY_GET_DEMO_BCA);
AnimFile gKoopaKeyOpenAnimationFile(ASSET_KOOPA_KEY_OPEN_BCA);
AnimFile gKoopaKeyWGetAnimationFile(ASSET_KOOPA_KEY_W_GET_BCA);

VecFx32 sKeyColliderOffset;

ObjKeyStateTable sKeyStates;

extern "C" ModelFile gMarioCapModelFile;
extern "C" ModelFile gLuigiCapModelFile;
extern "C" ModelFile gWarioCapModelFile;
extern "C" ModelFile gMipKeyModelFile;
extern AnimFile *const sKeyAnimationFiles[5] = {
    0,
    &gKoopaKeyGetAnimationFile,
    &gKoopaKeyOpenAnimationFile,
    &gKoopaKeyGetDemoAnimationFile,
    &gKoopaKeyWGetAnimationFile,
};
ModelFile *gKeyModelFiles[8] = {
    &gKoopaKeyModelFile, &gKoopaKeyModelFile,  &gMarioKeyModelFile,  &gLuigiKeyModelFile,
    &gWarioKeyModelFile, &gMipKeyModelFile, &gMipKeyModelFile, &gPowerStarModelFile,
};
extern ModelFile *const sKeyModelFiles[8] = {
    0, 0, &gMarioCapModelFile, &gLuigiCapModelFile, &gWarioCapModelFile, 0, 0, 0,
};
