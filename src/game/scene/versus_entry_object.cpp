#include "engine/particle/particle_engine.h"
#include "game/scene/versus_entry_object.h"
#include "game/game_decls.h"
#include "engine/link/wireless_settings.h"
#include "game/game_common.h"
#include "engine/collision/view_culling.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/math/approach_helpers.h"
#include "engine/model/model_file.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define ENT_NUM_FIGURES             4
#define ENT_TURN_STEP               0x800
#define ENT_EXIT_WAIT_BASE          30
#define ENT_EXIT_WAIT_MASK          15
#define ENT_CAMERA_RUN_OFF_Z        0x50000
#define ENT_CAMERA_FINISH_Y         0x2bc00
#define ENT_CAMERA_FINISH_Y_RATE    0x66
#define ENT_CAMERA_FINISH_Y_MIN_STEP 0x1c00
#define ENT_CAMERA_FINISH_Z_STEP    0x4000
#define ENT_CAMERA_FINISH_Z_MIN_STEP 0x100
#define ENT_FIRST_COPIED_BONE       2
#define ENT_MARKER_SCALE_SHIFT      3
#define ENT_FOV_IDX                 261
#define ENT_FOG_SHIFT               2
#define ENT_UNRANKED_COLUMN         3
#define ENT_ANIM_BLEND_FRAMES       4
#define ENT_ANIM_BLEND_FRAMES_SLOW  8
#define ENT_STEP_FRAME_1            4
#define ENT_STEP_FRAME_2            34
#define ENT_POSE_SOUND_FRAME        20
#define ENT_POSE_PARTICLE_BONE      15
#define ENT_PARTICLE_POSE           0x140
#define ENT_NUM_POSE_PATTERNS       6
#define ENT_POSE_INDEX_MASK         3

enum EntObjFileId {
    FILE_Y_HEAD_EAT_BCA = 0x8043,
    FILE_Y_RUN_BCA = 0x8048,
    FILE_Y_TX_SLEEP_WAIT_BTP = 0x804e,
    FILE_Y_TX_WAIT_BTP = 0x804f,
    FILE_Y_WAIT_BCA = 0x8050,
    FILE_Y_WALK_BCA = 0x8051,
    FILE_JUMP_BCA = 0x8078,
    FILE_YOSHI_HEAD_BMD = 0x80c2,
    FILE_YOSHI_MODEL_BMD = 0x80c4,
    FILE_ARROW_BCA = 0x8416,
    FILE_ARROW_BMD = 0x8417,
    FILE_Y_VS_HAND_UP_BCA = 0x8419,
    FILE_Y_VS_HANDUP_WAIT_BCA = 0x841a,
    FILE_Y_VS_LOSE_A_BCA = 0x841b,
    FILE_Y_VS_LOSE_B_BCA = 0x841c,
    FILE_Y_VS_LOSE_C_BCA = 0x841d,
    FILE_Y_VS_WAIT_1P_BCA = 0x841e,
    FILE_Y_VS_WAIT_2P_BCA = 0x8420,
    FILE_Y_VS_WAIT_3P_BCA = 0x8422,
    FILE_Y_VS_WAIT_4P_BCA = 0x8424,
    FILE_Y_VS_WIN_WAIT_BCA = 0x8426,
    FILE_E3_START_MAP_R00_BMD = 0x9c05,
};

struct BTP_File;

namespace Particle {
void RenderAll();
}
void CopyToViewMat(const Matrix4x3 *m);

extern "C" {
int ApproachAsymptoticMinStep(int *p, int target, int a, int b, int c);

extern dClipper gClipper;
extern Matrix4x3 gViewMtx;
extern u8 gSessionSlotPresent[];
extern signed char gSessionSlotRank[];

extern AnimFile sEntObjYWaitAnim;
extern AnimFile sEntObjYVsLoseCAnim;
extern AnimFile sEntObjYVsWait1PAnim;
extern AnimFile sEntObjYVsWait3PAnim;
extern AnimFile sEntObjYVsHandUpAnim;
extern AnimFile sEntObjYVsWinWaitAnim;
extern AnimFile sEntObjYVsLoseAAnim;
extern ModelFile sArrowModel;
extern ModelFile sEntObjYoshiHeadModel;
extern AnimFile sEntObjYVsWait2PAnim;
extern AnimFile sEntObjYVsWait4PAnim;
extern TexSeqFile sEntObjYTxSleepWaitTexSeq;
extern AnimFile sArrowAnim;
extern AnimFile sEntObjYVsHandupWaitAnim;
extern AnimFile sEntObjYVsLoseBAnim;
extern ModelFile sE3StartMapR00Model;
extern ModelFile sEntObjYoshiModel;
extern TexSeqFile sEntObjYTxWaitTexSeq;
extern AnimFile sEntObjYHeadEatAnim;
extern AnimFile sEntObjJumpAnim;
extern AnimFile sEntObjYWalkAnim;
extern AnimFile sEntObjYRunAnim;
struct EntAnimSlot {
    u16 fileID;
    u8 numRefs;
    BCA_File *file;
};
extern EntAnimSlot *sWaitAnimsByPlayer[];
extern EntAnimSlot *sLosePoseAnims[];

extern const unsigned char sPosePatterns[];

extern const int sVsPlayerTakeoffZ[4] = {-2662400, -2703360, -2867200, -2785280};
extern const int sVsPlayerMaxSpeeds[4] = {81920, 61440, 49152, 73728};

extern const int sVsPlayerStandingX[4][4] = {{0, 1843200, 1843200, 1843200},
                                             {-409600, 409600, 1843200, 1843200},
                                             {-737280, 0, 737280, 1843200},
                                             {-983040, -327680, 327680, 983040}};
extern const int sVsPlayerExitX[16] = {0,       1843200, 1843200, 1843200, -204800, 204800,
                                       1843200, 1843200, -368640, 0,       368640,  1843200,
                                       -491520, -163840, 163840,  491520};
}
unsigned int PlayCharVoice2D(unsigned int a, unsigned int b);

