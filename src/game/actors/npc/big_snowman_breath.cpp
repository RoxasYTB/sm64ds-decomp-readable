#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define SNM_BTH_TRY_SPAWN_TIMER_FRAMES 22

#define SNM_BTH_MSG_BEHAVIOR 0xbb

#define SNM_BTH_POS_SHIFT 3
#define SNM_BTH_CAP_SPAWN_PARAM 3
#define SNM_BTH_ANGLE_RANGE_MASK 0x1fff
#define SNM_BTH_TALK_STEP_WAIT_END 2
#define SNM_BTH_PARTICLE_PERIOD_MASK 7
#define SNM_BTH_PARTICLE_COUNT 50
#define SNM_BTH_GAME_MODE_CASTLE_FALL 2
#define SNM_BTH_START_POS_X 0x3fa770
#define SNM_BTH_START_POS_Z 0x46988e
#define SNM_BTH_START_ANGLE_Y 0x5d30
#pragma defer_codegen off

#include "game/actors/npc/big_snowman_breath.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "game/actor/spawn_params.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define ACTOR_PLAYER 191
#define ACTOR_PENGUIN_DEFENDER 258
#define ACTOR_OBJ_MARIO_CAP 269

extern Vector3 sSnowmanBreathOrigin;

extern "C" {
extern u8 gGameMode;
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daSnmBth_c::~daSnmBth_c()
{
}

SnowmanBreathParticle::~SnowmanBreathParticle()
{
}

void SnowmanBreathParticle::HitPlayer()
{
    u32 id = mCollider.otherOwner;
    if (id == 0)
        return;
    dActor_c *actor = dActor_c::FindWithID(id);
    if (actor == 0)
        return;
    if (!IsPlayerActor(actor))
        return;
    Particle::System::NewSimple(kPtclSnowmanBreathHit, mPos.x, mPos.y, mPos.z);

    daPly_c *player = (daPly_c *)actor;
    if (player->mIsMetal)
        return;
    if (player->mIsMega)
        return;
    if (player->mIsBalloon)
        return;
    player->BlowAway(mAngleY);
    if (player->IsCollectingCap())
        return;
    if (player->mHasWings)
        return;
    if (player->mIsVanish)
        return;

    s32 angle = Vec3_HorzAngle(&sSnowmanBreathOrigin, &actor->mPos);
    Vector3_16 rotation;
    rotation.x = 0;
    rotation.y = (s16)angle;
    rotation.z = 0;
    if (player->mCharacter != actor->param1) {
        player->SetNewHatCharacter(player->mCharacter, 0, 0);
    } else {
        if (SaveData::HasPlayerLostCap())
            return;
        SaveData::PlayerLoseCap();
    }

    Vector3 spawnPos;
    {
        s32 posX = mPos.x;
        s32 posZ = mPos.z;
        s32 posY = mPos.y + FX32_CONST(150);
        spawnPos.x = posX;
        spawnPos.y = posY;
        spawnPos.z = posZ;
    }
    dActor_c *cap = dActor_c::Spawn(
        ACTOR_OBJ_MARIO_CAP, (actor->param1 << 8) | SNM_BTH_CAP_SPAWN_PARAM, spawnPos, &rotation, 0, -1);
    if (cap == 0)
        return;
    cap->mSpeed.x = 0;
    cap->mSpeed.y = FX32_CONST(20);
    cap->mSpeed.z = 0;
    cap->mHorzSpeed = FX32_CONST(28);
}

void SnowmanBreathParticle::CheckSnowman()
{
    dActor_c *snowman = dActor_c::FindWithActorID(ACTOR_PENGUIN_DEFENDER, 0);
    s32 threshold = mCollider.radius + FX32_CONST(299);
    s32 distance = Vec3_Dist(&mPos, &snowman->mPos);
    if (distance >= threshold)
        return;
    Particle::System::NewSimple(kPtclSnowmanBreathHit, mPos.x, mPos.y, mPos.z);
    mTimer = 0;
}

void SnowmanBreathParticle::UpdatePosition()
{
    Matrix4x3_FromRotationY(&gScratchMtx, mAngleY);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngleX);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, 0, FX32_CONST(80));
    Vector3 offset;
    offset.x = gScratchMtx.t.x;
    offset.y = gScratchMtx.t.y;
    offset.z = gScratchMtx.t.z;
    VEC_Add(&mPos, &offset, &mPos);
}

void SnowmanBreathParticle::Render()
{
    if (mTimer == 0)
        return;
    mParticleID =
        Particle::System::New(mParticleID, kPtclSnowmanBreath, mPos.x, mPos.y, mPos.z, 0, 0);
}

void SnowmanBreathParticle::Behavior()
{
    if (DecIfAbove0_Byte(&mTimer) == 0)
        return;
    UpdatePosition();
    CheckSnowman();
    HitPlayer();
    mCollider.pos = mPos;
    mCollider.Clear();
    mCollider.Update();
}

