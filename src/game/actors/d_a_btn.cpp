//cpp
/**
 * Whomp and King Whomp (profiles BATAN / BATANKING, RTTI daBtn_c). One class
 * serves both; mIsKing (actor ID 0xa5) picks the model, the animation set,
 * the hit points and most tunings.
 *
 * Behavior runs one handler per mState out of the pointer-to-member table
 * sBtnStates, which the static initializer fills at load:
 *    0 UpdateWaiting  waiting (the king's introduction talk)
 *    1 UpdateWalking  walking
 *    2 UpdateKingWalking  the king walking
 *    3 UpdateLeaningIn  leaning in
 *    4 UpdateFallingOnFace  falling on its face
 *    5 UpdateSlammingDown  slamming down
 *    6 UpdateGettingUp  lying flat, getting up
 *    7 UpdateTurningBack  turning back
 *    8 UpdateDefeated  defeated
 *    9 UpdateKingBeaten  the king beaten, waiting to go
 *   10 UpdateWobbling  wobbling from a hit in front
 *   11 UpdateKnockedOver  knocked over from behind
 * The handler names are coined; EAD's are unknown. Where the N64 Whomp has
 * the same routine (whomp.inc.c in the public n64decomp/sm64), the helper
 * takes its N64 name: PlaySfxFromPoundAnimation, OnGround, KingOnGround.
 *
 * The file tables: sBattanAnimationFiles holds the plain Whomp's five
 * animation handles and, from sBattanKingAnimationFiles on, the king's six, read
 * as [mIsKing * 5 + n] (slot 3 is the walk, slot 2 the getting-up). The
 * model handles are gBattanModelFile (plain) / gBattanKingModelFile (king), the
 * king's face texture gBattanKingTextureSequenceFile, the collision meshes sBtnCollisionFiles[2].
 *
 * Known limits:
 * - OnHitByEgg's one caller is daYegg_c::HandleWallHit, a Yoshi egg hitting
 *   the body; the call's relocation is ambiguous across ov077..ov080.
 * - Btn_GetBodyCenter is really a Vector3-by-value member of daBtn_c, but
 *   that spelling gives the named return local its own stack home (no NRVO,
 *   +0xc): it stays a free function and callers use the vecret view.
 * - StoodOnCallback is the mesh collider's contact-callback trampoline;
 *   its first parameter is the collider, not the object, so it stays free.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm emits one .text
 * section per function in the reverse of source order.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_btn_AssetId {
    ASSET_BATTAN_BMD = 0x029c,
    ASSET_BATTAN_KCL = 0x029d,
    ASSET_BATTAN_ATTACK01_BCA = 0x029e,
    ASSET_BATTAN_ATTACK02_BCA = 0x029f,
    ASSET_BATTAN_RECOVER_BCA = 0x02a0,
    ASSET_BATTAN_WALK_BCA = 0x02a1,
    ASSET_BATTAN_WALKSTART_BCA = 0x02a2,
    ASSET_BATTAN_KING_BMD = 0x02a3,
    ASSET_BATTAN_KING_BTP = 0x02a4,
    ASSET_BATTAN_KING_KCL = 0x02a5,
    ASSET_BATTAN_KING_ATTACK01_BCA = 0x02a6,
    ASSET_BATTAN_KING_ATTACK02_BCA = 0x02a7,
    ASSET_BATTAN_KING_DAMAGE_BCA = 0x02a8,
    ASSET_BATTAN_KING_RECOVER_BCA = 0x02a9,
    ASSET_BATTAN_KING_WALK_BCA = 0x02aa,
    ASSET_BATTAN_KING_WALKSTART_BCA = 0x02ab
};

#include "CLPS.h"
#include "daBtn_c.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Message.h"
#include "dCamera_c.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "player_talk_ids.h"
#include "enemy_death_ids.h"

/* daBtn_c::mSubState in UpdateWaiting (the king's greeting). */
#define INTRO_STEP_WAIT_PLAYER 0
#define INTRO_STEP_TURN_TO_PLAYER 1
#define INTRO_STEP_TALK 2
#define INTRO_STEP_WAIT_MSG_OPEN 3
#define INTRO_STEP_WAIT_MSG_CLOSE 4
#define INTRO_STEP_WAIT_TALK_END 5
#define INTRO_STEP_START_WALKING 6

/* daBtn_c::mSubState while lying flat (state 6): below LIE_STEP_HURT_DONE the class's own handler runs. */
#define LIE_STEP_IDLE 0
#define LIE_STEP_HURT_DONE 10
#define LIE_STEP_GET_UP 11

/* daBtn_c::mSubState in UpdateDefeated (king only). */
#define DEFEAT_STEP_START_TALK 0
#define DEFEAT_STEP_MESSAGE 1
#define DEFEAT_STEP_WAIT_TALK_END 2
#define DEFEAT_STEP_SPAWN_STAR 3

/* daBtn_c::mState, the index into sBtnStates. */
#define STATE_WAITING 0
#define STATE_WALKING 1
#define STATE_KING_WALKING 2
#define STATE_LEANING_IN 3
#define STATE_FALLING_ON_FACE 4
#define STATE_SLAMMING_DOWN 5
#define STATE_GETTING_UP 6
#define STATE_TURNING_BACK 7
#define STATE_DEFEATED 8
#define STATE_KING_BEATEN 9
#define STATE_WOBBLING 10
#define STATE_KNOCKED_OVER 11

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_YOSHI_EGG 9
#define ACTOR_BATANKING 165
#define ACTOR_PLAYER 191

/* Animation files: five per kind in sBattanAnimationFiles (six for the king's own list),
   indexed mIsKing * BATTAN_NUM_ANIMS + slot. */
#define BATTAN_NUM_ANIMS 5
#define BATTAN_KING_NUM_ANIMS 6
#define BATTAN_ANIM_LEAN 0 /* the slot SetAnim plays when it leans in or is knocked over */
#define BATTAN_ANIM_LIE 1
#define BATTAN_ANIM_GET_UP 2
#define BATTAN_ANIM_WALK 3
#define BATTAN_ANIM_RECOVER 4
#define BATTAN_KING_HIT_POINTS 3
#define BATTAN_KING_COINS 4 /* mCoinsLeft at spawn, king */
#define BATTAN_SMALL_COINS 6 /* mCoinsLeft at spawn, small */
#define BTN_KING_DEFEAT_COINS 5
#define BTN_STAR_ID_MASK 0xf /* the star number is param1's low nibble */
#define BTN_STAR_MARKER_TYPE 2 /* TrackStar's markerType */
#define BTN_STAR_SPAWN_HOW 4   /* UntrackAndSpawnStar's howToSpawnStar */
#define BTN_NUM_PLAYERS 4
#define BTN_POS_SHIFT 3
#define BTN_MSG_INTRO 0xa4 /* message the king shows when a player comes near */
#define BTN_MSG_DEFEAT 0xa5 /* message shown at the king's defeat */
#define BTN_INTRO_TALK_DIST 215 /* units from the king at which the intro message is placed */
#define BTN_DEFEAT_TALK_DIST 270
#define BTN_ACTOR_FLAG_TOPPLING 0x2000000 /* dActor_c::mFlags bit set from the lean-in tip-over until it walks again */
#define BTN_WALK_HALT_FIRST_END 7 /* walk frames on which it stands still: up to 7 ... */
#define BTN_WALK_HALT_SECOND_START 0x1e /* ... and 0x1e to 0x26 */
#define BTN_WALK_HALT_SECOND_END 0x26
#define BTN_CHASE_WARMUP_FRAMES 30
#define BTN_LANDING_DUST_DIST 170
#define BTN_LEAN_TIP_FRAME 15 /* lean-in frame at which it falls on its face */
#define BTN_FALL_HOP_FRAMES 8
#define BTN_KING_TIP_LIFT_SLOPE 0x15
#define BTN_SMALL_TIP_LIFT_SLOPE 0xa
#define BTN_HURT_SHAKE_FRAMES 10
#define BTN_KING_EXTRA_LIE_FRAMES 20
#define BTN_LIE_FRAMES 100
#define BTN_MIN_LIE_FRAMES 30
#define BTN_HURT_RECOVER_FRAMES 30
#define BTN_GET_UP_DELAY_FRAMES 12
#define BTN_TIP_LIFT_FRAMES 48 /* entries of sTipLiftCurve per kind */
#define BTN_TURN_FRAMES 32
#define BTN_TURN_WALK_FRAMES 42
#define BTN_WOBBLE_FRAMES 90
#define BTN_WOBBLE_STILL_FRAMES 0x50 /* at or below this many frames left the wobble tilt is zero */
#define BTN_KING_LEAN 400
#define BTN_SMALL_LEAN 200
#define BTN_KING_SHADOW_TILT 425
#define BTN_SMALL_SHADOW_TILT 210
#define BTN_SHADOW_ALPHA 0xf
#define BTN_MESH_TILT_DIV_WAITING 32
#define BTN_MESH_TILT_DIV_KING 48
#define BTN_MESH_TILT_DIV_SMALL 102
#define BTN_MESH_SHIFT_SCALE 0x168
#define BTN_DIST_NONE 0x7fffffff
#define BTN_PUSH_DIST 5 /* units a player is pushed along the body's heading */
#define BTN_KING_BODY_TILT 0x11d
#define BTN_SMALL_BODY_TILT 0x90
#define BTN_APPROACH_DIST 80

