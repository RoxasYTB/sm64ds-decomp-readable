enum daMoray_c_AssetId {
    ASSET_MORAY_BMD = 0x03b5,
    ASSET_MORAY_SEARCH_BCA = 0x03b6,
    ASSET_MORAY_SWIM_BCA = 0x03b7,
    ASSET_MORAY_SWIM_START_BCA = 0x03b8
};

#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/enemy/unagi.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/stage/area_ids.h"

#define MORAY_LAST_CYL_SEGMENT 6
#define MORAY_HEAD_CYL_SEGMENT 5
#define MORAY_SEGMENT_TARGET 7
#define MORAY_SEGMENT_TURN_STEP 0x40
#define MORAY_TURN_STEP 0x80
#define MORAY_STAR_ANIM_FIRST 21
#define MORAY_STAR_ANIM_LAST 60
#define MORAY_THROW_ANGLE 0x3300
#define MORAY_STAR_JOINT 4
#define MORAY_STAR_PARAM_RELEASE 0x40
#define MORAY_STAR_PARAM_HELD 0x50
#define MORAY_VARIANT_UNSET 0xff
#define MORAY_DEN_WAIT_NODE 8
#define MORAY_DEN_WAIT_NODE_SHORT_PATH 4
#define MORAY_STAR_INDEX_2 2
#define MORAY_VARIANT_STAR_1 2
#define MORAY_VARIANT_STAR_2 1

#define MORAY_HURT_DAMAGE 3

#define MORAY_NUM_SEGMENT_POS 7
#define MORAY_NUM_SEGMENT_ANGLE 7

#define MORAY_STATE_RETREAT_INIT_STATE_TIMER_FRAMES 100

#define MORAY_PATH_ID_PARAM_MASK 0xff
#define MORAY_VARIANT_PARAM_SHIFT 8
#define MORAY_VARIANT_PARAM_MASK 15
#define MORAY_STAR_PARAM_SHIFT 12
#define MORAY_STAR_PARAM_MASK 15

#define MORAY_BLEND_FRAMES 8

#define MORAY_POS_SHIFT 3

#pragma defer_codegen off

enum {
    ACTOR_PLAYER = 191,
    ACTOR_STAR = 178,
};

extern ModelFile gMorayModelFile;
extern AnimFile gMoraySearchAnimationFile;
extern AnimFile gMoraySwimAnimationFile;
extern AnimFile gMoraySwimStartAnimationFile;

extern daMoray_c::State sRetreatState;
extern daMoray_c::State sDenWaitState;
extern daMoray_c::State sLungeState;
extern daMoray_c::State sSwimOutState;
extern daMoray_c::State sPathSwimState;

extern "C" {
extern VecFx32 sMorayCylinderOffset;

extern unsigned char gCurrentStarId;

int AngleDiff(int a, int b);
int SublevelToLevel(int sub);
}
int IsStarCollected(int level, int star);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

struct MorayRenderStep {
    s32 pad_00;
    s32 pad_04;
    s32 angleScale;
};

MorayRenderStep sMorayRenderSteps[6] = {
    {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, 1}, {0, 0, -1}, {0, 0, 0},
};

daMoray_c::~daMoray_c()
{
}

