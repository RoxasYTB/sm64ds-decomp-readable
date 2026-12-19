//cpp
/* Production translation unit for ov091/daObjPile_c.
 * 11 function(s).
 *
 * PILE, the stump: it starts with three steps to sink. A ground pound sinks it
 * one step, a mega hit sinks the rest, and reaching the bottom drops coins.
 *
 * NAME: _ZTS11daObjPile_c is "11daObjPile_c";
 * _ZTI11daObjPile_c reads [__si_class_type_info, that string, _ZTI10dBgActor_c].
 * The tree previously called the class Stump (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is ROM-ascending.
 * The registry factory daObjPile_c_classInit abuts the rest
 * of the run and is written last.
 *
 * What stays:
 * - Behavior's SpawnCoins passes a Vector3(x, y, z) temporary built from the
 *   local, so the call copies the triple first. Sink passes a
 *   two-Vector3 stack struct's second triple directly. Those are different
 *   calls; do not unify them.
 * - Sink's else path materializes offset 0x31e from the pool because that
 *   displacement is not an ARM immediate.
 *   The early `if (mStepsLeft != 0) return` stays; wrapping the tail is a
 *   different schedule.
 * - OnHitByMegaChar and OnGroundPounded keep the reference-null tests
 *   (`if (&player == 0)`, `if (&other == 0)`). OnGroundPounded's flag is int:
 *   the callee compares the full register, and the caller materializes 0
 *   then optionally 1. PlayBank3SoundAtPosition plays bank 3 at mCamSpacePos. It is not
 * Sound::PlayBank3.
 * - Do not name mPos.
 * - NotifyTagPileGone and Sink are coined names; the ROM records none. A
 *   local `daObjPile_c *self = this` is not used: NotifyTagPileGone is a
 *   leaf, and saving this in another register would add a push.
 * - The two file handles live at the bottom of this file; the compiler's
 *   __sinit_d_a_obj_pile.cpp constructs them at overlay load.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjPile_c_AssetId { ASSET_PILE_BMD = 0x0481, ASSET_PILE_KCL = 0x0482 };

#include "decl_common.h"
#include "daObjPile_c.h"
#include "daPly_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "daObjKinokoTag_c.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_PILE_SINK_ATTACK_COOLDOWN_FRAMES 15

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_PILE_CLSN_SCALE 0x199

#define OBJ_PILE_STEP_HEIGHT 60 /* whole units the pile sinks per step */
#define OBJ_PILE_NUM_STEPS 3 /* mStepsLeft when intact */
#define OBJ_PILE_COIN_COUNT 5 /* coins dropped when the pile is gone or circled */
#define OBJ_PILE_CIRCLE_JUMP_LIMIT 100 /* a single-frame turn this large against the running total restarts it */
#define OBJ_PILE_CIRCLE_TOTAL 0x30000 /* summed turn that counts as three full circles */
/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjPile_c_ActorId {
    ACTOR_KINOKO_TAG = 320,
};

/* local extern: no shared header declares these. */

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

/* This TU's two file handles: the pile model and its collision file.
 * InitResources loads both, CleanupResources releases them. Defined at the
 * end of this file so the constructors do not enter .text. */
extern ModelFile gPileModelFile;
extern ClsnFile gPileCollisionFile;

/* ROM order. The out-of-line destructor is the key function, so it stays
 * first: D1, then D0, and the unused D2 is deadstripped. */
#pragma defer_codegen off

daObjPile_c::~daObjPile_c() {}

/* Tells the linked KINOKO_TAG (actor 0x140) that its pile is gone. */
void daObjPile_c::NotifyTagPileGone() {
    dActor_c *tag = mLinkedTag;
    if (!tag)
        return;
    if (tag->actorID == ACTOR_KINOKO_TAG)
        ((daObjKinokoTag_c *)tag)->mLinkedPileGone = 1;
}

/* Sinks the pile. With flag set it drops every remaining step (60 units each)
 * and zeroes mStepsLeft; otherwise it drops one step. It then arms the hit
 * cooldown and moves the model and collider, and once no steps are left it
 * drops 5 coins (unless mBusy or the death table says otherwise), records the
 * death and calls NotifyTagPileGone. */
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
        /* The player is less than 100 units above the pile: watch how far it
           circles the pile, and drop coins once the summed turn passes three
           full turns (0x30000 in 0x10000-per-turn angle units). */
        int angle = HorzAngleToCPlayer();
        if (DistToCPlayer() > FX32_CONST(400)) {
            /* Farther than 400 units away. */
            mAngleDelta = 0;
        } else {
            s16 diff = (angle - mPrevAngle);
            int val = mAngleDelta;
            int *p;
            /* A single-frame angle change of more than 100 against the running
             * total's direction restarts it. */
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

/* Source order is construction order: model file 1153, collision file 1154.
 * __sinit_d_a_obj_pile.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gPileModelFile(ASSET_PILE_BMD);
ClsnFile gPileCollisionFile(ASSET_PILE_KCL);