/* local extern: include/Sound.h does not declare the layer-3 pair yet. It
   sits outside the extern "C" block below, where the names would come out
   unmangled. */
namespace Sound {
void LoadAndSetMusic_Layer3(unsigned int);
void StopLoadedMusic_Layer3(void);
}

struct CLPS_Block;

extern "C" {
/* ---- this TU ---- */
void Btn_GetBodyCenter(Vector3 *out, daBtn_c *self);
}

int IsStarCollectedInCurLevel(int a);
extern "C" void Sound_SetRange0(void);
void Sound_SetRange3(void);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);
extern "C" {
/* ---- arm9 / ov002 ---- */
int AngleDiff(int, int);
}

extern "C" {
extern void hold_d_a_btn(void *mc, void *kcl, void *mtx, int fix, s16 s, void *clps);
}

/* ---- data ---- */
extern unsigned int gNextActorUpdateMask;
extern u8 gMsgBoxOpen;
extern u8 gNumPlayers;
extern u8 gCurrentStarId;
extern signed char gCurrentSublevel;
extern dCamera_c *gCamera;
extern daPly_c *gPlayers[];
/* The king's collision mesh takes Whomp's Fortress's own CLPS block. The
   relocation's target address is shared by 15 level overlays; residency
   leaves ov015 and ov026, and only ov015 holds a CLPS block there (ov026's
   words are mid-table), so the data settles it. */
extern CLPS_Block sBtnClps;

extern const int sWalkSpeedByKind[2] = {0x00003000, 0x00002000};
extern const int sFallSpeedByKind[2] = {0x00028000, 0x00046000};

/* File-scope resource handles, constructed by the static initializer. */
ModelFile gBattanModelFile(ASSET_BATTAN_BMD);                  /* the plain Whomp's BMD */
ModelFile gBattanKingModelFile(ASSET_BATTAN_KING_BMD);             /* the king's BMD */
TexSeqFile gBattanKingTextureSequenceFile(ASSET_BATTAN_KING_BTP);            /* the king's face BTP */
AnimFile gBattanAttack01AnimationFile(ASSET_BATTAN_ATTACK01_BCA); /* the plain Whomp's BCAs */
AnimFile gBattanAttack02AnimationFile(ASSET_BATTAN_ATTACK02_BCA);
AnimFile gBattanRecoverAnimationFile(ASSET_BATTAN_RECOVER_BCA);
AnimFile gBattanWalkAnimationFile(ASSET_BATTAN_WALK_BCA);
AnimFile gBattanWalkstartAnimationFile(ASSET_BATTAN_WALKSTART_BCA);
AnimFile gBattanKingAttack01AnimationFile(ASSET_BATTAN_KING_ATTACK01_BCA); /* the king's BCAs */
AnimFile gBattanKingAttack02AnimationFile(ASSET_BATTAN_KING_ATTACK02_BCA);
AnimFile gBattanKingRecoverAnimationFile(ASSET_BATTAN_KING_RECOVER_BCA);
AnimFile gBattanKingWalkAnimationFile(ASSET_BATTAN_KING_WALK_BCA);
AnimFile gBattanKingWalkstartAnimationFile(ASSET_BATTAN_KING_WALKSTART_BCA);
AnimFile gBattanKingDamageAnimationFile(ASSET_BATTAN_KING_DAMAGE_BCA);
ClsnFile gBattanCollisionFile(ASSET_BATTAN_KCL);          /* the plain Whomp's KCL */
ClsnFile gBattanKingCollisionFile(ASSET_BATTAN_KING_KCL); /* the king's KCL */

/* Plain Whomp animation handles, then the king's six. */
extern AnimFile *const sBattanAnimationFiles[5] = {
    &gBattanAttack01AnimationFile, &gBattanAttack02AnimationFile,  &gBattanRecoverAnimationFile,
    &gBattanWalkAnimationFile,     &gBattanWalkstartAnimationFile,
};
extern AnimFile *const sBattanKingAnimationFiles[6] = {
    &gBattanKingAttack01AnimationFile,  &gBattanKingAttack02AnimationFile,
    &gBattanKingRecoverAnimationFile,   &gBattanKingWalkAnimationFile,
    &gBattanKingWalkstartAnimationFile, &gBattanKingDamageAnimationFile,
};

/* CLPS for the moving mesh, then the two collision handles. */
CLPS_Block sBattanClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
ClsnFile *sBtnCollisionFiles[2] = {
    &gBattanCollisionFile,
    &gBattanKingCollisionFile,
};