void daMoray_c::UpdateHitCylinders() {
    Vector3 va;
    Vector3 vb;
    Vector3 out;
    Vector3 hv;
    int r4;
    dActor_c *p;
    int t;
    u32 id;
    int idx;
    int *px;

    va.x = this->mPos.x;
    va.y = this->mPos.y;
    va.z = this->mPos.z;

    vb.x = 0;
    vb.y = 0;
    vb.z = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;

    r4 = FX32_CONST(82);

    if (gCurrentStarId == 1 && this->mState != &sPathSwimState) {
        vb.y = -FX32_CONST(296);
        vb.z = FX32_CONST(124);
        va.x = FX32_CONST(5600);
        va.y = -FX32_CONST(4464);
        va.z = FX32_CONST(1630);
        Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
        MTX_MultVec43(&vb, &gScratchMtx, &out);
        va.x = va.x + out.x;
        va.y = va.y + out.y;
        va.z = va.z + out.z;
        this->mdCcAcPos_c2.pos.x = va.x;
        this->mdCcAcPos_c2.pos.y = va.y;
        this->mdCcAcPos_c2.pos.z = va.z;
        this->mdCcAcPos_c2.radius = FX32_CONST(200);
        this->mdCcAcPos_c2.height = FX32_CONST(240);
    }

    this->mCylSegment++;
    if (this->mCylSegment > MORAY_LAST_CYL_SEGMENT)
        this->mCylSegment = 0;

    idx = this->mCylSegment;
    if (idx == MORAY_HEAD_CYL_SEGMENT)
        r4 = FX32_CONST(184);
    vb.y = 0;
    vb.x = 0;
    vb.z = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    vb.y = -FX32_CONST(72);
    if (this->mCylSegment == MORAY_HEAD_CYL_SEGMENT)
        vb.z = FX32_CONST(124);

    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    MTX_MultVec43(&vb, &gScratchMtx, &out);

    {
        int *p448 = &this->mSegmentPos[0].x;
        int *p44c = &this->mSegmentPos[0].y;
        int *p450 = &this->mSegmentPos[0].z;
        int idx2 = this->mCylSegment;
        ((int *)((char *)p448 + idx2 * sizeof(Vector3)))[0] = ((int *)((char *)p448 + idx2 * sizeof(Vector3)))[0] + out.x;
        idx2 = this->mCylSegment;
        ((int *)((char *)p44c + idx2 * sizeof(Vector3)))[0] = ((int *)((char *)p44c + idx2 * sizeof(Vector3)))[0] + out.y;
        idx2 = this->mCylSegment;
        ((int *)((char *)p450 + idx2 * sizeof(Vector3)))[0] = ((int *)((char *)p450 + idx2 * sizeof(Vector3)))[0] + out.z;
        idx2 = this->mCylSegment;
        px = (int *)((char *)p448 + idx2 * sizeof(Vector3));
        this->mdCcAcPos_c1.pos.x = px[0];
        this->mdCcAcPos_c1.pos.y = px[1];
        this->mdCcAcPos_c1.pos.z = px[2];
    }

    this->mdCcAcPos_c1.radius = r4;
    this->mdCcAcPos_c1.height = FX32_CONST(112);

    id = this->mdCcAcPos_c1.otherOwner;
    if (id == 0)
        return;

    p = dActor_c::FindWithID(id);
    t = (p->actorID == ACTOR_PLAYER);
    if (t == 0)
        return;

    hv.x = this->mPos.x;
    hv.y = this->mPos.y;
    hv.z = this->mPos.z;
    ((daPly_c *)p)->Hurt(hv, MORAY_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

int daMoray_c::StateRetreatMain() {
    if (this->mStateTimer == 0) {
        this->mHorzSpeed = 0;
        this->mPrevAngle.x = this->mInitAngleX;
        this->mPrevAngle.y = this->mInitAngleY;
        this->mPrevAngle.z = this->mInitAngleZ;
        this->mAngle.x = this->mPrevAngle.x;
        this->mAngle.y = this->mPrevAngle.y;
        this->mAngle.z = this->mPrevAngle.z;
        SetState(&sDenWaitState);
    }
    return 1;
}

int daMoray_c::StateRetreatInit() {
    this->mStateTimer = MORAY_STATE_RETREAT_INIT_STATE_TIMER_FRAMES;
    this->mHorzSpeed = FX32_CONST(20);
    return 1;
}

int daMoray_c::StatePathSwimMain() {
    PathPtr path;
    Vector3 node;
    Vector3 diff;
    Vector3 scaled;
    int len;
    short headingToNode;

    path.FromID(this->mPathID);
    path.GetNode(node, this->mPathNodeIndex);

    headingToNode = Vec3_HorzAngle(&this->mPos, &node);
    {
        int turn = AngleDiff(headingToNode, this->mPrevAngle.y);
        this->mSegmentAngle[MORAY_SEGMENT_TARGET] = turn / 2;
    }
    ApproachLinear(this->mPrevAngle.y, headingToNode, MORAY_TURN_STEP);

    ApproachLinear(this->mPrevAngle.x, Vec3_VertAngle(&this->mPos, &node), MORAY_TURN_STEP);

    Vec3_Sub(&diff, &this->mPos, &node);
    len = VEC_Mag(&diff);
    if (len == 0 || len <= FX32_CONST(10)) {
        if (this->mVariant == 1 && this->mPathNodeIndex == 0) {
            this->mPathNodeIndex = 1;
            SetState(&sRetreatState);
            return 1;
        }
        this->mPathNodeIndex++;
        if (this->mPathNodeIndex >= this->mPathNodeCount)
            this->mPathNodeIndex = 0;
        PlayBank3SoundAtPosition(NCS_SE_SCT_UTU_VOICE, &this->mCamSpacePos);
    } else {
        Vec3_MulScalar(&scaled, &diff, FX_Div(FX32_CONST(10), len));
        VEC_Subtract(&this->mPos, &scaled, &this->mPos);
    }
    return 1;
}

int daMoray_c::StatePathSwimInit() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gMoraySwimAnimationFile.filePtr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMoray_c::StateLungeMain() {
    Vector3 localOffset;
    Vector3 worldTarget;
    localOffset.x = 0; localOffset.y = 0; localOffset.z = 0;
    worldTarget.x = 0; worldTarget.y = 0; worldTarget.z = 0;
    unsigned int frame = (unsigned int)this->mBlendAnmModel.currFrame << 4 >> 16;
    if (frame >= MORAY_STAR_ANIM_FIRST && frame <= MORAY_STAR_ANIM_LAST) {
        if (gCurrentStarId == 1) {
            localOffset.z = FX32_CONST(700);
        } else {
            localOffset.z = FX32_CONST(500);
        }
        Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
        MTX_MultVec43(&localOffset, &gScratchMtx, &worldTarget);
        worldTarget.x += this->mHomePos.x;
        worldTarget.y += this->mHomePos.y;
        worldTarget.z += this->mHomePos.z;
        ApproachLinear(this->mPos, worldTarget, FX32_CONST(20));
    }
    if (this->mBlendAnmModel.Finished()) {
        this->mHorzSpeed = 0;
        SetState(&sSwimOutState);
    }
    return 1;
}

int daMoray_c::StateLungeInit() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gMoraySearchAnimationFile.filePtr, MORAY_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE,
                                 0);
    PlayBank3SoundAtPosition(NCS_SE_SCT_UTU_VOICE, &this->mCamSpacePos);
    return 1;
}

