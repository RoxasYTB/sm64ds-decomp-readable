enum daObjPile_c_AssetId { ASSET_PILE_BMD = 0x0481, ASSET_PILE_KCL = 0x0482 };

#include "game/game_decls.h"
#include "game/actors/object/stump.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/trigger/mega_mushroom_tag.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_PILE_SINK_ATTACK_COOLDOWN_FRAMES 15

#define OBJ_PILE_CLSN_SCALE 0x199

#define OBJ_PILE_STEP_HEIGHT 60
#define OBJ_PILE_NUM_STEPS 3
#define OBJ_PILE_COIN_COUNT 5
#define OBJ_PILE_CIRCLE_JUMP_LIMIT 100
#define OBJ_PILE_CIRCLE_TOTAL 0x30000
enum daObjPile_c_ActorId {
    ACTOR_KINOKO_TAG = 320,
};

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

extern ModelFile gPileModelFile;
extern ClsnFile gPileCollisionFile;

#pragma defer_codegen off

daObjPile_c::~daObjPile_c() {}

void daObjPile_c::NotifyTagPileGone() {
    dActor_c *tag = mLinkedTag;
    if (!tag)
        return;
    if (tag->actorID == ACTOR_KINOKO_TAG)
        ((daObjKinokoTag_c *)tag)->mLinkedPileGone = 1;
}

void daObjPile_c::Sink(int flag) {
    if (flag != 0) {
        unsigned char n = mStepsLeft;
        int m = n * OBJ_PILE_STEP_HEIGHT;
        mPos.y -= m << 12;
        mStepsLeft = 0;
    } else {
        mPos.y -= FX32_CONST(60);
        mStepsLeft--;
    }
    mAttackCooldown = OBJ_PILE_SINK_ATTACK_COOLDOWN_FRAMES;
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    if (mStepsLeft != 0)
        return;

    Vector3 pos = mPos;
    pos.y += FX32_CONST(380);
    if (mBusy == 0) {
        if (GetBitInDeathTable() == 0) {
            Vector3 coinPos = pos;
            SpawnCoins(coinPos, OBJ_PILE_COIN_COUNT, FX32_CONST(5), 0);
        }
    }
    TrackInDeathTable();
    NotifyTagPileGone();
}

void daObjPile_c::OnHitByMegaChar(daPly_c &player) {
    if (mBusy)
        return;
    if (&player == 0)
        return;
    if (mStepsLeft == 0)
        return;
    if (mAttackCooldown)
        return;
    player.IncMegaKillCount();
    PoofDust();
    PlayBank3SoundAtPosition(NCS_SE_SCT_PILE_HIT, &mCamSpacePos);
    Sink(1);
}

void daObjPile_c::OnGroundPounded(dActor_c &other) {
    if (&other == 0)
        return;
    if (mStepsLeft == 0)
        return;
    if (mAttackCooldown)
        return;
    Sound::PlayBank3(NCS_SE_SCT_PILE_HIT, mCamSpacePos);
    int f = 0;
    if (other.param1 == PLAYER_CHAR_WARIO || ((daPly_c &)other).mIsMega != 0)
        f = 1;
    Sink(f);
}

s32 daObjPile_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gPileModelFile.Release();
    gPileCollisionFile.Release();
    return 1;
}

s32 daObjPile_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjPile_c::Behavior() {
    daPly_c *player = ClosestPlayer();
    if (mStepsLeft == OBJ_PILE_NUM_STEPS && GetBitInDeathTable() == 0 && player->mPos.y < mPos.y + FX32_CONST(100)) {
        int angle = HorzAngleToCPlayer();
        if (DistToCPlayer() > FX32_CONST(400)) {
            mAngleDelta = 0;
        } else {
            s16 diff = (angle - mPrevAngle);
            int val = mAngleDelta;
            int *p;

            if ((val > 0 && diff < -OBJ_PILE_CIRCLE_JUMP_LIMIT) || (val < 0 && diff > OBJ_PILE_CIRCLE_JUMP_LIMIT))
                mAngleDelta = 0;
            p = &mAngleDelta;
            *p = *p + diff;
            {
                int a = mAngleDelta;
                if (a < 0)
                    a = -a;
                if (a > OBJ_PILE_CIRCLE_TOTAL && mBusy == 0 && GetBitInDeathTable() == 0) {
                    Vector3 v;
                    v.x = mPos.x;
                    v.y = mPos.y;
                    v.z = mPos.z;
                    v.y += FX32_CONST(200);
                    SpawnCoins(Vector3(v.x, v.y, v.z), OBJ_PILE_COIN_COUNT, FX32_CONST(5), 0);
                    TrackInDeathTable();
                }
            }
        }
        mPrevAngle = angle;
    }
    DecIfAbove0_Byte(&mAttackCooldown);
    IsClsnInRangeOnScreen(0, 0);
    return 1;
}

s32 daObjPile_c::InitResources() {
    BMD_File *m = dExtSimpleModel_c::LoadFile(gPileModelFile);
    mModel.SetFile(m, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    KCL_File *k = dBgW_Kc::LoadFile(gPileCollisionFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_PILE_CLSN_SCALE, mAngle.y, *(CLPS_Block *)gPileClps);
    mStepsLeft = OBJ_PILE_NUM_STEPS;
    return 1;
}

daObjPile_c *daObjPile_c_classInit() {
    return new daObjPile_c();
}

ModelFile gPileModelFile(ASSET_PILE_BMD);
ClsnFile gPileCollisionFile(ASSET_PILE_KCL);