int sTipLiftCurve[96] = {
    0x00025000, 0x0002c000, 0x00030000, 0x00034000, 0x00038000, 0x00040000, 0x00046000, 0x0004a000,
    0x0004e000, 0x00054000, 0x00052000, 0x00050000, 0x0004c000, 0x00048000, 0x00044000, 0x00040000,
    0x0003c000, 0x00034000, 0x0002c000, 0x00028000, 0x00024000, 0x00024000, 0x00020000, 0x0001c000,
    0x0001c000, 0x00018000, 0x00014000, 0x00010000, 0x0000c000, 0x00008000, 0x00004000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00053000, 0x00053000, 0x00063000, 0x00078000, 0x00095000, 0x000a8000, 0x000b7000, 0x000c4000,
    0x000c4000, 0x000c4000, 0x000c4000, 0x000be000, 0x000b6000, 0x000ae000, 0x000a8000, 0x0009a000,
    0x0008c000, 0x00088000, 0x00080000, 0x00078000, 0x00070000, 0x00068000, 0x00060000, 0x00058000,
    0x00058000, 0x00058000, 0x00054000, 0x00040000, 0x00030000, 0x0001e000, 0x0000a000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

/* Twelve state handlers. The initializer copies each member pointer into this table. */
daBtn_c::StateFunc sBtnStates[12] = {
    &daBtn_c::UpdateWaiting,    &daBtn_c::UpdateWalking,       &daBtn_c::UpdateKingWalking,
    &daBtn_c::UpdateLeaningIn,  &daBtn_c::UpdateFallingOnFace, &daBtn_c::UpdateSlammingDown,
    &daBtn_c::UpdateGettingUp,  &daBtn_c::UpdateTurningBack,   &daBtn_c::UpdateDefeated,
    &daBtn_c::UpdateKingBeaten, &daBtn_c::UpdateWobbling,      &daBtn_c::UpdateKnockedOver,
};

/* OnAimedAtWithEggReturnVec's view of Btn_GetBodyCenter: the (out, this)
   pair of the definition is exactly the hidden-return-pointer shape of a
   Vector3-by-value call, so this view lets the virtual forward to it. */
namespace vecret {
extern "C" Vector3 Btn_GetBodyCenter(void *thiz);
}

daBtn_c *daBtn_c_classInit_BATAN() {
    return new daBtn_c();
}

daBtn_c *daBtn_c_classInit_BATANKING() {
    return new daBtn_c();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Load the class's model, animations (and the king's face texture), set up
   the shadow, the collision mesh and the wall probe, record the spawn pose,
   and start waiting (state 0) on the walk animation. The king claims its
   star marker, and does not come back once that star is collected. */
int daBtn_c::InitResources() {
    int animIdx;
    u8 idx;
    void *bmd;
    void *anim;
    int i;

    if (IsActorID(this, ACTOR_BATANKING)) {
        mIsKing = 1;
        bmd = dExtSimpleModel_c::LoadFile(gBattanKingModelFile);
        mAnmModel.SetFile((BMD_File *)bmd, 1, -1);
        animIdx = 0;
        do {
            dExtFrameCtrl_c::LoadFile(*sBattanKingAnimationFiles[animIdx]);
            animIdx += 1;
        } while (animIdx < BATTAN_KING_NUM_ANIMS);
        dExtAnmTexPat_c::LoadFile(gBattanKingTextureSequenceFile);
    } else {
        mIsKing = 0;
        bmd = dExtSimpleModel_c::LoadFile(gBattanModelFile);
        mAnmModel.SetFile((BMD_File *)bmd, 1, -1);
        animIdx = 0;
        do {
            dExtFrameCtrl_c::LoadFile(*sBattanAnimationFiles[animIdx]);
            animIdx += 1;
        } while (animIdx < BATTAN_NUM_ANIMS);
    }

    idx = mIsKing;
    dBgW_Kc::LoadFile(*sBtnCollisionFiles[idx]);

    if (mShadowModel.InitCuboid() == 0) {
        return 0;
    }

    if (mIsKing != 0) {
        mHitPoints = BATTAN_KING_HIT_POINTS;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gBattanKingModelFile.filePtr,
                                 *(BTP_File *)gBattanKingTextureSequenceFile.filePtr);
        mTextureSequence.SetFile(*(BTP_File *)gBattanKingTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        mTextureSequence.speed = FX32_ONE;
        mTextureSequence.currFrame = 0;
        mStarID = (param1 & BTN_STAR_ID_MASK);
        mTrackStarID = TrackStar(mStarID, BTN_STAR_MARKER_TYPE);
    } else {
        mHitPoints = 1;
    }

    UpdateModelAndShadow();
    UpdateClsnMatrix();

    idx = mIsKing;
    if (idx == 0) {
        mMovingMeshCollider.dBgW_KcMbg::SetFile((KCL_File *)sBtnCollisionFiles[idx]->filePtr,
                                                mMeshMatrix, FX32_CONST(0.0999), mAngle.y, sBattanClpsBlock);
    } else {
        mMovingMeshCollider.dBgW_KcMbg::SetFile((KCL_File *)sBtnCollisionFiles[idx]->filePtr,
                                                mMeshMatrix, FX32_CONST(1.0), mAngle.y, sBtnClps);
    }

    mMovingMeshCollider.SetShallowOnly();
    mMovingMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    {
        Vector3 depthDir;
        depthDir.x = 0;
        depthDir.y = 0;
        depthDir.z = FX32_ONE;
        mMovingMeshCollider.SetDepthDir(&depthDir);
    }

    mMovingMeshCollider.SetDepthDirMinDot(FX32_CONST(0.707));

    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    mState = STATE_WAITING;
    mTargetAngle = mPrevAngle.y;
    mSubState = 0;
    mSubTimer = 0;

    idx = mIsKing;
    anim = sBattanAnimationFiles[idx * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr;
    mAnmModel.SetAnim((BCA_File *)anim, ANIM_LOOP, FX32_ONE, 0);

    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mSpawnAngleX = mAngle.x;
    mSpawnAngleY = mAngle.y;
    mSpawnAngleZ = mAngle.z;

    if (mIsKing != 0) {
        mVertAccel = -FX32_CONST(8);
    } else {
        mVertAccel = -FX32_CONST(4.5);
    }
    mTerminalVelocity = -FX32_CONST(49);

    mPounded = 0;
    mTouched = 0;

    if (mIsKing != 0) {
        mCoinsLeft = BATTAN_KING_COINS;
    } else {
        mCoinsLeft = BATTAN_SMALL_COINS;
    }

    mTipLift = 0;
    mShouldRender = 1;
    mPlayerSquashed = 0;
    mResumePending = 0;
    mStateTimer = 0;

    i = 0;
    do {
        mPlayers[i] = 0;
        i += 1;
    } while (i < BTN_NUM_PLAYERS);

    {
        s32 cnt = gNumPlayers;
        if (cnt > 0) {
            i = 0;
            do {
                daPly_c *v = gPlayers[i];
                mPlayers[i] = v;
                i += 1;
            } while (i < cnt);
        }
    }

    if (mIsKing != 0 && gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && gCurrentStarId != 1 &&
        IsStarCollectedInCurLevel(1) != 0) {
        MarkForDestruction();
        return 0;
    }

    return 1;
}

/* Per frame: the king claims the camera's target while a player is within
   0x1770000 (except once beaten), then survey the players, move, keep off
   ledges, collide with the walls, run the state handler, pose the model and
   shadow, and pose the collision mesh whenever it is live. */
int daBtn_c::Behavior() {
    if (mIsKing != 0 && mState != STATE_KING_BEATEN) {
        if (DistToCPlayer() < FX32_CONST(6000)) {
            /* gCamera is the camera (symbols/verified.tsv: CAMERA).
               While the player is within 0x1770000 the king asks the camera
               to frame him each frame, as daBombking_c::Behavior does. */
            gCamera->mFramedActor = this;
        }
    }

    TrackNearestPlayers();
    UpdatePos(0);

    if (mHorzSpeed != 0) {
        if (IsGoingOffCliff(mWithMeshClsn, FX32_CONST(60), DEG(56.997), false, false, FX32_CONST(50))) {
            /* The step would leave the ledge: rewind to last frame's position. */
            mPos.x = mSafePos.x;
            mPos.y = mSafePos.y;
            mPos.z = mSafePos.z;
        } else {
            mSafePos.x = mPos.x;
            mSafePos.y = mPos.y;
            mSafePos.z = mPos.z;
        }
    } else {
        mSafePos.x = mPos.x;
        mSafePos.y = mPos.y;
        mSafePos.z = mPos.z;
    }

    UpdateWMClsn(mWithMeshClsn, 0);

    {
        int idx = mState;
        StateFunc *step = &sBtnStates[idx];
        (this->**step)();

        {
            /* mStateTimer counts frames spent in the current state: it is
               incremented here and reset the moment the handler changed mState. */
            mStateTimer++;
            if (idx != mState) {
                mStateTimer = 0;
                mSubState = 0;
            }
        }
    }

    UpdateModelAndShadow();

    if (IsClsnOutOfRange(0) == 0 || EnableClsnNearEgg() != 0) {
        UpdateClsnMatrix();
    }

    mTouched = 0;
    return 1;
}

int daBtn_c::Render() {
    if (mShouldRender == 0)
        return 1;
    if (mIsKing != 0)
        mTextureSequence.Update(mAnmModel.data);
    mAnmModel.Render(0);
    return 1;
}

int daBtn_c::CleanupResources() {
    int i;
    if (mMovingMeshCollider.IsEnabled())
        mMovingMeshCollider.Disable();
    sBtnCollisionFiles[mIsKing]->Release();
    if (mIsKing) {
        gBattanKingModelFile.Release();
        for (i = 0; i < BATTAN_KING_NUM_ANIMS; i++)
            sBattanKingAnimationFiles[i]->Release();
        gBattanKingTextureSequenceFile.Release();
    } else {
        gBattanModelFile.Release();
        for (i = 0; i < BATTAN_NUM_ANIMS; i++)
            sBattanAnimationFiles[i]->Release();
    }
    return 1;
}

/* State 0, waiting. A plain Whomp wakes (state 1) when a player comes
   within 0x3e8000. The king instead holds its introduction: once the
   nearest player stands close (0x190000) and not far below it, start a
   talk, turn to face them, show message 0xa4, swap the music while the
   message box is up, and after the talk ends start walking (state 2). */
void daBtn_c::UpdateWaiting() {
    Vector3 pos;

    if (mAnmModel.Finished() != 0) {
        mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    if (mIsKing != 0) {
        mAnmModel.Advance();
        mAnmModel.speed = FX32_ONE;

        switch (mSubState) {
        case INTRO_STEP_WAIT_PLAYER:
            if (mNearestDist < FX32_CONST(400)) {
                daPly_c *p = mPlayers[mNearestPlayer];
                if (p->mPos.y >= mPos.y - FX32_CONST(10)) {
                    if (p->StartTalk(*this, true) != 0) {
                        mSubState++;
                    }
                    break;
                }
            }
            mHitPoints = BATTAN_KING_HIT_POINTS;
            break;
        case INTRO_STEP_TURN_TO_PLAYER:
            if (ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(11.25)) != 0) {
                mSubState++;
            }
            mAngle.y = mPrevAngle.y;
            break;
        case INTRO_STEP_TALK:
            if (mPlayers[mNearestPlayer]->GetTalkState() == PLAYER_TALK_STARTING) {
                u16 ang;
                int y;
                {
                    daPly_c *p = mPlayers[mNearestPlayer];
                    int *src = &p->mPos.x;
                    pos.x = src[0];
                    pos.y = src[1];
                    pos.z = src[2];
                }
                ang = ::Vec3_HorzAngle(&pos, &mPos);
                y = pos.y + FX32_CONST(150);
                pos.x = FX_SinIdx(ang >> 4) * BTN_INTRO_TALK_DIST + pos.x;
                pos.z = FX_CosIdx(ang >> 4) * BTN_INTRO_TALK_DIST + pos.z;
                pos.y = y;
                if (mPlayers[mNearestPlayer]->ShowMessage(*this, BTN_MSG_INTRO, &pos, 0, 0) != 0) {
                    mSubState++;
                    Message::PrepareTalk();
                    PlayBank3SoundAt(NCS_SE_SCT_BTK_VOICE, &mCamSpacePos);
                }
            }
            break;
        case INTRO_STEP_WAIT_MSG_OPEN:
            if (gMsgBoxOpen != 0) {
                mSubState++;
            }
            break;
        case INTRO_STEP_WAIT_MSG_CLOSE:
            if (gMsgBoxOpen == 0) {
                Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
                Sound_SetRange3();
                Message::EndTalk();
                mSubState++;
            }
            break;
        case INTRO_STEP_WAIT_TALK_END:
            if (mPlayers[mNearestPlayer]->GetTalkState() == PLAYER_TALK_NONE) {
                mSubState++;
            }
            break;
        case INTRO_STEP_START_WALKING:
            mState = STATE_KING_WALKING;
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE,
                              0);
            break;
        }
        PlaySfxFromPoundAnimation();
    } else {
        if (mNearestDist < FX32_CONST(1000)) {
            mState = STATE_WALKING;
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE,
                              0);
        }
        mAnmModel.Advance();
    }
}