int daMoray_c::StateSwimOutMain() {
    Vector3 localOffset;
    Vector3 worldTarget;
    localOffset.x = 0; localOffset.y = 0; localOffset.z = 0;
    worldTarget.x = 0; worldTarget.y = 0; worldTarget.z = 0;
    localOffset.z = FX32_CONST(1900);
    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
    MTX_MultVec43(&localOffset, &gScratchMtx, &worldTarget);
    worldTarget.x += this->mHomePos.x;
    worldTarget.y += this->mHomePos.y;
    worldTarget.z += this->mHomePos.z;
    ApproachLinear(this->mPos, worldTarget, FX32_CONST(20));
    if (Vec3_Dist(&this->mPos, &worldTarget) < FX32_CONST(20)) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_UTU_VOICE, &this->mCamSpacePos);
        SetState(&sPathSwimState);
    }
    return 1;
}

int daMoray_c::StateSwimOutInit() {
    this->mUnusedIdleWord = 0;
    PlayBank3SoundAtPosition(NCS_SE_SCT_UTU_VOICE, &this->mCamSpacePos);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gMoraySwimStartAnimationFile.filePtr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

#pragma push
#pragma opt_propagation off
int daMoray_c::StateDenWaitMain() {
    daPly_c *player;
    Vector3 playerPos;
    Vector3 local;
    Vector3 world;
    int thrHorz;
    int thrVert;
    int thrAng;
    unsigned char entrance;
    int dy;

    if (Vec3_Dist(&this->mPos, &this->mHomePos) > FX32_CONST(10)) {
        ApproachLinear(this->mPos, this->mHomePos, FX32_CONST(5));
        return 1;
    }

    this->mPos.x = this->mHomePos.x;
    this->mPos.y = this->mHomePos.y;
    this->mPos.z = this->mHomePos.z;

    player = this->ClosestPlayer();
    if (player != 0) {
        const Vector3 *pos = &player->mPos;
        playerPos.x = pos->x;
        playerPos.y = pos->y;
        playerPos.z = pos->z;
        entrance = gCurrentStarId;

        thrHorz = FX32_CONST(1000);
        thrAng = MORAY_THROW_ANGLE;
        thrVert = FX32_CONST(1048);
        thrVert += FX32_CONST(1000);

        if (entrance == 1) {
            local.z = 0;
            local.z = FX32_CONST(100);
            local.x = 0;
            local.y = 0;
            world.x = 0;
            world.y = 0;
            world.z = 0;
            thrHorz = FX32_CONST(1173);
            thrVert = FX32_CONST(1774);
            Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
            Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
            MTX_MultVec43(&local, &gScratchMtx, &world);
            world.x += this->mHomePos.x;
            world.y += this->mHomePos.y;
            world.z += this->mHomePos.z;
            if (Vec3_Dist(&playerPos, &world) < FX32_CONST(548))
                SetState(&sLungeState);
        }

        if (AngleDiff(this->HorzAngleToCPlayer(), this->mAngle.y) < thrAng) {
            if (Vec3_HorzDist(&this->mPos, &playerPos) < thrHorz) {
                dy = this->mPos.y - playerPos.y;
                if (dy < 0)
                    dy = -dy;
                if (dy < thrVert)
                    SetState(&sLungeState);
            }
        }
    }
    return 1;
}
#pragma pop

int daMoray_c::StateDenWaitInit() {
    this->mUnusedIdleWord = 0;
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gMoraySwimStartAnimationFile.filePtr, MORAY_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMoray_c::SetState(State *state) {
    this->mState = state;
    const daMoray_c::State *installed = this->mState;
    if (installed->init == 0)
        return 1;
    return (this->*installed->init)();
}

void daMoray_c::UpdatePose() {
    Vector3 localOffset;
    Vector3 worldTarget;
    Vector3 asr;
    Matrix4x3 *modelMtx;
    dActor_c *star;
    u32 starUniqueID;

    Vec3_Asr(&asr, &this->mPos, MORAY_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, asr.x, asr.y, asr.z);
    localOffset.z = 0;
    localOffset.z = -FX32_CONST(400);
    localOffset.x = 0;
    localOffset.y = 0;
    worldTarget.x = 0;
    worldTarget.y = 0;
    worldTarget.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, this->mAngle.y);
    MTX_MultVec43(&localOffset, &gScratchMtx, &worldTarget);
    Matrix4x3_FromTranslation(&gScratchMtx, (this->mPos.x + worldTarget.x) >> 3, this->mPos.y >> 3,
                              (this->mPos.z + worldTarget.z) >> 3);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                           this->mAngle.z);
    this->mBlendAnmModel.mat4x3 = gScratchMtx;
    ApproachLinear(this->mSegmentAngle[6], this->mSegmentAngle[MORAY_SEGMENT_TARGET], MORAY_SEGMENT_TURN_STEP);
    modelMtx = &this->mBlendAnmModel.mat4x3;
    this->mSegmentAngle[5] = this->mSegmentAngle[6];
    for (int i = 0; i < MORAY_NUM_SEGMENT_POS; i++) {
        Matrix4x3 *dst;
        mSegmentPos[i].x = 0;
        mSegmentPos[i].y = 0;
        mSegmentPos[i].z = 0;
        dst = &gScratchMtx;
        *dst = *modelMtx;
        MTX_Concat43(&mBlendAnmModel.data.transforms[i], dst, dst);

        Vector3 &pos = mSegmentPos[i];
        pos.x = dst->t.x;
        pos.y = dst->t.y;
        pos.z = dst->t.z;
        mSegmentPos[i].x <<= 3;
        mSegmentPos[i].y <<= 3;
        mSegmentPos[i].z <<= 3;
    }
    starUniqueID = this->mStarUniqueID;
    if (starUniqueID == 0) {
        return;
    }
    star = dActor_c::FindWithID(starUniqueID);
    if (star == 0) {
        return;
    }
    this->mStarPos.x = 0;
    this->mStarPos.y = 0;
    this->mStarPos.z = 0;
    MTX_Concat43(&this->mBlendAnmModel.data.transforms[MORAY_STAR_JOINT], &this->mBlendAnmModel.mat4x3,
                 &this->mStarMtx);
    Matrix4x3_FromTranslation(&gScratchMtx, FX32_CONST(40), 0, 0);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, DEG(90), -DEG(180), this->mStarSpinAngle);
    MTX_Concat43(&gScratchMtx, &this->mStarMtx, &this->mStarMtx);
    gScratchMtx = this->mStarMtx;
    this->mStarPos.x = gScratchMtx.t.x;
    this->mStarPos.y = gScratchMtx.t.y;
    this->mStarPos.z = gScratchMtx.t.z;
    this->mStarPos.x <<= 3;
    this->mStarPos.y <<= 3;
    this->mStarPos.z <<= 3;
    star->mCarryMatrix = &this->mStarMtx;
}