int SnowmanBreathParticle::TrySpawn(daPly_c &player) {
    s32 angle;
    if (mTimer != 0)
        return 0;
    mPos = sSnowmanBreathOrigin;
    angle = Vec3_HorzAngle(&mPos, &player.mPos);
    if (angle > DEG(60.425))
        angle = DEG(60.425);
    if (angle < DEG(13.876))
        angle = DEG(13.876);
    {
        s32 random = RandomIntInternal(&gActorRng.value);
        mAngleX = DEG(17.03);
        mAngleY = (s16)(angle + ((random & SNM_BTH_ANGLE_RANGE_MASK) - DEG(22.5)));
    }
    mAngleZ = 0;
    mTimer = SNM_BTH_TRY_SPAWN_TIMER_FRAMES;
    return 1;
}

SnowmanBreathParticle::SnowmanBreathParticle()
{
    mPos = sSnowmanBreathOrigin;
    mCollider.Init(mPos, FX32_CONST(50), FX32_CONST(40), DCC_CHAR_MOVEMENT | DCC_PLAYER_INTERACT, DCC_PLAYER_INTERACT);
    mTimer = 0;
}

int daSnmBth_c::IsPlayerInRange()
{
    daPly_c *player = ClosestPlayer();
    mTalkPlayer = player;

    Vector3 playerPos;
    Vec3_Asr(&playerPos, &player->mPos, SNM_BTH_POS_SHIFT);
    gScratchMtx = mInvModelMat;

    Vector3 localPos;
    MTX_MultVec43(&playerPos, &gScratchMtx, &localPos);
    Vec3_LslInPlace(&localPos, SNM_BTH_POS_SHIFT);

    if (localPos.x >= -FX32_CONST(225) && localPos.x <= FX32_CONST(225) && localPos.y >= -FX32_CONST(5) &&
        localPos.y <= FX32_CONST(768) && localPos.z >= -FX32_CONST(1072) && localPos.z <= FX32_CONST(1072))
        return 1;
    return 0;
}

int daSnmBth_c::CleanupResources()
{
    gMarioCapModelFile.Release();
    gLuigiCapModelFile.Release();
    gWarioCapModelFile.Release();
    return 1;
}

void daSnmBth_c::OnPendingDestroy()
{
}

int daSnmBth_c::Render()
{
    int b = gGameMode;
    b = (b == SNM_BTH_GAME_MODE_CASTLE_FALL);
    if (b)
        return 1;
    {
        int i;
        for (i = 0; i < PARTICLE_NUM; i++) {
            mParticles[i].Render();
        }
    }
    return 1;
}

int daSnmBth_c::Behavior()
{
    int b;
    SnowmanBreathParticle *slotBase;
    u8 *idx;
    Vector3 pos;
    int i;
    SnowmanBreathParticle *slot;

    b = gGameMode;
    b = (b == SNM_BTH_GAME_MODE_CASTLE_FALL);
    if (b) {
        return 1;
    }

    if (mTalkDone == 0) {
        switch (mTalkState) {
        case 0:
            if (IsPlayerInRange() == 0) {
                break;
            }
            if (mTalkPlayer->StartTalk(*this, 1) == 0) {
                break;
            }
            mTalkState++;
            break;
        case 1:
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            pos.y = pos.y + FX32_CONST(300);
            if (mTalkPlayer->ShowMessage(*this, SNM_BTH_MSG_BEHAVIOR, &pos, 0, 0) == 0) {
                break;
            }
            mTalkState++;
            break;
        case SNM_BTH_TALK_STEP_WAIT_END:
            if (mTalkPlayer->GetTalkState() == PLAYER_TALK_NONE) {
                mTalkPlayer->HasFinishedTalking();
                mTalkDone = 1;
            }
            break;
        }
    } else {
        if (IsPlayerInRange() != 0) {
            mTalkTimer++;
            if ((mTalkTimer & SNM_BTH_PARTICLE_PERIOD_MASK) != 0) {
                slotBase = mParticles;
                idx = &mNextParticle;
                do {
                    slot = slotBase + mNextParticle;
                    b = slot->TrySpawn(*mTalkPlayer);
                    *idx = *idx + 1;
                    *idx = *idx % SNM_BTH_PARTICLE_COUNT;
                } while (b == 0);
            }
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_HYK_BREATH, mCamSpacePos, 0);
        }
    }

    slot = mParticles;
    i = 0;
    do {
        slot->Behavior();
        i++;
        slot++;
    } while (i < PARTICLE_NUM);

    return 1;
}

int daSnmBth_c::InitResources()
{
    dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
    dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
    dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
    mPos.x = SNM_BTH_START_POS_X;
    mPos.y = FX32_CONST(3250);
    mPos.z = SNM_BTH_START_POS_Z;
    mAngle.y = SNM_BTH_START_ANGLE_Y;
    Vector3 pos;
    Vec3_Asr(&pos, &mPos, SNM_BTH_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    MTX_Inverse43(&gScratchMtx, &gScratchMtx);
    mInvModelMat = gScratchMtx;
    return 1;
}

daSnmBth_c *daSnmBth_c_classInit() {
    return new daSnmBth_c();
}

Vector3 sSnowmanBreathOrigin(0x27a52b, 0xdf2000, 0x2626bb);

extern "C" SpawnInfo<daSnmBth_c> g_profile_SNOWMAN_BREATH = {
    daSnmBth_c_classInit, 0x113, 0x86, 0x00800002, 0, 0x3e8000, 0x1000000, 0x7d0000};