/* State 1, the plain Whomp's walk: advance on the walk cycle (standing
   still for its first frames), play the footsteps, and head back (state 7)
   once 0x2bc000 from the spawn point -- 0xc8000 in level 0x27. A player
   dead ahead within 0xc8000 starts the lean (state 3); within 0x5dc000 the
   pace picks up. */
void daBtn_c::UpdateWalking() {
    unsigned int frame;
    int king; /* an int copy of idx: indexing sWalkSpeedByKind by the u8 changes the code */
    u8 idx;
    unsigned int q;
    AnimFile *walk;
    BCA_File *cur;
    void *want;
    int lim;

    idx = mIsKing;
    q = mAnmModel.currFrame;
    walk = sBattanAnimationFiles[((int)idx * BATTAN_NUM_ANIMS) + BATTAN_ANIM_WALK];
    cur = mAnmModel.file;
    want = walk->filePtr;
    frame = (unsigned short)(q >> 12);

    if (cur != want) {
        if (frame < 3) { /* stands still for the first three frames of the animation it is playing */
            mHorzSpeed = 0;
        } else {
            king = idx;
            mHorzSpeed = sWalkSpeedByKind[king];
        }
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE,
                              0);
        }
    } else {
        king = idx;
        mHorzSpeed = sWalkSpeedByKind[king];
    }

    if (gCurrentSublevel == SUBLEVEL_KOOPA3_MAP)
        lim = FX32_CONST(200);
    else
        lim = FX32_CONST(700);
    mAnmModel.speed = FX32_ONE;
    if (::Vec3_HorzDist(&mPos, &mSpawnPos) > lim) {
        mState = STATE_TURNING_BACK;
        mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE, 0);
        mFlags &= ~BTN_ACTOR_FLAG_TOPPLING;
    } else {
        if (mFrontDist < FX32_CONST(1500)) {
            mHorzSpeed = FX32_CONST(9);
            mAnmModel.speed = sWalkSpeedByKind[mIsKing];
        }
        if (mAnmModel.file == sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr) {
            if (mFrontDist < FX32_CONST(200)) {
                mState = STATE_LEANING_IN;
                mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS]->filePtr, ANIM_PLAY_ONCE,
                                  FX32_ONE, 0);
            }
        }
    }

    if (mAnmModel.file == sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr) {
        if (frame <= BTN_WALK_HALT_FIRST_END || (frame >= BTN_WALK_HALT_SECOND_START && frame <= BTN_WALK_HALT_SECOND_END)) {
            mHorzSpeed = 0;
            if (mStepPlayed == 0) {
                mStepPlayed = 1;
                PlayBank3SoundAt(NCS_SE_SCT_BTN_WALK, &mCamSpacePos);
            }
        } else {
            mStepPlayed = 0;
        }
    }

    mAnmModel.Advance();
}

/* State 2, the king's walk: turn toward the nearest player and shove them
   aside (PushNearestPlayer), speed up within 0x5dc000 and lean (state 3)
   at a non-mega player dead ahead within 0x190000. If the nearest player
   ends up more than 0x37f000 below, give up: restore the music and put the
   king back where and how it spawned, waiting (state 0). */
void daBtn_c::UpdateKingWalking() {
    daPly_c *r;

    if (mAnmModel.file != sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr) {
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE,
                              0);
        }
    }

    mHorzSpeed = sWalkSpeedByKind[mIsKing];
    mAnmModel.speed = FX32_ONE;
    PushNearestPlayer();

    ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(2.812));
    mAngle.y = mPrevAngle.y;

    if (mStateTimer > BTN_CHASE_WARMUP_FRAMES) {
        if (mFrontDist < FX32_CONST(1500)) {
            mHorzSpeed = FX32_CONST(13.5);
            mAnmModel.speed = FX32_CONST(3);
        }
        r = mPlayers[mFrontPlayer];
        if (r->mIsMega == 0) {
            if (mFrontDist < FX32_CONST(400)) {
                mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS]->filePtr, ANIM_PLAY_ONCE,
                                  FX32_ONE, 0);
                mState = STATE_LEANING_IN;
            }
        }
    }

    PlaySfxFromPoundAnimation();
    mAnmModel.Advance();

    r = mPlayers[mNearestPlayer];
    if (r != 0) {
        if (mPos.y - r->mPos.y <= FX32_CONST(895))
            return;
    }

    {
        s16 t;
        void *anim;
        int five;
        AnimFile *const *tab;
        dExtAnmModel_c *ma;

        Sound::StopLoadedMusic_Layer3();
        Sound_SetRange0();
        mState = STATE_WAITING;
        mPos.x = mSpawnPos.x;
        mPos.y = mSpawnPos.y;
        five = BATTAN_NUM_ANIMS;
        mPos.z = mSpawnPos.z;
        tab = sBattanAnimationFiles;
        t = mSpawnAngleX;
        ma = &mAnmModel;
        mAngle.x = t;
        t = mSpawnAngleY;
        mAngle.y = t;
        t = mSpawnAngleZ;
        mAngle.z = t;
        t = mSpawnAngleX;
        mPrevAngle.x = t;
        t = mSpawnAngleY;
        mPrevAngle.y = t;
        t = mSpawnAngleZ;
        mPrevAngle.z = t;
        mTextureSequence.currFrame = 0;
        mHorzSpeed = 0;
        anim = tab[mIsKing * five + BATTAN_ANIM_WALK]->filePtr;
        (ma)->SetAnim((BCA_File *)anim, ANIM_LOOP, FX32_ONE, 0);
    }
}

/* N64: whomp_play_sfx_from_pound_animation. The walk cycle's footfalls: on the walk animation, frames 0..7 and
   0x1e..0x26 are a foot coming down -- stop, and once per footfall play the
   step, shake the camera (unless flag 0x800000 of gNextActorUpdateMask is set) and
   kick up dust beside the body, left or right by the frame. */
void daBtn_c::PlaySfxFromPoundAnimation() {
    unsigned int frame;
    Vector3 v[2];
    s16 t;
    s32 px, pz;

    {
        unsigned int q;
        u8 i;
        AnimFile *e;
        BCA_File *cur;
        void *want;
        i = mIsKing;
        q = mAnmModel.currFrame;
        e = sBattanAnimationFiles[i * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK];
        cur = mAnmModel.file;
        want = e->filePtr;
        frame = (unsigned short)(q >> 12);
        if (cur != want)
            return;
    }

    if (frame <= BTN_WALK_HALT_FIRST_END || (frame >= BTN_WALK_HALT_SECOND_START && frame <= BTN_WALK_HALT_SECOND_END)) {
        mHorzSpeed = 0;
        if (mStepPlayed != 0)
            return;
        mStepPlayed = 1;
        PlayBank3SoundAt(NCS_SE_SCT_BTN_WALK, &mCamSpacePos);

        if ((gNextActorUpdateMask & ACTOR_UPDATE_MASK_TALK) == 0) {
            v[1].x = mPos.x;
            v[1].y = mPos.y;
            v[1].z = mPos.z;
            Earthquake(v[1], FX32_CONST(800));
        }

        {
            s16 a0 = mAngle.y;
            s16 a1 = mBodyYaw;
            s32 py;
            px = mPos.x;
            v[0].x = px;
            py = mPos.y;
            t = (a0 + a1 + DEG(90));
            v[0].y = py;
            pz = mPos.z;
            v[0].z = pz;
            v[0].y = py + FX32_CONST(40);
        }

        if (frame <= BTN_WALK_HALT_FIRST_END) {
            s16 sn = FX_SinIdx((u16)t >> 4);
            s16 cs = FX_CosIdx((u16)t >> 4);
            v[0].x = px - sn * BTN_LANDING_DUST_DIST;
            v[0].z = pz - cs * BTN_LANDING_DUST_DIST;
        } else {
            s16 sn = FX_SinIdx((u16)t >> 4);
            s16 cs = FX_CosIdx((u16)t >> 4);
            v[0].x = px + sn * BTN_LANDING_DUST_DIST;
            v[0].z = pz + cs * BTN_LANDING_DUST_DIST;
        }
        Particle::System::NewSimple(kPtclLandingDust, v[0].x, v[0].y, v[0].z);
    } else {
        mStepPlayed = 0;
    }
}