s32 daMoray_c::CleanupResources()
{
    gMorayModelFile.Release();
    gMoraySearchAnimationFile.Release();
    gMoraySwimAnimationFile.Release();
    gMoraySwimStartAnimationFile.Release();
    return 1;
}

void daMoray_c::OnPendingDestroy()
{
}

s32 daMoray_c::Render()
{
    int i;
    MorayRenderStep *step;
    ModelBone *bone;

    mBlendAnmModel.UpdateBonesOnly();
    bone = mBlendAnmModel.data.bones + 1;
    step = sMorayRenderSteps;
    for (i = 1; i < MORAY_NUM_SEGMENT_POS; i++) {
        s16 movement = mSegmentAngle[i];
        u16 *angle = &bone->rotZ;
        *angle = *angle + (u16)(s16)(movement * step->angleScale);
        step++;
        bone++;
    }
    mBlendAnmModel.data.BlendBones(mBlendAnmModel.blendWeight);
    mBlendAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

s32 daMoray_c::Behavior()
{
    dActor_c *star;
    unsigned starUniqueID;

    DecIfAbove0_Short(&mStateTimer);
    if (mState->execute)
        (this->*mState->execute)();
    UpdatePos(&mdCcAcPos_c1);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    UpdatePose();

    starUniqueID = mStarUniqueID;
    if (starUniqueID != 0) {
        star = FindWithID(starUniqueID);
        if (star != 0) {
            if (mVariant == 1) {
                daPly_c *player = ClosestPlayer();
                if (player != 0 && Vec3_Dist(&mStarPos, &player->mPos) < FX32_CONST(250)) {
                    star->MarkForDestruction();
                    Spawn(ACTOR_STAR, mStarParam | MORAY_STAR_PARAM_RELEASE, mStarPos, 0, mAreaId, -1);
                    mStarUniqueID = 0;
                }
            }
        } else {
            mStarUniqueID = 0;
        }
        if (mStarUniqueID != 0) {
            star->mPos.x = mStarPos.x;
            star->mPos.y = mStarPos.y;
            star->mPos.z = mStarPos.z;
            mStarSpinAngle += DEG(22.5);
        }
    }

    UpdateHitCylinders();
    mdCcAcPos_c1.Clear();
    mdCcAcPos_c1.Update();
    if (gCurrentStarId == 1 && mState != &sPathSwimState) {
        mdCcAcPos_c2.Clear();
        mdCcAcPos_c2.Update();
    }
    mBlendAnmModel.Advance();
    return 1;
}

s32 daMoray_c::InitResources()
{
    Vector3 node;
    Vector3 cylOffset1;
    Vector3 cylOffset2;
    int i;
    void *file;
    dActor_c *spawned;

    file = dExtSimpleModel_c::LoadFile(gMorayModelFile);
    mBlendAnmModel.SetFile((BMD_File *)file, 1, -1);
    dExtFrameCtrl_c::LoadFile(gMoraySearchAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMoraySwimAnimationFile);
    dExtFrameCtrl_c::LoadFile(gMoraySwimStartAnimationFile);

    mPathID = param1 & MORAY_PATH_ID_PARAM_MASK;
    mVariant = (param1 >> MORAY_VARIANT_PARAM_SHIFT) & MORAY_VARIANT_PARAM_MASK;
    mStarParam = (param1 >> MORAY_STAR_PARAM_SHIFT) & MORAY_STAR_PARAM_MASK;
    if (mVariant == MORAY_VARIANT_UNSET)
        mVariant = 0;
    if (mPathID < 0)
        mPathID = 0;

    {
        PathPtr path;
        path.FromID(mPathID);
        mPathNodeCount = path.NumNodes();
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mTerminalVelocity = -FX32_CONST(30);
    cylOffset1.x = sMorayCylinderOffset.x;
    cylOffset1.y = sMorayCylinderOffset.y;
    cylOffset1.z = sMorayCylinderOffset.z;
    mdCcAcPos_c1.Init(this, cylOffset1, FX32_CONST(50), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    cylOffset2.x = sMorayCylinderOffset.x;
    cylOffset2.y = sMorayCylinderOffset.y;
    cylOffset2.z = sMorayCylinderOffset.z;
    mdCcAcPos_c2.Init(this, cylOffset2, FX32_CONST(50), FX32_CONST(80), DCC_ENEMY, 0);

    {
        PathPtr path;
        path.FromID(mPathID);
    }
    mPathNodeIndex = 1;
    mStarUniqueID = 0;
    mBlendAnmModel.speed = FX32_ONE;

    if (gCurrentStarId == 1 || IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), 1) == 0) {
        if (mVariant == MORAY_VARIANT_STAR_1) {
            mHomePos.y -= FX32_CONST(128);
            mPathNodeIndex = MORAY_DEN_WAIT_NODE;
            if (mPathNodeIndex >= mPathNodeCount)
                mPathNodeIndex = MORAY_DEN_WAIT_NODE_SHORT_PATH;
            mPos.y = mHomePos.y;
            SetState(&sDenWaitState);
        } else {
            return 0;
        }
    } else if (gCurrentStarId == MORAY_STAR_INDEX_2 || IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), MORAY_STAR_INDEX_2) == 0) {
        if (mVariant == MORAY_VARIANT_STAR_2) {
            spawned = Spawn(ACTOR_STAR, mStarParam | MORAY_STAR_PARAM_HELD, mPos, 0, mAreaId, -1);
            if (spawned != 0) {
                mStarUniqueID = spawned->uniqueID;
                spawned->mFlags = 0;
                spawned->SetRanges(0, FX32_CONST(1000), FX32_CONST(8000), FX32_CONST(8000));
            }
            SetState(&sDenWaitState);
        } else {
            return 0;
        }
    } else {
        if (mVariant == 0) {
            PathPtr path;
            path.FromID(mPathID);

            path.GetNode(mPos, 0);
            path.GetNode(mPos, 1);
            mPrevAngle.y = Vec3_HorzAngle(&mPos, &node);
            mAngle.y = mPrevAngle.y;
            SetState(&sPathSwimState);
        } else {
            return 0;
        }
    }

    for (i = 0; i < MORAY_NUM_SEGMENT_ANGLE; i++) {
        mSegmentAngle[i] = 0;
        mSegmentAngle[MORAY_SEGMENT_TARGET] = 0;
        mSegmentPos[i].x = mPos.x;
        mSegmentPos[i].y = mPos.y;
        mSegmentPos[i].z = mPos.z;
    }
    mInitAngleX = mAngle.x;
    mInitAngleY = mAngle.y;
    mInitAngleZ = mAngle.z;
    return 1;
}