typedef void (UnknownVsPlayer::*UnknownVsPlayerState)();
struct UnknownVsPlayerStateRow {
    UnknownVsPlayerState state;
};
extern "C" UnknownVsPlayerStateRow sVsPlayerMoveStates[];
extern "C" UnknownVsPlayerStateRow sVsPlayerAnimStates[];

#pragma defer_codegen off

dEntObj_c::~dEntObj_c() {}

UnknownVsPlayer::~UnknownVsPlayer() {}

void UnknownVsPlayer::AnimFastGait() {
    if (mSpeed < mMaxSpeed / 2) {
        mModel.SetAnim(*(BCA_File *)sEntObjYWalkAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
        mAnimState = ANIM_SLOW_GAIT;
    }
    mModel.speed = FX_Div(mSpeed, mMaxSpeed) + FX32_ONE;
    if (!mModel.WillHitFrame(ENT_STEP_FRAME_1)) {
        if (mModel.WillHitFrame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    Vector3 screenPos;
    gClipper.TransformAndClip(gViewMtx, mPosition, 0, screenPos);
    Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screenPos, mSpeed);
}

void UnknownVsPlayer::AnimSlowGait() {
    if (mSpeed >= mMaxSpeed / 2) {
        mModel.SetAnim(*(BCA_File *)sEntObjYRunAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
        mAnimState = ANIM_FAST_GAIT;
    }
    mModel.speed = FX_Div(mSpeed, mMaxSpeed) + FX32_ONE;
    if (!mModel.WillHitFrame(ENT_STEP_FRAME_1)) {
        if (mModel.WillHitFrame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    Vector3 screenPos;
    gClipper.TransformAndClip(gViewMtx, mPosition, 0, screenPos);
    Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screenPos, mSpeed);
}

void UnknownVsPlayer::AnimWaitForIdle() {
    if (!mModel.Finished())
        return;
    mModel.SetAnim(*(BCA_File *)sEntObjYVsHandupWaitAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mAnimState = ANIM_NONE;
}

void UnknownVsPlayer::AnimWaitForNext() {
    if (!mModel.Finished())
        return;
    mModel.SetAnim(*(BCA_File *)sEntObjYVsHandUpAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnimState = ANIM_WAIT_FOR_IDLE;
}

void UnknownVsPlayer::AnimWalkSounds() {
    Vector3 screenPos;
    if (!mModel.WillHitFrame(ENT_STEP_FRAME_1)) {
        if (mModel.WillHitFrame(ENT_STEP_FRAME_2) == 0)
            return;
    }
    gClipper.TransformAndClip(gViewMtx, mPosition, 0, screenPos);
    Sound_PlayAtWithPitch(NCS_SEQARC_PLAYER, NCS_SE_PT_WALK_NOCODE, &screenPos, mSpeed);
}

void UnknownVsPlayer::AnimNone() {}

void UnknownVsPlayer::MovePoseParticles() {
    if (mPosition.x >= FX32_CONST(450))
        return;
    Vector3 pos;
    Matrix4x3 *bone = &mModel.data.transforms[ENT_POSE_PARTICLE_BONE];
    MTX_MultVec43(&bone->t, &mModel.mat4x3, &pos);
    Vec3_MulScalarInPlace(&pos, FX32_CONST(8));
    pos.y += FX32_CONST(40);
    mParticleHandle =
        Particle::System::New(mParticleHandle, ENT_PARTICLE_POSE, pos.x, pos.y, pos.z, (const Vector3_16f *)0,
                              (dPa_c::level_c::callback_c *)0);
}

void UnknownVsPlayer::MoveWaitForPoseSound() {
    if (!mModel.WillHitFrame(ENT_POSE_SOUND_FRAME))
        return;
    if (mInAir == 0) {
        mInAir = 1;
        return;
    }
    PlayCharVoice2D(mPlayerNo, NCS_SE_VO_JOY);
    mMoveState = MOVE_IDLE;
}

void UnknownVsPlayer::MoveChoosePose() {
    BTP_File *textureFile;
    if (sPosePattern < 0) {
        sPosePattern =
            sPosePatterns[((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) % ENT_NUM_POSE_PATTERNS];
    }
    if (gVsRoundWinners[mPlayerNo] != 0) {
        mModel.SetAnim(*(BCA_File *)sEntObjYVsWinWaitAnim.filePtr, 0, ANIM_LOOP, FX32_ONE, 0);
        textureFile = (BTP_File *)sEntObjYTxWaitTexSeq.filePtr;
        mMoveState = MOVE_WAIT_FOR_POSE_SOUND;
    } else {
        mModel.SetAnim(*sLosePoseAnims[sPosePattern & ENT_POSE_INDEX_MASK]->file, 0, ANIM_LOOP, FX32_ONE, 0);
        textureFile = (BTP_File *)sEntObjYTxSleepWaitTexSeq.filePtr;
        mMoveState = MOVE_POSE_PARTICLES;
        sPosePattern >>= 2;
    }
    dExtAnmTexPat_c::Prepare(*(BMD_File *)sEntObjYoshiHeadModel.filePtr, *textureFile);
    mTextureSequence.SetFile(*textureFile, ANIM_LOOP, FX32_ONE, 0);
    {
        unsigned int randomValue = RandomIntInternal(&gActorRng.value);
        int frameCount = mModel.GetFrameCount();
        mTextureSequence.currFrame = (u16)((randomValue >> 16) % frameCount) << 12;
    }
}

void UnknownVsPlayer::MoveRunOffStage() {
    if (mPosition.z < sVsPlayerTakeoffZ[mPlayerNo] && mInAir == 0) {
        mVertSpeed = FX32_CONST(42);
        mInAir = 1;
        mModel.SetAnim(*(BCA_File *)sEntObjJumpAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mAnimState = ANIM_NONE;
    }

    mPosition.x += FX_MUL(mSpeed, FX_SinIdx((unsigned short)mAngleY >> 4));
    mPosition.y += mVertSpeed;
    mPosition.z += FX_MUL(mSpeed, FX_CosIdx((unsigned short)mAngleY >> 4));

    if (mPosition.y < 0) {
        mPosition.y = 0;
        mVertSpeed = 0;
        mInAir = 0;
    }

    if (mInAir == 0) {
        mSpeed += FX32_CONST(2);
        if (mSpeed > mMaxSpeed)
            mSpeed = mMaxSpeed;
    }

    mVertSpeed -= FX32_CONST(4);
    if (mVertSpeed < -FX32_CONST(30))
        mVertSpeed = -FX32_CONST(30);

    if (mPosition.z < -FX32_CONST(780)) {
        if (mFellOff == 0) {
            mFellOff = 1;
            mFellOffThisFrame = 1;
            Sound_PlayBank2_2D(NCS_SE_BTL_COURSE_IN);
        }
    }

    if (mPosition.z < -FX32_CONST(1000)) {
        mMoveState = MOVE_FINISHED;
        mAnimState = ANIM_NONE;
    }
}

void UnknownVsPlayer::MoveTurnToExit() {
    s16 angle = Vec3_HorzAngle(&mPosition, &mExitPos);
    unsigned char playerNo = mPlayerNo;
    short step = sTurnRateByPlayer[playerNo];
    if (ApproachLinear(mAngleY, angle, step)) {
        mMoveState = MOVE_AT_EXIT;
        mAnimState = ANIM_NONE;
    }
}

void UnknownVsPlayer::MoveWaitForExit() {
    int waiting = DecIfAbove0_Byte(&mWaitTimer);
    if (waiting)
        return;
    mAngleY = 0;
    mMoveState = MOVE_TURN_TO_EXIT;
    mAnimState = ANIM_SLOW_GAIT;
}

void UnknownVsPlayer::MoveToSlot() {
    if (mPosition.x != mTargetPos.x) {
        short angle = Vec3_HorzAngle(&mPosition, &mTargetPos);
        if (ApproachLinear(mAngleY, angle, ENT_TURN_STEP) == 0)
            return;
        mPosition.x += mSpeed;
        if (mSpeed >= 0) {
            if (mPosition.x > mTargetPos.x)
                mPosition.x = mTargetPos.x;
            return;
        }
        if (mPosition.x < mTargetPos.x)
            mPosition.x = mTargetPos.x;
        return;
    }
    if (ApproachLinear(mAngleY, 0, ENT_TURN_STEP) == 0)
        return;
    StartIdle();
}

void UnknownVsPlayer::MoveNone() {}

void UnknownVsPlayer::StartRunOffStage() {
    mSpeed = 0;
    mVertSpeed = 0;
    mModel.SetAnim(*(BCA_File *)sEntObjYWalkAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mMoveState = MOVE_RUN_OFF_STAGE;
    mAnimState = ANIM_SLOW_GAIT;
    mInAir = 0;
}

int UnknownVsPlayer::IsAtExit() {
    return mMoveState == MOVE_AT_EXIT;
}

void UnknownVsPlayer::GoToExit(int exitX) {
    mModel.SetAnim(*(BCA_File *)sEntObjYWaitAnim.filePtr, ENT_ANIM_BLEND_FRAMES_SLOW, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mWaitTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) + ENT_EXIT_WAIT_BASE) & ENT_EXIT_WAIT_MASK;
    mExitPos.x = exitX;
    mExitPos.y = 0;
    mExitPos.z = -FX32_CONST(1000);
    mMoveState = MOVE_WAIT_FOR_EXIT;
    mAnimState = ANIM_NONE;
}

int UnknownVsPlayer::PlaySelectAnim() {
    mModel.SetAnim(*(BCA_File *)sEntObjYVsHandUpAnim.filePtr, ENT_ANIM_BLEND_FRAMES_SLOW, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnimState = ANIM_WAIT_FOR_IDLE;
    return ANIM_WAIT_FOR_IDLE;
}

void UnknownVsPlayer::WalkToSlot(int targetX) {
    if (mTargetPos.x == targetX)
        return;
    mTargetPos.x = targetX;
    if (targetX >= mPosition.x)
        mSpeed = FX32_CONST(8);
    else
        mSpeed = -FX32_CONST(8);
    mMoveState = MOVE_TO_SLOT;
    mAnimState = ANIM_WALK_SOUNDS;
    mModel.SetAnim(*(BCA_File *)sEntObjYRunAnim.filePtr, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mModel.speed = FX32_ONE;
}

int UnknownVsPlayer::IsIdle() {
    return mMoveState == MOVE_IDLE;
}

int UnknownVsPlayer::StartIdle() {
    unsigned char playerNo = mPlayerNo;
    mModel.SetAnim(*sWaitAnimsByPlayer[playerNo]->file, ENT_ANIM_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mModel.speed = FX32_ONE;
    mMoveState = MOVE_IDLE;
    mAnimState = ANIM_NONE;
    return 0;
}

int UnknownVsPlayer::UpdateCamera(Vector3 *at, Vector3 *pos) {
    int state = mMoveState;
    if (state == MOVE_RUN_OFF_STAGE) {
        int back = FX_Div(mPosition.z, FX32_CONST(25));
        pos->z = back + ENT_CAMERA_RUN_OFF_Z;
        return 1;
    }
    if (state != MOVE_FINISHED)
        return 0;
    ApproachAsymptotic(&pos->y, ENT_CAMERA_FINISH_Y, ENT_CAMERA_FINISH_Y_RATE, ENT_CAMERA_FINISH_Y_MIN_STEP);
    ApproachAsymptoticMinStep(&pos->z, at->z, 1, ENT_CAMERA_FINISH_Z_STEP, ENT_CAMERA_FINISH_Z_MIN_STEP);
    at->y = pos->y;
    return 1;
}

void UnknownVsPlayer::RestoreBoneTranslations() {
    ModelComponents *components = &mModel.data;
    ModelBone *destination;
    BMD_File *file = components->modelFile;
    ModelBone *bones = components->bones;
    BMD_Bone *sourceBones = file->bones;
    BMD_Bone *source;
    s16 boneIndex;
    bones->transX = sourceBones->transX;
    bones->transY = sourceBones->transY;
    bones->transZ = sourceBones->transZ;
    destination = bones + ENT_FIRST_COPIED_BONE;
    source = sourceBones + ENT_FIRST_COPIED_BONE;
    for (boneIndex = ENT_FIRST_COPIED_BONE; boneIndex < file->numBones; boneIndex++) {
        destination->transX = source->transX;
        destination->transY = source->transY;
        destination->transZ = source->transZ;
        destination++;
        source++;
    }
}

void UnknownVsPlayer::Render() {
    BMD_File *file;
    BMD_Material *mat;

    mModel.UpdateBonesOnly();
    RestoreBoneTranslations();
    mModel.data.BlendBones(mModel.blendWeight);

    {
        ModelComponents *components = &mModel.data;
        unsigned int materialIndex;
        file = components->modelFile;
        mat = components->materials;
        for (materialIndex = 0; materialIndex < file->numMaterials; materialIndex++) {
            mat->texImageParam = mMaterialColor;
            mat++;
        }
        mModel.dExtSimpleModel_c::Render(0);
        dExtAnmModel_c *animation = &mAnimation;
        animation->Virtual10(components->transforms[ENT_POSE_PARTICLE_BONE]);
    }

    mAnimation.mat4x3 = mModel.mat4x3;

    {
        ModelComponents *components = &mAnimation.data;
        unsigned int materialIndex;
        file = components->modelFile;
        mat = components->materials;
        for (materialIndex = 0; materialIndex < file->numMaterials; materialIndex++) {
            mat->texImageParam = mMaterialColor;
            mat++;
        }
    }

    mAnimation.dExtSimpleModel_c::Render(0);
    mTextureSequence.Update(mAnimation.data);
}

void UnknownVsPlayer::Behavior() {
    mFellOffThisFrame = 0;
    (this->*sVsPlayerMoveStates[mMoveState].state)();
    Matrix4x3_FromTranslation(&gScratchMtx, mPosition.x >> 3, mPosition.y >> 3, mPosition.z >> 3);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    mModel.mat4x3 = gScratchMtx;
    (this->*sVsPlayerAnimStates[mAnimState].state)();
    mModel.Advance();
    mTextureSequence.Advance();
    mShadow.InitModel(&mModel.mat4x3, FX32_CONST(80), FX32_CONST(500), FX32_CONST(80), ENT_POSE_PARTICLE_BONE);
}

int UnknownVsPlayer::Init(unsigned char kind, unsigned char playerNo, int x) {
    BTP_File *textureFile;

    mModel.SetFile((BMD_File *)sEntObjYoshiModel.filePtr, 1, 1);
    mMaterialColor = mModel.data.materials->texImageParam + (playerNo << 1);
    mAnimation.SetFile((BMD_File *)sEntObjYoshiHeadModel.filePtr, 1, 1);
    mAnimation.SetAnim((BCA_File *)sEntObjYHeadEatAnim.filePtr, ANIM_LOOP, FX32_ONE, 0);

    if (kind == ENT_OBJ_PLAYER_SELECT || kind == ENT_OBJ_COURSE_SELECT) {
        mModel.SetAnim(*sWaitAnimsByPlayer[playerNo]->file, 0, ANIM_LOOP, FX32_ONE, 0);
        textureFile = (BTP_File *)sEntObjYTxWaitTexSeq.filePtr;
        mMoveState = MOVE_IDLE;
    } else {
        mModel.SetAnim(*(BCA_File *)sEntObjYVsWinWaitAnim.filePtr, 0, ANIM_LOOP, FX32_ONE, 0);
        textureFile = (BTP_File *)sEntObjYTxWaitTexSeq.filePtr;
        mMoveState = MOVE_CHOOSE_POSE;
    }

    dExtAnmTexPat_c::Prepare(*(BMD_File *)sEntObjYoshiHeadModel.filePtr, *textureFile);
    mTextureSequence.SetFile(*textureFile, ANIM_LOOP, FX32_ONE, 0);

    {
        unsigned randomValue = RandomIntInternal(&gActorRng.value);
        int frameCount = mModel.GetFrameCount();
        mTextureSequence.currFrame = (((randomValue >> 16) % (unsigned)frameCount) << 16) >> 4;
    }

    if (mShadow.InitCylinder() == 0)
        return 0;

    mPosition.x = x;
    mPosition.y = 0;
    mPosition.z = 0;
    mTargetPos.x = mPosition.x;
    mTargetPos.y = mPosition.y;
    mTargetPos.z = mPosition.z;
    mMaxSpeed = sVsPlayerMaxSpeeds[playerNo];
    mAnimState = ANIM_NONE;
    mPlayerNo = playerNo;
    return 1;
}

void dEntObj_c::SendPlayersToExits() {
    int i;
    unsigned char *present = gSessionSlotPresent;
    UnknownVsPlayer *player = mPlayers;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        if (*present != 0) {
            int x = GetExitX(i);
            player->GoToExit(x);
        }
        present++;
        player++;
    }

    if (gSessionSlotPresent[2] != 0)
        mFocusedPlayer = 2;
    else if (gSessionSlotPresent[1] != 0)
        mFocusedPlayer = 1;
    else if (gSessionSlotPresent[3] != 0)
        mFocusedPlayer = 3;
    else
        mFocusedPlayer = 0;
    mAnimActive = 0;
    mState = STATE_WAIT_FOR_EXIT;
}

void dEntObj_c::StopSelectAnim() {
    int localPlayer;
    if (mAnimActive == 0)
        return;
    localPlayer = GetLocalPlayerId();
    mPlayers[localPlayer].StartIdle();
    mAnimActive = 0;
}

int dEntObj_c::PlaySelectAnimWhenIdle(int playerNo) {
    if (mAnimActive != 0)
        return 1;
    int i;
    UnknownVsPlayer *player = mPlayers;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        if (player->IsIdle() == 0)
            return 0;
        player++;
    }
    int localPlayer = GetLocalPlayerId();
    if (playerNo == localPlayer) {
        mPlayers[playerNo].PlaySelectAnim();
        SetMarkerPosition(playerNo);
        mAnimActive = 1;
    }
    return 1;
}

void dEntObj_c::WalkPlayersToSlots() {
    s32 i;
    UnknownVsPlayer *player = mPlayers;
    u8 playerCount, previousCount;
    for (i = 0; i < ENT_NUM_FIGURES; i++) {
        player->WalkToSlot(GetStandingX(i));
        player++;
    }
    playerCount = gSessionPlayerCount;
    previousCount = mPlayerCount;
    if (previousCount > playerCount)
        Sound_PlayBank2_2D(NCS_SE_BTL_ENTRY_REMOVED);
    else if (previousCount < playerCount)
        Sound_PlayBank2_2D(NCS_SE_BTL_ENTRY_APPENDED);
    mPlayerCount = playerCount;
}

void dEntObj_c::SetMarkerPosition(int playerNo) {
    UnknownVsPlayer *player = mPlayers + playerNo;
    Vector3 *position = &player->mPosition;
    Vector3 markerPosition, renderPosition;

    markerPosition.x = position->x;
    markerPosition.y = position->y;
    markerPosition.z = position->z;
    markerPosition.y += FX32_CONST(50);
    Vec3_Asr(&renderPosition, &markerPosition, ENT_MARKER_SCALE_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, renderPosition.x, renderPosition.y, renderPosition.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

int dEntObj_c::GetExitX(int playerNo) {
    unsigned int count = gSessionPlayerCount;
    int row;
    if (count <= 1) {
        row = 0;
    } else {
        row = count - 1;
        playerNo = (unsigned char)gSessionSlotRank[playerNo];
        if (playerNo < 0)
            playerNo = ENT_UNRANKED_COLUMN;
    }
    const int *exitRow = sVsPlayerExitX + row * ENT_NUM_FIGURES;
    return exitRow[playerNo];
}

int dEntObj_c::GetStandingX(int playerNo) {
    u32 count = gSessionPlayerCount;
    int row;
    if (count <= 1) {
        row = 0;
    } else {
        row = count - 1;
        playerNo = gSessionSlotRank[playerNo];
        if (playerNo < 0)
            playerNo = ENT_UNRANKED_COLUMN;
    }
    return sVsPlayerStandingX[row][playerNo];
}

void dEntObj_c::SetCamera() {
    Matrix4x3 view;
    G3i_PerspectiveW_(FX_SinCosTable_[ENT_FOV_IDX * 2], FX_SinCosTable_[ENT_FOV_IDX * 2 + 1], FX32_CONST(4.0 / 3.0), FX32_ONE, FX32_CONST(5000), FX32_ONE, true,
                      0);
    G3i_LookAt_(&mCamPos, &sEntObjCameraUp, &mCamTarget, true, &view);
    CopyToViewMat(&view);
    gClipper.SetProjection(FX32_CONST(4.0 / 3.0), DEG(23), FX32_ONE, FX32_CONST(5000));
}

int dEntObj_c::CleanupResources() {
    CleanCommonModelDataArr();
    sEntObjYoshiModel.Release();
    sEntObjYoshiHeadModel.Release();
    sEntObjYHeadEatAnim.Release();
    if (param1 != ENT_OBJ_RESULTS) {
        sEntObjYVsWait1PAnim.Release();
        sEntObjYVsWait2PAnim.Release();
        sEntObjYVsWait3PAnim.Release();
        sEntObjYVsWait4PAnim.Release();
        sEntObjYVsHandUpAnim.Release();
        sEntObjYVsHandupWaitAnim.Release();
        sEntObjYWaitAnim.Release();
        sEntObjYWalkAnim.Release();
        sEntObjYRunAnim.Release();
        sEntObjJumpAnim.Release();
    } else {
        sEntObjYVsWinWaitAnim.Release();
        sEntObjYVsLoseAAnim.Release();
        sEntObjYVsLoseBAnim.Release();
        sEntObjYVsLoseCAnim.Release();
        sEntObjYTxSleepWaitTexSeq.Release();
    }
    sEntObjYTxWaitTexSeq.Release();
    sE3StartMapR00Model.Release();
    if (param1 != ENT_OBJ_RESULTS) {
        sArrowModel.Release();
        sArrowAnim.Release();
    }
    mMesh.Destroy();
    return 1;
}

int dEntObj_c::Render() {
    mModel.Render(0);
    dExtShadowModel_c::RenderAll();
    mParticle.Update();
    int i = 0;
    UnknownVsPlayer *player = mPlayers;
    do {
        player->Render();
        i++;
        player++;
    } while (i < ENT_NUM_FIGURES);
    if (mAnimActive) {
        mAnmModel.Render(0);
    }
    mMesh.Render();
    Particle::RenderAll();
    return 1;
}

int dEntObj_c::Behavior() {
    if (mSuspended == 0) {
        int i;
        UnknownVsPlayer *player;
        int allAtExit;
        player = mPlayers;
        allAtExit = 1;
        for (i = 0; i < ENT_NUM_FIGURES; player++, i++) {
            player->Behavior();
            if (mPlayers[i].mFellOffThisFrame) {
                Vector3 *playerPosition = &player->mPosition;
                Vector3 position;
                position.x = playerPosition->x;
                position.y = playerPosition->y;
                position.z = playerPosition->z;
                mMesh.TouchAt(&position);
            }
            if (gSessionSlotPresent[i]) {
                if (player->IsAtExit() == 0)
                    allAtExit = 0;
            }
        }

        if (mState == STATE_WAIT_FOR_EXIT && allAtExit != 0) {
            for (int j = 0; j < ENT_NUM_FIGURES; j++) {
                if (gSessionSlotPresent[j])
                    mPlayers[j].StartRunOffStage();
            }
            mState = STATE_RUN_OFF_STAGE;
        }
        if (mState != STATE_IDLE) {
            if (mPlayers[mFocusedPlayer].UpdateCamera(&mCamTarget, &mCamPos) != 0)
                SetCamera();
        }
        if (mAnimActive) {
            int localPlayer = GetLocalPlayerId();
            SetMarkerPosition(localPlayer);
            mAnmModel.Advance();
        }
        mMesh.Behavior();
    }
    return 1;
}

int dEntObj_c::InitResources() {
    int i;
    int kind;
    UnknownVsPlayer *player;

    InitialiseVramGlobals();
    dExtSimpleModel_c::LoadFile(sE3StartMapR00Model);
    if (param1 != ENT_OBJ_RESULTS) {
        dExtSimpleModel_c::LoadFile(sArrowModel);
        dExtFrameCtrl_c::LoadFile(sArrowAnim);
    }
    dExtSimpleModel_c::LoadFile(sEntObjYoshiModel);
    dExtSimpleModel_c::LoadFile(sEntObjYoshiHeadModel);
    dExtFrameCtrl_c::LoadFile(sEntObjYHeadEatAnim);

    if (param1 != ENT_OBJ_RESULTS) {
        dExtFrameCtrl_c::LoadFile(sEntObjYVsWait1PAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsWait2PAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsWait3PAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsWait4PAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsHandUpAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsHandupWaitAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYWaitAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYWalkAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYRunAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjJumpAnim);
    } else {
        dExtFrameCtrl_c::LoadFile(sEntObjYVsWinWaitAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsLoseAAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsLoseBAnim);
        dExtFrameCtrl_c::LoadFile(sEntObjYVsLoseCAnim);
        dExtAnmTexPat_c::LoadFile(sEntObjYTxSleepWaitTexSeq);
    }

    dExtAnmTexPat_c::LoadFile(sEntObjYTxWaitTexSeq);

    G3X_SetFog(false, 0, ENT_FOG_SHIFT, FX32_ONE);
    dExtShadowModel_c::CleanAll();

    mModel.SetFile((BMD_File *)sE3StartMapR00Model.filePtr, 1, -1);

    MTX_Scale43_Veneer(&gScratchMtx, FX32_CONST(125.0), FX32_CONST(125.0), FX32_CONST(125.0));

    mModel.mat4x3 = gScratchMtx;

    if (param1 != ENT_OBJ_RESULTS) {
        mAnmModel.SetFile((BMD_File *)sArrowModel.filePtr, 1, -1);
        mAnmModel.SetAnim((BCA_File *)sArrowAnim.filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    mMesh.Init(&sEntryMeshPos, 0);
    mParticle.Initialise();

    player = mPlayers;
    i = 0;
    do {
        kind = param1;
        int slotX = GetStandingX(i);
        if (!player->Init(kind, i, slotX))
            return 0;
        i++;
        player++;
    } while (i < ENT_NUM_FIGURES);

    sPosePattern = -1;
    mAnimActive = 0;

    if (param1 == ENT_OBJ_COURSE_SELECT) {
        int localPlayer = GetLocalPlayerId();
        PlaySelectAnimWhenIdle(localPlayer);
    }

    mCamTarget.x = 0;
    mCamPos.x = mCamTarget.x;
    mCamTarget.y = FX32_CONST(20);
    mCamPos.y = mCamTarget.y;
    mCamPos.z = FX32_CONST(80);
    mCamTarget.z = -FX32_CONST(8);

    SetCamera();

    mSuspended = 0;
    mState = STATE_IDLE;
    mFocusedPlayer = 0;
    mPlayerCount = gSessionPlayerCount;
    if (mPlayerCount < 1)
        mPlayerCount = 1;

    return 1;
}

dEntObj_c *dEntObj_c_classInit(void) {
    return new dEntObj_c;
}

UnknownVsPlayer::UnknownVsPlayer() {}

ModelFile sE3StartMapR00Model(FILE_E3_START_MAP_R00_BMD);
ModelFile sArrowModel(FILE_ARROW_BMD);
AnimFile sArrowAnim(FILE_ARROW_BCA);
ModelFile sEntObjYoshiModel(FILE_YOSHI_MODEL_BMD);
ModelFile sEntObjYoshiHeadModel(FILE_YOSHI_HEAD_BMD);
AnimFile sEntObjYHeadEatAnim(FILE_Y_HEAD_EAT_BCA);
AnimFile sEntObjYVsWait1PAnim(FILE_Y_VS_WAIT_1P_BCA);
AnimFile sEntObjYVsWait2PAnim(FILE_Y_VS_WAIT_2P_BCA);
AnimFile sEntObjYVsWait3PAnim(FILE_Y_VS_WAIT_3P_BCA);
AnimFile sEntObjYVsWait4PAnim(FILE_Y_VS_WAIT_4P_BCA);
AnimFile sEntObjYVsHandUpAnim(FILE_Y_VS_HAND_UP_BCA);
AnimFile sEntObjYVsHandupWaitAnim(FILE_Y_VS_HANDUP_WAIT_BCA);
AnimFile sEntObjYVsWinWaitAnim(FILE_Y_VS_WIN_WAIT_BCA);
AnimFile sEntObjYVsLoseAAnim(FILE_Y_VS_LOSE_A_BCA);
AnimFile sEntObjYVsLoseBAnim(FILE_Y_VS_LOSE_B_BCA);
AnimFile sEntObjYVsLoseCAnim(FILE_Y_VS_LOSE_C_BCA);
AnimFile sEntObjYWaitAnim(FILE_Y_WAIT_BCA);
AnimFile sEntObjYWalkAnim(FILE_Y_WALK_BCA);
AnimFile sEntObjYRunAnim(FILE_Y_RUN_BCA);
AnimFile sEntObjJumpAnim(FILE_JUMP_BCA);
TexSeqFile sEntObjYTxWaitTexSeq(FILE_Y_TX_WAIT_BTP);
TexSeqFile sEntObjYTxSleepWaitTexSeq(FILE_Y_TX_SLEEP_WAIT_BTP);

extern "C" BaseSpawnInfo<dEntObj_c> g_profile_ENTRY_OBJECT = {
    dEntObj_c_classInit,
    0x015a,
    0x015a,
};

extern "C" UnknownVsPlayerStateRow sVsPlayerMoveStates[10] = {
    {&UnknownVsPlayer::MoveNone},
    {&UnknownVsPlayer::MoveToSlot},
    {&UnknownVsPlayer::MoveWaitForExit},
    {&UnknownVsPlayer::MoveTurnToExit},
    {&UnknownVsPlayer::MoveNone},
    {&UnknownVsPlayer::MoveRunOffStage},
    {&UnknownVsPlayer::MoveNone},
    {&UnknownVsPlayer::MoveChoosePose},
    {&UnknownVsPlayer::MoveWaitForPoseSound},
    {&UnknownVsPlayer::MovePoseParticles},
};
extern "C" UnknownVsPlayerStateRow sVsPlayerAnimStates[6] = {
    {&UnknownVsPlayer::AnimNone},        {&UnknownVsPlayer::AnimWalkSounds},
    {&UnknownVsPlayer::AnimWaitForNext}, {&UnknownVsPlayer::AnimWaitForIdle},
    {&UnknownVsPlayer::AnimSlowGait},    {&UnknownVsPlayer::AnimFastGait},
};

const unsigned char sPosePatterns[8] = {70, 137, 18, 152, 33, 100, 0, 0};
short sTurnRateByPlayer[4] = {0x1000, 0x0c00, 0x0a00, 0x0e00};
EntAnimSlot *sWaitAnimsByPlayer[4] = {
    (EntAnimSlot *)&sEntObjYVsWait1PAnim,
    (EntAnimSlot *)&sEntObjYVsWait2PAnim,
    (EntAnimSlot *)&sEntObjYVsWait3PAnim,
    (EntAnimSlot *)&sEntObjYVsWait4PAnim,
};
EntAnimSlot *sLosePoseAnims[4] = {
    (EntAnimSlot *)&sEntObjYVsLoseAAnim,
    (EntAnimSlot *)&sEntObjYVsLoseBAnim,
    (EntAnimSlot *)&sEntObjYVsLoseCAnim,
    0,
};

int sPosePattern;