/* State 3, the lean: stand still until the topple animation reaches frame
   15, then start falling (state 4). */
void daBtn_c::UpdateLeaningIn() {
    mHorzSpeed = 0;
    mAnmModel.Advance();
    if (!mAnmModel.WillHitFrame(BTN_LEAN_TIP_FRAME))
        return;
    mState = STATE_FALLING_ON_FACE;
    mFlags |= BTN_ACTOR_FLAG_TOPPLING;
}

/* State 4, the fall: keep the mesh collider live, hop on the first frame,
   and from frame 8 tip forward with a growing mPitchSpeed until the body is
   flat (mAngle.x 0x4000), which lands it in state 5. The mesh is raised with
   the tilt so the face stays on the ground. */
void daBtn_c::UpdateFallingOnFace() {
    mMovingMeshCollider.ClearShallowOnly();
    mMovingMeshCollider.SetDepthByDir();
    mAnmModel.Advance();
    if (mStateTimer == 0)
        mSpeed.y = sFallSpeedByKind[mIsKing];
    if (mStateTimer < BTN_FALL_HOP_FRAMES)
        return;
    if (mIsKing) {
        mPitchSpeed += DEG(1.67);
    } else {
        mPitchSpeed += DEG(1.406);
    }
    mAngle.x += mPitchSpeed;
    if (mAngle.x > DEG(90)) {
        mPitchSpeed = 0;
        mAngle.x = DEG(90);
        mState = STATE_SLAMMING_DOWN;
        PlayBank3SoundAt(NCS_SE_SCT_BTN_PRESS, &mCamSpacePos);
    }
    if (mIsKing) {
        mTipLift = mAngle.x * BTN_KING_TIP_LIFT_SLOPE;
        if (mTipLift >= FX32_CONST(83))
            mTipLift = FX32_CONST(83);
    } else {
        mTipLift = mAngle.x * BTN_SMALL_TIP_LIFT_SLOPE;
        if (mTipLift >= FX32_CONST(37))
            mTipLift = FX32_CONST(37);
    }
}

/* State 5, the slam: once the face hits the ground, stop falling, freeze
   the mesh collider, shake the camera, start the lying-down animation and
   move to state 6; from then on the collider's contact callback is the
   veneer above. The king lands with a heavier dust burst. */
void daBtn_c::UpdateSlammingDown() {
    Vector3 v;
    Vector3 a;
    Vector3 b;
    if (mSubState)
        return;
    if (!mWithMeshClsn.IsOnGround())
        return;
    mSpeed.y = 0;
    mMovingMeshCollider.ClearDepthByDir();
    mMovingMeshCollider.SetShallowOnly();
    mSubState++;
    mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_LIE]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                      0);
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    Earthquake(v, FX32_CONST(2000));
    mState = STATE_GETTING_UP;
    mMovingMeshCollider.SetStoodOnCallback(daBtn_c::StoodOnCallback);
    if (mIsKing != 0) {
        Btn_GetBodyCenter(&a, this);
        SpawnBossLandingDust(&a, 0);
    } else {
        Btn_GetBodyCenter(&b, this);
        LandingDustAt(b, false);
    }
}

/* The mesh collider's contact callback while the body lies flat: drops the
   collider argument and forwards (actor, other). long_calls emits the pooled
   `ldr ip,[pc,#8]; bx ip` absolute tail-call; bracketed closed immediately
   because it is positional. */
#pragma long_calls on
void daBtn_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daBtn_c *>(owner)->OnStoodOn(other);
}
#pragma long_calls off

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* Contact from the lying body's back. Only players count. A contact that
   daPly_c::IsGroundPounding accepts is a hit: it arms mPounded and remembers the
   player (the king ignores it while a resumed state 0 is pending). Any
   other touch pays out one coin per contact while mCoinsLeft lasts -- for
   the king only when the player stands at least 0x2bc000 above it in
   states 1 and 2. */
void daBtn_c::OnStoodOn(dActor_c *other) {
    /* v1/v2 take the player's position; w1/w2 are the copies handed to
       SpawnCoins. All four are stored, as in the ROM. */
    Vector3 v1, v2;
    Vector3 w1, w2;
    if (!IsPlayerActor(other))
        return;
    mTouched = 1;
    if (((daPly_c *)other)->IsGroundPounding() != 0) {
        if (mResumePending != 0 && mIsKing != 0) {
            if (mResumeState == STATE_WAITING)
                return;
        }
        mPounded = 1;
        mPounder = (daPly_c *)other;
        return;
    }
    if (mCoinGiven != 0)
        return;
    if (mIsKing == 0) {
        if (DecIfAbove0_Byte(&mCoinsLeft) == 0)
            return;
        const Vector3 &p = other->mPos;
        v1 = p;
        w1 = v1;
        SpawnCoins(w1, 1, FX32_CONST(8), 0);
        mCoinGiven = 1;
        return;
    }
    {
        u32 t = mState;
        if (t - 1 > 1)
            return;
        const Vector3 &p = other->mPos;
        v2 = p;
        if (v2.y - mPos.y < FX32_CONST(700))
            return;
        if (DecIfAbove0_Byte(&mCoinsLeft) == 0)
            return;
        w2 = v2;
        SpawnCoins(w2, 1, FX32_CONST(8), 0);
        mCoinGiven = 1;
        return;
    }
}

/* N64: king_whomp_on_ground. The king's lying-down phase of state 6. A ground-pound on its back
   (mPounded) costs a hit point, with a sound and a burst at the player's
   feet: the last one defeats it (state 8), any other swaps the face texture
   and moves on to the hurt shake -- ten frames of bobbing -- before phase
   10 gets it up. */