daMoray_c *daMoray_c_classInit() {
    return new daMoray_c;
}

extern "C" SpawnInfo<daMoray_c> g_profile_MORAY = {
    daMoray_c_classInit, 242, 98, 0x00000000, 0x00000000, 0x003e8000, 0x01f40000, 0x01f40000};

#pragma explicit_zero_data on
extern "C" u32 sMorayZeroData[3] = {0, 0, 0};
#pragma explicit_zero_data off

ModelFile gMorayModelFile(ASSET_MORAY_BMD);
AnimFile gMoraySearchAnimationFile(ASSET_MORAY_SEARCH_BCA);
AnimFile gMoraySwimAnimationFile(ASSET_MORAY_SWIM_BCA);
AnimFile gMoraySwimStartAnimationFile(ASSET_MORAY_SWIM_START_BCA);

daMoray_c::State sDenWaitState = {&daMoray_c::StateDenWaitInit, &daMoray_c::StateDenWaitMain};
daMoray_c::State sLungeState = {&daMoray_c::StateLungeInit, &daMoray_c::StateLungeMain};
daMoray_c::State sSwimOutState = {&daMoray_c::StateSwimOutInit, &daMoray_c::StateSwimOutMain};
daMoray_c::State sPathSwimState = {&daMoray_c::StatePathSwimInit,
                                        &daMoray_c::StatePathSwimMain};
daMoray_c::State sRetreatState = {&daMoray_c::StateRetreatInit, &daMoray_c::StateRetreatMain};

VecFx32 sMorayCylinderOffset;