void daBtn_c::KingOnGround() {
    mAnmModel.Advance();
    mCoinGiven = 0;
    if (mSubState == LIE_STEP_IDLE) {
        if (mPounded != 0) {
            mPounded = 0;
            mHitPoints--;
            PlayBank3SoundAtPosition(NCS_SE_SCT_BTK_DOWN, &mCamSpacePos);
            {
                s32 *p = &mPounder->mPos.x;
                Particle::System::NewSimple(kPtclWhompPounded, p[0], p[1], p[2]);
            }
            if (mHitPoints == 0) {
                mAnmModel.SetAnim((BCA_File *)gBattanKingDamageAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mState = STATE_DEFEATED;
            } else {
                mAnmModel.SetAnim((BCA_File *)gBattanKingDamageAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mPounder = 0;
                mTextureSequence.Advance();
                mSubState++;
            }
        }
        mSubTimer = 0;
        return;
    } else {
        unsigned short v;
        mSubTimer++;
        v = mSubTimer;
        if (v <= BTN_HURT_SHAKE_FRAMES) {
            if (v % 2) {
                mPos.y += FX32_CONST(16);
            } else {
                mPos.y -= FX32_CONST(16);
            }
            return;
        }
        mSubState = LIE_STEP_HURT_DONE;
        mSubTimer = 0;
    }
}

/* N64: whomp_on_ground. The plain Whomp's lying-down phase of state 6: a ground-pound on its
   back (mPounded) pays out five coins and defeats it (state 8); a plain
   touch only advances the phase, and letting go resets it. */
void daBtn_c::OnGround() {
    /* v1 is a second copy of the coin point that the ROM also stores;
       dropping it shrinks the function 0xe8 -> 0xd8. */
    Vector3 v1;
    Vector3 w1;
    mAnmModel.Advance();
    if (mSubState == LIE_STEP_IDLE) {
        if (mTouched != 0) {
            if (mPounded != 0) {
                int x = mPos.x;
                v1.x = x;
                int y = mPos.y;
                v1.y = y;
                int z = mPos.z;
                y = y + FX32_CONST(120);

                w1.x = x;
                v1.z = z;
                w1.z = z;
                v1.y = y;
                w1.y = y;

                SpawnCoins(w1, BTN_KING_DEFEAT_COINS, FX32_CONST(8), 0);
                mState = STATE_DEFEATED;
            } else {
                mSubState++;
            }
        } else {
            mCoinGiven = 0;
        }
    } else {
        if (mTouched == 0)
            mSubState = LIE_STEP_IDLE;
    }
}

/* State 6, lying flat. Phases below 10 belong to the class's own handler
   (the king's hit counting, the plain Whomp's coin/defeat check); after
   100 frames (120 for the king), or 30 once mPlayerSquashed is set, the body
   starts to get up (phase 11). Phase 10, after the king's hurt shake,
   waits 30 frames and gets up too. Phase 11 pitches back up to level, then
   either resumes the state a hit interrupted or walks again (state 1, or 2
   for the king); the mesh lift follows a per-frame table meanwhile. */
void daBtn_c::UpdateGettingUp() {
    u8 st = mSubState;

    if (st < LIE_STEP_HURT_DONE) {
        mHorzSpeed = 0;
        mPitchSpeed = 0;
        mUnusedPitchWordA = 0;
        mUnusedPitchWordB = 0;
        if (mIsKing != 0)
            KingOnGround();
        else
            OnGround();

        {
            int lim = mIsKing * BTN_KING_EXTRA_LIE_FRAMES + BTN_LIE_FRAMES;
            u16 cur = mStateTimer;
            if (cur <= lim) {
                if (mPlayerSquashed != 1)
                    return;
                if (cur <= BTN_MIN_LIE_FRAMES)
                    return;
            }
            mPlayerSquashed = 0;
            mSubState = LIE_STEP_GET_UP;
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_GET_UP]->filePtr, ANIM_PLAY_ONCE,
                              FX32_ONE, 0);
            mSubTimer = 0;
            return;
        }
    }

    if (st == LIE_STEP_HURT_DONE) {
        mAnmModel.Advance();
        mSubTimer++;
        if (mSubTimer <= BTN_HURT_RECOVER_FRAMES)
            return;
        mPlayerSquashed = 0;
        mSubState++;
        mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_GET_UP]->filePtr, ANIM_PLAY_ONCE,
                          FX32_ONE, 0);
        mSubTimer = 0;
        return;
    }

    if (mAngle.x > 0) {
        if (mSubTimer >= BTN_GET_UP_DELAY_FRAMES) {
            mPitchSpeed = -DEG(3.604);
            mAngle.x += mPitchSpeed;
        }
        mSubTimer++;
    } else {
        mPitchSpeed = 0;
        mAngle.x = 0;
        if (mAnmModel.Finished() != 0) {
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_RECOVER]->filePtr, ANIM_PLAY_ONCE,
                              FX32_ONE, 0);

            if (mIsKing == 0) {
                mMovingMeshCollider.SetStoodOnCallback(0);
            }
            mTouched = 0;
            mPounded = 0;
            if (mResumePending != 0) {
                mState = mResumeState;
                mResumePending = 0;
                if (mState == STATE_TURNING_BACK)
                    mResumeState = STATE_KNOCKED_OVER;
                return;
            }
            if (mIsKing != 0)
                mState = STATE_KING_WALKING;
            else
                mState = STATE_WALKING;
            return;
        }
    }

    mAnmModel.Advance();
    {
        u8 v;
        unsigned int q;
        int m;
        v = mIsKing;
        q = mAnmModel.currFrame;
        m = v * BTN_TIP_LIFT_FRAMES;
        mTipLift = sTipLiftCurve[m + ((unsigned short)(q >> 12))];
    }
}

/* State 7, turn back: spin in place 0x400 a frame for 32 frames, then walk
   off at the class's pace and hand over to state 1 after 42. A hit that
   interrupted this state resumes it where it left off. */
void daBtn_c::UpdateTurningBack() {
    if ((unsigned int)(mResumeState - STATE_WOBBLING) <= 1) {
        mSubState = mSavedSubState;
        mStateTimer = mSavedStateTimer + 1;
        mResumeState = STATE_TURNING_BACK;
    }
    if (mSubState == 0) {
        mHorzSpeed = 0;
        mAnmModel.speed = FX32_CONST(2);
        if (mStateTimer >= BTN_TURN_FRAMES) {
            mSubState++;
        } else {
            mPrevAngle.y += DEG(5.625);
            mAngle.y = mPrevAngle.y;
        }
    } else {
        mHorzSpeed = sWalkSpeedByKind[mIsKing];
        if (mStateTimer > BTN_TURN_WALK_FRAMES) {
            mState = STATE_WALKING;
            mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS + BATTAN_ANIM_WALK]->filePtr, ANIM_LOOP, FX32_ONE,
                              0);
        }
    }
    mAnmModel.Advance();
}

/* State 8, defeat. The plain Whomp just bursts into dust and is gone. The
   king first talks: start a conversation with the player that beat it,
   show message 0xa5 beside the nearest player, wait for it to close, then
   burst, spawn its star (star mStarID, from 0x64000 above it) and go. */
void daBtn_c::UpdateDefeated() {
    Vector3 pos;
    Vector3 starPos;
    Vector3 v;
    Vector3 v2;
    Vector3 dp;
    Vector3 dp2;

    if (mIsKing != 0) {
        switch (mSubState) {
        case DEFEAT_STEP_START_TALK:
            if (mPounder->StartTalk(*this, true) == 0)
                return;
            mSubState++;
            return;
        case DEFEAT_STEP_MESSAGE:
            if (mPounder->GetTalkState() != PLAYER_TALK_STARTING)
                return;
            {
                pos = mPlayers[mNearestPlayer]->mPos;
                unsigned short ang = ::Vec3_HorzAngle(&pos, &mPos);
                pos.y += FX32_CONST(50);
                pos.x = FX_SinIdx(ang >> 4) * BTN_DEFEAT_TALK_DIST + pos.x;
                pos.z = FX_CosIdx(ang >> 4) * BTN_DEFEAT_TALK_DIST + pos.z;
                if (mPounder->ShowMessage(*this, BTN_MSG_DEFEAT, &pos, 0, 0) == 0)
                    return;
                mSubState++;
                PlayBank3SoundAt(NCS_SE_SCT_BTK_VOICE, &mCamSpacePos);
            }
            return;
        case DEFEAT_STEP_WAIT_TALK_END:
            if (mPounder->GetTalkState() != PLAYER_TALK_NONE)
                return;
            mSubState++;
            return;
        case DEFEAT_STEP_SPAWN_STAR:
            mState = STATE_KING_BEATEN;
            starPos = mPos;
            starPos.y += FX32_CONST(100);
            PlayBank3SoundAt(NCS_SE_SCT_BTN_PRESS, &mCamSpacePos);
            Sound::StopLoadedMusic_Layer3();
            Sound_SetRange0();
            Btn_GetBodyCenter(&v, this);
            v.y += FX32_CONST(80);
            dp = v;
            TriplePoofDustAt(dp);
            Particle::System::NewSimple(kPtclWhompKingDefeat, v.x, v.y, v.z);
            mShouldRender = 0;
            UntrackAndSpawnStar(mTrackStarID, mStarID, starPos, BTN_STAR_SPAWN_HOW);
            if (mMovingMeshCollider.IsEnabled() != 0)
                mMovingMeshCollider.Disable();
            MarkForDestruction();
            return;
        }
    } else {
        PlayBank3SoundAt(NCS_SE_SCT_BTN_PRESS, &mCamSpacePos);
        Btn_GetBodyCenter(&v2, this);
        v2.y += FX32_CONST(40);
        dp2 = v2;
        PoofDustAt(dp2);
        Particle::System::NewSimple(kPtclWhompDefeat, v2.x, v2.y, v2.z);
        MarkForDestruction();
    }
}

/* State 9: the king has been beaten and is waiting to be destroyed. */
void daBtn_c::UpdateKingBeaten() {}

/* State 10, the hit wobble: rock about the pitch axis for 10 of the 90
   frames the hit armed, then sit level, then put back the state the hit
   interrupted. */
void daBtn_c::UpdateWobbling() {
    if (mWobbleTimer-- != 0) {
        u32 t = mWobbleTimer;
        if (t <= BTN_WOBBLE_STILL_FRAMES) {
            mAngle.x = 0;
            return;
        }
        {
            s32 amp = ((t - BTN_WOBBLE_STILL_FRAMES) << 6);
            u16 ang = (s16)(t << 13);
            mAngle.x = FX_MUL(amp, FX_SinIdx(ang >> 4));
        }
        return;
    }
    mState = mResumeState;
    if (mState == STATE_TURNING_BACK)
        mResumeState = STATE_WOBBLING;
    mResumePending = 0;
}

/* State 11, knocked over from behind: finish the hop, then tip forward like
   state 4 with variant-specific pitch acceleration until flat, landing in
   state 5. While the hop plays the body rises. */
void daBtn_c::UpdateKnockedOver() {
    mAnmModel.Advance();
    if (mAnmModel.Finished()) {
        if (mIsKing)
            mPitchSpeed += DEG(1.23);
        else
            mPitchSpeed += DEG(1.76);
        mAngle.x += mPitchSpeed;
        if (mAngle.x > DEG(90)) {
            mPitchSpeed = 0;
            mAngle.x = DEG(90);
            mState = STATE_SLAMMING_DOWN;
            PlayBank3SoundAt(NCS_SE_SCT_BTN_PRESS, &mCamSpacePos);
        }
        if (mIsKing) {
            mTipLift = mAngle.x * BTN_KING_TIP_LIFT_SLOPE;
            if (mTipLift >= FX32_CONST(83))
                mTipLift = FX32_CONST(83);
        } else {
            mTipLift = mAngle.x * BTN_SMALL_TIP_LIFT_SLOPE;
            if (mTipLift >= FX32_CONST(37))
                mTipLift = FX32_CONST(37);
        }
        return;
    }
    mPos.y += (mIsKing + 1) << 15;
}

/* Keep the mesh collider enabled only near a player: always for a hidden
   body it is off, for the king outside state 0 it is on, otherwise it is on
   while the closest player is within `range` (default: eight clip radii
   from the clip centre). Returns 1 when the collider was left off. */
int daBtn_c::IsClsnOutOfRange(int range) {
    Vector3 v;
    daPly_c *player;
    int dist;
    int y;

    if (mShouldRender == 0) {
        if (mMovingMeshCollider.IsEnabled())
            mMovingMeshCollider.Disable();
        return 1;
    }

    if (mIsKing != 0 && mState != STATE_WAITING) {
        if (!mMovingMeshCollider.IsEnabled())
            mMovingMeshCollider.Enable(this);
        return 0;
    }

    v.x = mPos.x;
    y = mPos.y;
    v.y = y;
    v.z = mPos.z;
    if (range == 0) {
        int radius = mClipRadius;
        v.y = y + mClipOffsetY;
        range = radius << 3;
    }

    player = ClosestPlayer();
    dist = ::Vec3_Dist(&v, &player->mPos);
    if (dist > range) {
        if (mMovingMeshCollider.IsEnabled())
            mMovingMeshCollider.Disable();
        return 1;
    }

    if (!mMovingMeshCollider.IsEnabled())
        mMovingMeshCollider.Enable(this);
    return 0;
}

/* Pose the model from the actor (raised by mTipLift), read the first
   bone's rotation back into mBodyPitch/Yaw/Roll, and drop the shadow: its
   matrix sits under the body's centre, pushed out along the tilt, turned
   to the body's heading. */
void daBtn_c::UpdateModelAndShadow() {
    Vector3 pos;
    Vector3 asr;
    int shadowRad;
    int tiltSin;
    int lean;
    ModelBone *bone;

    Matrix4x3_FromRotationXYZExt(&mAnmModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);

    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = (mPos.y + mTipLift) >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    bone = mAnmModel.data.bones;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;

    mBodyPitch = -bone->rotY;
    mBodyYaw = bone->rotX;
    mBodyRoll = (bone->rotZ - DEG(90));

    if (mIsKing != 0) {
        tiltSin = FX_SinIdx((unsigned short)mAngle.x >> 4);
        lean = tiltSin * BTN_KING_LEAN;
        shadowRad = tiltSin * BTN_KING_SHADOW_TILT + FX32_CONST(200);
    } else {
        tiltSin = FX_SinIdx((unsigned short)mAngle.x >> 4);
        lean = tiltSin * BTN_SMALL_LEAN;
        shadowRad = tiltSin * BTN_SMALL_SHADOW_TILT + FX32_CONST(100);
    }

    pos.x += FX_MUL(lean, FX_SinIdx((unsigned short)mAngle.y >> 4));
    pos.z += FX_MUL(lean, FX_CosIdx((unsigned short)mAngle.y >> 4));

    ::Vec3_Asr(&asr, &pos, BTN_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, asr.x, asr.y, asr.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, (mAngle.y + mBodyYaw));

    mShadowMatrix = gScratchMtx;

    if (mShouldRender == 0)
        return;

    if (mIsKing != 0) {
        DropShadowScaleXYZ(mShadowModel, mShadowMatrix, FX32_CONST(460), FX32_CONST(400), shadowRad, BTN_SHADOW_ALPHA);
    } else {
        DropShadowScaleXYZ(mShadowModel, mShadowMatrix, FX32_CONST(240), FX32_CONST(400), shadowRad, BTN_SHADOW_ALPHA);
    }
    return;
}

/* Pose the collision mesh: the model's matrix turned by the body's bone
   rotation (yaw always; pitch and half the roll except while walking,
   states 1 and 7), squashed vertically as the body tilts, and placed at the
   actor, raised by mTipLift and lowered again by the squash. */
void daBtn_c::UpdateClsnMatrix() {
    s16 a = (mAngle.x + mBodyPitch);
    int s;
    u8 n = mIsKing;
    int off;

    if (a < 0)
        a *= -1;
    s = (s16)(DEG(90) - a);

    if (n) {
        if (mState == STATE_WAITING)
            s = s / BTN_MESH_TILT_DIV_WAITING + FX32_ONE;
        else
            s = s / BTN_MESH_TILT_DIV_KING + FX32_ONE;
    } else {
        s = s / BTN_MESH_TILT_DIV_SMALL;
        s = s + FX32_ONE;
    }

    off = (n + 1) * ((s - FX32_ONE) * BTN_MESH_SHIFT_SCALE);
    mMeshMatrix = mAnmModel.mat4x3;

    Matrix4x3_ApplyInPlaceToRotationY(&mMeshMatrix, mBodyYaw);
    if (mState != STATE_WALKING && mState != STATE_TURNING_BACK) {
        Matrix4x3_ApplyInPlaceToRotationX(&mMeshMatrix, mBodyPitch);
        Matrix4x3_ApplyInPlaceToRotationZ(&mMeshMatrix, (mBodyRoll >> 1));
    }
    Matrix4x3_ApplyInPlaceToScale(&mMeshMatrix, FX32_CONST(1.0), s, FX32_CONST(1.0));

    mMeshMatrix.t.x = mPos.x;
    mMeshMatrix.t.y = mPos.y + mTipLift - off;
    mMeshMatrix.t.z = mPos.z;

    mMovingMeshCollider.Transform(mMeshMatrix, mBodyYaw);
}

/* Survey the watched players: the nearest one (index, distance, bearing into
   mTargetAngle) and the nearest one ahead, within 0x2000 of the heading. */
void daBtn_c::TrackNearestPlayers() {
    s16 minAngle;
    int minDist, minDist2;
    int dist;
    int i;
    s16 angle;
    Vector3 v;

    mTargetAngle = mPrevAngle.y;
    minAngle = mPrevAngle.y;
    minDist2 = BTN_DIST_NONE;
    minDist = BTN_DIST_NONE;
    for (i = 0; i < BTN_NUM_PLAYERS; i++) {
        daPly_c *player = mPlayers[i];
        const Vector3 *p;
        if (player == 0)
            continue;
        p = &player->mPos;
        v.x = p->x;
        v.y = p->y;
        v.z = p->z;
        dist = ::Vec3_HorzDist(&mPos, &v);
        angle = ::Vec3_HorzAngle(&mPos, &v);
        if (dist < minDist) {
            mNearestPlayer = i;
            minDist = dist;
            minAngle = angle;
        }
        if (GetSubtraction(angle, mPrevAngle.y) < DEG(45)) {
            if (dist < minDist2) {
                minDist2 = dist;
                mFrontPlayer = i;
            }
        }
    }
    mNearestDist = minDist;
    mFrontDist = minDist2;
    mTargetAngle = minAngle;
}

void daBtn_c::OnHitByMegaChar(daPly_c &player) {
    if (mIsKing != 0)
        return;
    if (mDeathState == ENEMY_DEATH_INVINCIBLE_CHAR)
        return;
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    Vector3 pos;
    Btn_GetBodyCenter(&pos, this);
    Vector3 dust;
    pos.y = pos.y + FX32_CONST(40);
    dust.x = pos.x;
    dust.y = pos.y;
    dust.z = pos.z;
    PoofDustAt(dust);
    Particle::System::NewSimple(kPtclWhompDefeat, pos.x, pos.y, pos.z);
    MarkForDestruction();
    if (mMovingMeshCollider.IsEnabled() != 0)
        mMovingMeshCollider.Disable();
}

/* The point eggs aim at and dust bursts from: the body's centre, pushed out
   along the tilt (twice as far for the king) and raised by
   OnAimedAtWithEgg's height. OnAimedAtWithEggReturnVec returns exactly this.
   The real reading is a Vector3-by-value member, but spelling it that way
   gives the named local its own stack home (no NRVO, +0xc); the (out, this)
   free form is the byte-exact shape, and the callers that need the member
   view reach it through vecret below. */
extern "C" void Btn_GetBodyCenter(Vector3 *out, daBtn_c *self) {
    out->x = self->mPos.x;
    out->y = self->mPos.y;
    out->z = self->mPos.z;
    {
        int m;
        int d;
        if (self->mIsKing) {
            m = FX_SinIdx((unsigned short)self->mAngle.x >> 4) * BTN_KING_LEAN;
        } else {
            m = FX_SinIdx((unsigned short)self->mAngle.x >> 4) * 0xc8;
        }
        out->x = out->x + FX_MUL(m, FX_SinIdx((unsigned short)self->mAngle.y >> 4));
        d = self->OnAimedAtWithEgg();
        {
            out->y += d;
            out->z = out->z + FX_MUL(m, FX_CosIdx((unsigned short)self->mAngle.y >> 4));
        }
    }
}

/* The king shoves the nearest player aside: if that player is no higher
   than the king and stands inside the band ahead of it (within 0x3c000
   sideways and 0xe1000 along the line to them, measured on the bearing
   mTargetAngle), move them 5 units along the body's heading. Returns 1 when
   it did. */
int daBtn_c::PushNearestPlayer() {
    int v[6]; /* v[0..2]: the player's position as a Vector3; v[3..5] unused */
    int dist, rangle, idx, hc, hs, idx2, nx, nz;
    daPly_c *player;
    s32 *p;
    s16 cosv, sinv, sin2, cos2;
    int a0, a1, a2, raw, ang;
    player = mPlayers[mNearestPlayer];
    p = &player->mPos.x;
    v[0] = p[0];
    v[1] = p[1];
    v[2] = p[2];
    if (v[1] > mPos.y)
        return 0;
    dist = ::Vec3_HorzDist((const ::Vector3 *)v, &mPos);
    a0 = mAngle.y;
    a1 = mBodyYaw;
    a2 = mTargetAngle;
    raw = (a0 + a1) << 16;
    ang = a2 + (raw >> 16);
    rangle = raw >> 16;
    cosv = FX_CosIdx((u16)(s16)ang >> 4);
    hc = FX_MUL(dist, cosv);
    if (hc < 0)
        hc = -hc;
    if (hc <= FX32_CONST(60)) {
        sinv = FX_SinIdx((u16)(s16)ang >> 4);
        hs = FX_MUL(dist, sinv);
        if (hs < 0)
            hs = -hs;
        if (hs <= FX32_CONST(225)) {
            int vx, vy, vz;
            int i;
            sin2 = FX_SinIdx((u16)rangle >> 4);
            cos2 = FX_CosIdx((u16)rangle >> 4);
            vx = v[0];
            vy = v[1];
            vz = v[2];
            nx = sin2 * BTN_PUSH_DIST + vx;
            nz = cos2 * BTN_PUSH_DIST + vz;
            i = mNearestPlayer;
            player = mPlayers[i];
            player->mPos.x = nx;
            player->mPos.y = vy;
            player->mPos.z = nz;
            return 1;
        }
    }
    return 0;
}

s32 daBtn_c::OnAimedAtWithEgg() {
    int idx;
    if (mIsKing != 0) {
        idx = ((unsigned short)mAngle.x >> 4);
        return FX_CosIdx(idx) * BTN_KING_BODY_TILT + FX32_CONST(75);
    }
    idx = ((unsigned short)mAngle.x >> 4);
    return FX_CosIdx(idx) * BTN_SMALL_BODY_TILT + FX32_CONST(36);
}

Vector3 daBtn_c::OnAimedAtWithEggReturnVec() {
    return vecret::Btn_GetBodyCenter(this);
}

/* The mesh collider also stays on while the nearest actor of ID 9 is within
   eight clip radii of the egg-aim point. Returns 1 when it did. */
int daBtn_c::EnableClsnNearEgg() {
    Vector3 v;

    if (mShouldRender == 0)
        return 0;

    dActor_c *closest = ClosestWithActorID(ACTOR_YOSHI_EGG);
    if (closest) {
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.y = v.y + OnAimedAtWithEgg();
        int dist = ::Vec3_Dist(&v, &closest->mPos);
        if (dist < (mClipRadius << 3)) {
            if (!mMovingMeshCollider.IsEnabled())
                mMovingMeshCollider.Enable(this);
            return 1;
        }
    }
    return 0;
}

/* The saves below read mState through this accessor, so it is loaded again
   after the state test, as on the cartridge. Measured: a plain read at either
   save is 0x284 of 0x288 and at both 0x280 (r20: reordered saves, casts,
   `this->` and the negated test chain are all 0x280; r17: the three saves
   as an inline helper 0x280, the state test as a predicate 0x298/0x2d0). */
inline s32 daBtn_c::GetState() const {
    return mState;
}

/* A hit from `other`, judged by where it stood a frame ago (pulled back
   0x50 along its heading) against the body's facing. From the front (within
   0x3c00) the body wobbles (state 10); from behind (beyond 0x4400) it drops
   a coin at the attacker and is knocked over (state 11). Only a walking or
   turning body reacts (states 1, 2, 7, 10), or a waiting one (0) -- for the
   king only before its introduction starts. The interrupted state is saved
   for resuming. The one caller is daYegg_c::HandleWallHit: `other` is the
   Yoshi egg that hit the body. */
void daBtn_c::OnHitByEgg(dActor_c *other) {
    Vector3 v;
    s16 sinv, cosv;
    int ang;

    /* Copied through a pointer: `v = other->mPrevPos` loads the three words
       in a different order and moves the literal pool. */
    {
        int *q = &other->mPrevPos.x;
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
    }

    sinv = FX_SinIdx((u16)other->mPrevAngle.y >> 4);
    cosv = FX_CosIdx(other->mPrevAngle.y >> 4);
    v.x = v.x - sinv * BTN_APPROACH_DIST;
    v.z = v.z - cosv * BTN_APPROACH_DIST;

    ang = ::Vec3_HorzAngle(&mPos, &v);

    if (AngleDiff(ang, (s16)(mAngle.y + mBodyYaw)) < DEG(84.375)) {
        int r1 = mState;
        if (!(r1 == STATE_WALKING || r1 == STATE_KING_WALKING || r1 == STATE_TURNING_BACK || r1 == STATE_WOBBLING)) {
            if (r1 != STATE_WAITING)
                return;
            if (mIsKing != 0) {
                if (mSubState != LIE_STEP_IDLE)
                    return;
            }
        }
        if (mState != STATE_WOBBLING) {
            mResumeState = GetState();
            mSavedStateTimer = mStateTimer;
            mSavedSubState = mSubState;
        }
        mWobbleTimer = BTN_WOBBLE_FRAMES;
        mHorzSpeed = 0;
        mState = STATE_WOBBLING;
        mResumePending = 1;
        return;
    }

    if (AngleDiff(ang, (s16)(mAngle.y + mBodyYaw)) <= DEG(95.625))
        return;

    {
        int r1 = mState;
        if (!(r1 == STATE_WALKING || r1 == STATE_KING_WALKING || r1 == STATE_TURNING_BACK || r1 == STATE_WOBBLING)) {
            if (r1 != STATE_WAITING)
                return;
            if (mIsKing != 0) {
                if (mSubState != LIE_STEP_IDLE)
                    return;
            }
        }
        if (mState != STATE_WOBBLING) {
            mResumeState = GetState();
            mSavedStateTimer = mStateTimer;
            mSavedSubState = mSubState;
        }
        {
            Vector3 pos;
            int *q = &other->mPos.x;
            pos.x = q[0];
            pos.y = q[1];
            pos.z = q[2];
            SpawnCoins(pos, 1, 0, 0);
        }
        mHorzSpeed = 0;
        mAnmModel.SetAnim((BCA_File *)sBattanAnimationFiles[mIsKing * BATTAN_NUM_ANIMS]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                          0);
        mAnmModel.speed = FX32_CONST(4);
        mState = STATE_KNOCKED_OVER;
        mResumePending = 1;
        return;
    }
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */
