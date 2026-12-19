//cpp
/* daHanachan_c: the Wiggler (HANACHAN), ov034. Was coined Wiggler.
 */
/* leftovers:
 * - StateDemoWaitInit, UpdateSegmentModels and InitResources walk
 *   segment rows through char* bases. Indexing mSegmentPos[seg] /
 *   &mAnmModels[i].mat4x3 changes those sizes.
 * - SetTalkLookTarget is ov002's.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daHanachan_c_AssetId {
    ASSET_HANACHAN_BODY01_BMD = 0x0302,
    ASSET_HANACHAN_BODY01_BTP = 0x0303,
    ASSET_HANACHAN_BODY01_DAMAGE_BCA = 0x0304,
    ASSET_HANACHAN_BODY01_WAIT_BCA = 0x0305,
    ASSET_HANACHAN_BODY01_WALK_BCA = 0x0306,
    ASSET_HANACHAN_BODY01_WALK_END_BCA = 0x0307,
    ASSET_HANACHAN_BODY01_WALK_START_BCA = 0x0308,
    ASSET_HANACHAN_BODY02_BMD = 0x0309,
    ASSET_HANACHAN_BODY02_BTP = 0x030a,
    ASSET_HANACHAN_BODY02_DAMAGE_BCA = 0x030b,
    ASSET_HANACHAN_BODY02_WAIT_BCA = 0x030c,
    ASSET_HANACHAN_BODY02_WALK_BCA = 0x030d,
    ASSET_HANACHAN_BODY02_WALK_END_BCA = 0x030e,
    ASSET_HANACHAN_BODY02_WALK_START_BCA = 0x030f,
    ASSET_HANACHAN_BODY03_BMD = 0x0310,
    ASSET_HANACHAN_BODY03_BTP = 0x0311,
    ASSET_HANACHAN_BODY03_DAMAGE_BCA = 0x0312,
    ASSET_HANACHAN_BODY03_WAIT_BCA = 0x0313,
    ASSET_HANACHAN_BODY03_WALK_BCA = 0x0314,
    ASSET_HANACHAN_BODY03_WALK_END_BCA = 0x0315,
    ASSET_HANACHAN_BODY03_WALK_START_BCA = 0x0316,
    ASSET_HANACHAN_BODY04_BMD = 0x0317,
    ASSET_HANACHAN_BODY04_BTP = 0x0318,
    ASSET_HANACHAN_BODY04_DAMAGE_BCA = 0x0319,
    ASSET_HANACHAN_BODY04_WAIT_BCA = 0x031a,
    ASSET_HANACHAN_BODY04_WALK_BCA = 0x031b,
    ASSET_HANACHAN_BODY04_WALK_END_BCA = 0x031c,
    ASSET_HANACHAN_BODY04_WALK_START_BCA = 0x031d,
    ASSET_HANACHAN_HEAD_BMD = 0x031e,
    ASSET_HANACHAN_HEAD_BTP = 0x031f,
    ASSET_HANACHAN_HEAD_DAMAGE_BCA = 0x0320,
    ASSET_HANACHAN_HEAD_WAIT_BCA = 0x0321,
    ASSET_HANACHAN_HEAD_WALK_BCA = 0x0322,
    ASSET_HANACHAN_HEAD_WALK_END_BCA = 0x0323,
    ASSET_HANACHAN_HEAD_WALK_START_BCA = 0x0324
};

#pragma defer_codegen off

#include "daHanachan_c.h"
#include "common.h"
#include "decl_Player.h"
#include "dCamera_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dBgCh_Gnd.h"
#include "Message.h"
#include "Vector3s.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "Particle__System.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LVL_Overlay.h"
#include "SpawnInfo.h"
#include "CLPS.h"
#include "sound_data.h"
#include "player_talk_ids.h"

/* sHanachanStates indices: the state SetState installs. */
#define STATE_DEMOWAIT 0
#define STATE_DEMOCALL 1
#define STATE_MOVE_STOP 2
#define STATE_MOVE_START 3
#define STATE_MOVE 4
#define STATE_DAMAGE 5
#define STATE_DAMAGETALK 6
#define STATE_DEAD 7
#define STATE_DAMAGE_STOP 8
#define STATE_DAMAGE_WAIT 9
#define STATE_DAMAGE_START 10

#define HANA_NUM_SEGMENTS 5 /* head plus four body segments */
#define HANA_FIRST_STAGGERED_SEGMENT 2 /* segments 0 and 1 keep their animation while the others restart staggered */
#define HANA_RUNNING_HEALTH 2 /* mHealth of its fastest walk: the loud footfalls and the running dust */
#define HANA_MAX_HEALTH 4 /* mHealth at spawn; 4 - mHealth is the number of hits taken */
#define HANA_FINAL_STAGE_HITS 3 /* hits taken once only the last life is left */
#define HANA_SEGMENT_STAGGER_FRAMES 3 /* frames between one segment's animation start and the next */
#define HANA_STAGGER_TIMER_CAP 13
#define HANA_DAMAGE_WAIT_FRAMES 90
#define HANA_DEATH_STEP_FRAMES 5 /* frames between two segments poofing, and before the star */
#define HANA_DEFEATED_MOVE_FRAMES 150
#define HANA_STAR_MARKER_TYPE 2 /* TrackStar's markerType */
#define HANA_STAR_SPAWN_HOW 4   /* UntrackAndSpawnStar's howToSpawnStar */
#define HANA_TURN_FRAMES_PER_HIT 30 /* each hit taken shortens the wait before the next turn by this */
#define HANA_TURN_TIMER_LIMIT 64
#define HANA_TURN_RATE_PER_SPEED 0x1e
#define HANA_ACTOR_PLAYER 0xbf /* actorID of the player */
#define HANA_BOUNCE_FRAMES 30
#define HANA_WALK_STEP_FRAME 6 /* walk animation frame of a footfall */
#define HANA_DOWN_SOUND_FRAME 0xf /* damage animation frame that plays the down sound */
#define HANA_FIRST_WALK_PHASE 0xc /* the head's walk animation starts this many frames in */
#define HANA_CYL_HIT_MASK 0x26FE0 /* the last argument of both segment cylinders' Init */



extern daHanachan_c::State sHanachanStates[];

extern "C" {
extern AnimFile *const sSegmentWalkStartAnims[];
extern AnimFile *const sSegmentWalkEndAnims[];
extern AnimFile *const sSegmentWaitAnims[];
extern int ApproachAsymptoticMinStep(void *base, int a, int b, int c, int d);
extern const int sSegmentSpacing[];
extern const short sTalkMessageIds[];
extern AnimFile *const sSegmentDamageAnims[];
extern int sWalkSpeedByIndex[];
extern ModelFile *const sSegmentModelFiles[];
extern TexSeqFile *const sSegmentTexSeqFiles[];
extern AnimFile *const sSegmentWalkAnims[];
extern unsigned char sDemoWaitTimeByHealth[];
extern const s32 sSegmentClipRadius[];
extern int Camera_EaseOutToward(void *arg0, void *out, void *target);
extern const u32 sSegmentParticleIds[];
extern dCamera_c *gCamera;
}

/* Destroys the eight per-segment arrays in reverse declaration order, then
 * the dEnemyBase_c base. D0 frees through the inherited operator delete. */
daHanachan_c::~daHanachan_c() {}

/* DAMAGE_START: stagger the animation change down the body, then MOVE. */
void daHanachan_c::StateDamageStartMain() {
    int i;

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (mStateTimer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWalkStartAnims[i]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                  0);
    }
    {
        int idx;
        for (idx = 0; idx < HANA_NUM_SEGMENTS; idx++) {
            if (mAnmModels[idx].Finished())
                mAnmModels[idx].SetAnim((BCA_File *)sSegmentWalkAnims[idx]->filePtr, ANIM_LOOP, FX32_ONE,
                                        0);
        }
    }
    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (mAnmModels[i].file != sSegmentWalkAnims[i]->filePtr)
                flag = 0;
        }
        if (flag == 1)
            SetState(STATE_MOVE);
    }
    mStateTimer++;
    if (mStateTimer > HANA_STAGGER_TIMER_CAP - 1)
        mStateTimer = HANA_STAGGER_TIMER_CAP;
}

/* DAMAGE_START entry. */
void daHanachan_c::StateDamageStartInit() {
    mStateTimer = 0;
    mAnmModels[0].SetAnim((BCA_File *)sSegmentWalkStartAnims[0]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModels[1].SetAnim((BCA_File *)sSegmentWalkStartAnims[1]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

/* DAMAGE_WAIT: wait out the timer, then DAMAGE_START. */
void daHanachan_c::StateDamageWaitMain() {
    if (DecIfAbove0_Byte(&mStateTimer))
        return;
    SetState(STATE_DAMAGE_START);
}

/* DAMAGE_WAIT entry: 90 frames. */
void daHanachan_c::StateDamageWaitInit() {
    mStateTimer = HANA_DAMAGE_WAIT_FRAMES;
}

/* DAMAGE_STOP: brake, stagger the animation change down the body, then DAMAGE_WAIT. */
void daHanachan_c::StateDamageStopMain() {
    int i;

    ApproachLinear(mHorzSpeed, 0, FX32_ONE);

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (mStateTimer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWalkEndAnims[i]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                  0);
    }

    if (mAnmModels[HANA_NUM_SEGMENTS - 1].Finished()) {
        int i;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWaitAnims[i]->filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (mAnmModels[i].file != sSegmentWaitAnims[i]->filePtr)
                flag = 0;
        }
        if (flag == 1)
            SetState(STATE_DAMAGE_WAIT);
    }

    mStateTimer++;
    if (mStateTimer > HANA_STAGGER_TIMER_CAP - 1)
        mStateTimer = HANA_STAGGER_TIMER_CAP;
}

/* DAMAGE_STOP entry. */
void daHanachan_c::StateDamageStopInit() {
    mStateTimer = 0;
    mAnmModels[0].SetAnim((BCA_File *)sSegmentWalkEndAnims[0]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModels[1].SetAnim((BCA_File *)sSegmentWalkEndAnims[1]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

/* DEAD: poof one segment every five frames while the scales settle, then spawn the star and go to MOVE_START. */
void daHanachan_c::StateDeadMain() {
    /* starPos is written and never read; removing it changes StateDeadMain's bytes. */
    Vector3 starPos;
    Vector3 v;
    int a, b;
    int i;

    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        unsigned int idx = mDeathSegment;
        if (idx < HANA_NUM_SEGMENTS) {
            Vector3 *vp = &mSegmentPos[idx];
            v.x = vp->x;
            v.y = vp->y;
            v.z = vp->z;
            PoofDustAt(v);
            mDeathSegment++;
            mStateTimer = HANA_DEATH_STEP_FRAMES;
        }
    }

    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        if (i > mDeathSegment)
            break;
        mSegmentScale[i].z = mSegmentScale[i].x;
        mSegmentScale[i].y = mSegmentScale[i].z;
        a = ApproachAsymptoticMinStep(&mSegmentSpacing[i], sSegmentSpacing[i] >> 1, FX32_CONST(0.5), FX32_CONST(32),
                                   FX32_CONST(0.125)) &
            0xff /* the call's low byte only */;
        b = ApproachAsymptoticMinStep(&mSegmentScale[i], FX32_CONST(0.5), FX32_CONST(0.5), FX32_CONST(2), FX32_CONST(0.125)) & 0xff; /* kept to a byte */
    }

    if (a != 0)
        return;
    if (b != 0)
        return;

    if (mDeathDelay < HANA_DEATH_STEP_FRAMES) {
        mDeathDelay++;
        return;
    }

    {
        int px = mPos.x;
        int pz = mPos.z;
        int py = mPos.y + FX32_CONST(100);
        starPos.x = px;
        starPos.y = py;
        starPos.z = pz;
    }
    UntrackAndSpawnStar((s8 &)mStarTrackID, mStarID, mPos, HANA_STAR_SPAWN_HOW);
    Sound::StopLoadedMusic_Layer3();
    SetState(STATE_MOVE_START);
}

/* DEAD entry. */
void daHanachan_c::StateDeadInit() {
    mDeathDelay = 0;
    mDeathSegment = 0;
    mDefeated = 1;
    mStateTimer = HANA_DEATH_STEP_FRAMES;
    PlayBank3SoundAt(NCS_SE_SCT_HNA_SMALL, &mCamSpacePos);
}

/* DAMAGETALK: once the message is done, MOVE_START while health remains, else DEAD. */
void daHanachan_c::StateDamageTalkMain() {
    ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    if (mPlayer->GetTalkState() != PLAYER_TALK_HELD)
        return;
    if (mHealth > 1) {
        SetState(STATE_MOVE_START);
        return;
    }
    SetState(STATE_DEAD);
}

/* DAMAGETALK entry. */
void daHanachan_c::StateDamageTalkInit() {
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++)
        mAnmModels[i].SetAnim((BCA_File *)sSegmentWaitAnims[i]->filePtr, ANIM_LOOP, FX32_ONE, 0);
}

/* DAMAGE: stop, face the player and start the hurt message, then DAMAGETALK. */
void daHanachan_c::StateDamageMain() {
    Vector3 st;
    daPly_c *talk;

    ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    mTargetAngleY = HorzAngleToCPlayer();

    talk = mPlayer;
    st.x = mSegmentPos[0].x;
    st.y = mSegmentPos[0].y;
    st.z = mSegmentPos[0].z;
    st.y = st.y + FX32_CONST(140);
    if (!talk->StartTalk(*this, true))
        return;

    gCamera->SetFlag_3();
    mDriveCamera = 1;

    ApproachLinear(mPlayer->mAngle.y, Vec3_HorzAngle(&mSegmentPos[0], &mPlayer->mPos), DEG(1.406));

    (talk)->SetTalkLookTarget(&st);

    if (!mAnmModels[0].Finished())
        return;

    {
        unsigned int idx = (HANA_MAX_HEALTH - mHealth) & 0xff; /* kept to a byte */
        if (idx >= HANA_MAX_HEALTH)
            idx = 0;
        if (!talk->ShowMessage(*this, sTalkMessageIds[idx], &st, 1, 0))
            return;
    }

    PlayBank3SoundAt(NCS_SE_SCT_HNA_MESSAGE, &mCamSpacePos);
    SetState(STATE_DAMAGETALK);
}

/* DAMAGE entry: hurt animation, flag 4 on the first cylinder set, one health lost. */
void daHanachan_c::StateDamageInit() {
    mParticle = 0;
    for (int i = 0; i < HANA_NUM_SEGMENTS; i++) {
        mAnmModels[i].SetAnim((BCA_File *)sSegmentDamageAnims[i]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mdCc_cs1[i].flags |= DCC_CHAR_PROJECTILE;
    }
    if (mHealth > 1)
        mHealth--;
}

/* One step of the level's random state. Written as an inline so the value is a
   compiler temporary like VEC_Mag's: StateMoveMain's len and rnd then colour
   in the ROM's order (len r5, rnd r4). */
static inline int LevelRandom() {
    return RandomIntInternal(&gActorRng.value);
}

/* MOVE: wander and keep near home, checking player contact. Once defeated, fall away when a player comes near. */
void daHanachan_c::StateMoveMain() {
    int len;
    int rnd;
    Vector3 v;

    Vec3_Sub(&v, &mPos, &mHomePos);
    len = VEC_Mag(&v);

    if (mDefeated != 0 && mFalling == 0) {
        daPly_c *cp = ClosestPlayer();
        if (Vec3_HorzDist(&mPos, &cp->mPos) < FX32_CONST(200)) {
            mFalling = 1;
            mVertAccel = -FX32_CONST(1.0);
            mTerminalVelocity = -FX32_CONST(60);
            mSpeed.y = 0;
        }
    }

    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        rnd = LevelRandom();
        {
            unsigned char health = mHealth;
            unsigned int bits;
            if (health <= HANA_MAX_HEALTH - 1 || (((bits = (unsigned int)rnd >> 0x1b)) & 1) == 0) {
                mTargetAngleY = HorzAngleToCPlayer();
            } else {
                mTargetAngleY = ((bits & 0xf) << 0xc); /* one of 16 headings, 22.5 degrees apart */
            }
        }
        mStateTimer = ((unsigned int)(rnd + 0x1e) >> 0x1b);  /* frames until the next turn: a random 5-bit value */
        mStateTimer = (mStateTimer - (HANA_MAX_HEALTH - mHealth) * HANA_TURN_FRAMES_PER_HIT);
        if (mStateTimer >= HANA_TURN_TIMER_LIMIT)
            mStateTimer = 0;
    }

    if (mWithMeshClsn.IsOnWall() != 0 || len > FX32_CONST(1500)) {
        rnd = LevelRandom();
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
        mStateTimer = ((unsigned int)(rnd + 0x1e) >> 0x1b);  /* frames until the next turn: a random 5-bit value */
        mStateTimer = (mStateTimer - (HANA_MAX_HEALTH - mHealth) * HANA_TURN_FRAMES_PER_HIT);
        if (mStateTimer >= HANA_TURN_TIMER_LIMIT)
            mStateTimer = 0;
    }

    {
        unsigned int idx = ((HANA_MAX_HEALTH - mHealth) & 0xff); /* kept to a byte */
        if (idx >= HANA_MAX_HEALTH)
            idx = 0;
        ApproachLinear(mHorzSpeed, sWalkSpeedByIndex[idx], FX32_ONE);
    }

    if (mDefeated != 0)
        return;
    HandlePlayerHits();
}

/* MOVE entry. */
void daHanachan_c::StateMoveInit() {
    mPlayer = 0;
    if (mDefeated != 0)
        mStateTimer = HANA_DEFEATED_MOVE_FRAMES;
}

/* MOVE_START: stagger the walk animation down the body; when the talk ends, hop by remaining health and enter MOVE. */
void daHanachan_c::StateMoveStartMain() {
    int i;
    unsigned health;
    daPly_c *player;

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (mStateTimer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWalkStartAnims[i]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                  0);
    }

    {
        int idx;
        for (idx = 0; idx < HANA_NUM_SEGMENTS; idx++) {
            if (mAnmModels[idx].Finished())
                mAnmModels[idx].SetAnim((BCA_File *)sSegmentWalkAnims[idx]->filePtr, ANIM_LOOP, FX32_ONE,
                                        0);
        }
    }

    player = mPlayer;
    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (mAnmModels[i].file != sSegmentWalkAnims[i]->filePtr)
                flag = 0;
        }
        if (flag == 1) {
            if (player->HasFinishedTalking()) {
                health = mHealth;
                if (health < HANA_MAX_HEALTH) {
                    if (health > 1) {
                        mSpeed.y = FX32_CONST(65) - (((health - 2) * 10) << 12);  /* 65 units, minus 10 for each health point above 2 */
                        mVertAccel = -FX32_CONST(4);
                    }
                }
                gCamera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                mDriveCamera = 0;
                SetState(STATE_MOVE);
            }
        }
    }

    mStateTimer++;
    if (mStateTimer > HANA_STAGGER_TIMER_CAP - 1)
        mStateTimer = HANA_STAGGER_TIMER_CAP;
}

/* MOVE_START entry: clear flag 4 on the first cylinder set. */
void daHanachan_c::StateMoveStartInit() {
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++)
        mdCc_cs1[i].flags &= ~DCC_CHAR_PROJECTILE;
    mStateTimer = 0;
    mAnmModels[0].SetAnim((BCA_File *)sSegmentWalkStartAnims[0]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModels[1].SetAnim((BCA_File *)sSegmentWalkStartAnims[1]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

/* MOVE_STOP: when the intro talk ends, start the music and enter MOVE_START. */
void daHanachan_c::StateMoveStopMain() {
    int i;
    daPly_c *player;

    ApproachLinear(mHorzSpeed, 0, FX32_ONE);

    if (mStateTimer == 0) {
        mAnmModels[0].SetAnim((BCA_File *)sSegmentWalkEndAnims[0]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mAnmModels[1].SetAnim((BCA_File *)sSegmentWalkEndAnims[1]->filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }

    for (i = HANA_FIRST_STAGGERED_SEGMENT; i < HANA_NUM_SEGMENTS; i++) {
        if (mStateTimer == (i - 1) * HANA_SEGMENT_STAGGER_FRAMES)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWalkEndAnims[i]->filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                  0);
    }

    if (mAnmModels[HANA_NUM_SEGMENTS - 1].Finished()) {
        int i;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++)
            mAnmModels[i].SetAnim((BCA_File *)sSegmentWaitAnims[i]->filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    player = mPlayer;

    {
        int flag;
        int i;
        flag = 1;
        for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
            if (mAnmModels[i].file != sSegmentWaitAnims[i]->filePtr)
                flag = 0;
        }
        if (flag == 1) {
            if (player->GetTalkState() == PLAYER_TALK_HELD) {
                Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
                Message::EndTalk();
                SetState(STATE_MOVE_START);
            }
        }
    }

    mStateTimer++;
    if (mStateTimer > HANA_STAGGER_TIMER_CAP - 1)
        mStateTimer = HANA_STAGGER_TIMER_CAP;
}

/* MOVE_STOP entry. */
void daHanachan_c::StateMoveStopInit() {
    mStateTimer = 0;
    mIntroDone = 1;
}

/* DEMOCALL: show the intro message, then MOVE_STOP. */
void daHanachan_c::StateDemoCallMain() {
    Vector3 v;
    daPly_c *player = mPlayer;
    v.x = mSegmentPos[0].x;
    v.y = mSegmentPos[0].y;
    v.z = mSegmentPos[0].z;
    v.y = v.y + FX32_CONST(40);
    if (player->ShowMessage(*this, sTalkMessageIds[0], &v, 1, 0) == 0)
        return;
    Message::PrepareTalk();
    gCamera->SetFlag_3();
    mDriveCamera = 1;
    PlayBank3SoundAt(NCS_SE_SCT_HNA_MESSAGE, &mCamSpacePos);
    SetState(STATE_MOVE_STOP);
}

/* DEMOCALL entry: remember the closest player. */
void daHanachan_c::StateDemoCallInit() {
    mPlayer = ClosestPlayer();
}

/* DEMOWAIT: wander near home until a player is 0x12c000 above, then DEMOCALL. */
void daHanachan_c::StateDemoWaitMain() {
    Vector3 v;
    int len;
    daPly_c *player;

    Vec3_Sub(&v, &mPos, &mHomePos);
    len = VEC_Mag(&v);
    player = ClosestPlayer();
    if (player->mPos.y > mPos.y + FX32_CONST(300)) {
        SetState(STATE_DEMOCALL);
        return;
    }

    if (DecIfAbove0_Byte(&mStateTimer) == 0) {
        int r = (unsigned)LevelRandom() >> 0x1b;
        if (r & 1) {
            mTargetAngleY = ((r & 0xf) << 0xc); /* one of 16 headings, 22.5 degrees apart */
        } else {
            mTargetAngleY = HorzAngleToCPlayer();
        }
        mStateTimer = sDemoWaitTimeByHealth[mHealth];
    }

    if (mWithMeshClsn.IsOnWall() || len > FX32_CONST(1500)) {
        mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
        mStateTimer = sDemoWaitTimeByHealth[mHealth];
    }
    ApproachLinear(mHorzSpeed, sWalkSpeedByIndex[0], FX32_ONE);
}

/* DEMOWAIT entry: lay the body out in a line behind the head. */
void daHanachan_c::StateDemoWaitInit() {
    int seg;
    Vector3 in;
    Vector3 out;
    Vector3 sum;

    mPlayer = 0;
    mHorzSpeed = sWalkSpeedByIndex[0];
    for (seg = 0; seg < HANA_NUM_SEGMENTS; seg++) {
        if (seg == 0) {
            mSegmentPos[seg].x = mPos.x;
            mSegmentPos[seg].y = mPos.y;
            mSegmentPos[seg].z = mPos.z;
            mSegmentRot[seg].y = HorzAngleToCPlayer();
            mPrevAngle.y = mSegmentRot[seg].y;
        } else {
            in.z = -mSegmentSpacing[seg];
            in.x = 0;
            in.y = 0;
            out.x = 0;
            out.y = 0;
            out.z = 0;
            Matrix4x3_FromRotationY(&gScratchMtx, (short)(mSegmentRot[0].y + DEG(2.812)));
            MTX_MultVec43(&in, &gScratchMtx, &out);
            Vec3_Add(&sum, &mSegmentPos[seg - 1], &out);
            mSegmentPos[seg].x = sum.x;
            mSegmentPos[seg].y = sum.y;
            mSegmentPos[seg].z = sum.z;
            mSegmentRot[seg].y = mSegmentRot[seg - 1].y;
        }
    }
}

/* Enters a state and runs its Init. */
void daHanachan_c::SetState(int state) {
    mState = state;
    (this->*sHanachanStates[mState].mInit)();
}

/* Runs the current state's Main. */
void daHanachan_c::ExecState() {
    (this->*sHanachanStates[mState].mMain)();
}

/* True when the actor is falling onto the cylinder from above. */
int daHanachan_c::IsStompedBy(dCcAcPos_c *cyl, dActor_c *actor) {
    Vector3 push = cyl->pushback;
    if (actor->mSpeed.y < 0 && push.y < 0 && push.y > actor->mSpeed.y)
        return 1;
    return 0;
}

/* Players stomping a segment bounce off it; the head also hurts on contact. The second cylinder set only hurts. */
void daHanachan_c::HandlePlayerHits() {
    int i;
    dActor_c *a;
    dCcAcPos_c *cyl;
    Vector3 playerPos;
    Vector3 v;
    Vector3 hv;

    cyl = &mdCc_cs1[0];
    for (i = 0; i < HANA_NUM_SEGMENTS; i++, cyl++) {
        unsigned int id;
        int isPlayer;
        u16 type;
        Vector3 *src;
        id = mdCc_cs1[i].otherOwner;
        if (id == 0)
            continue;
        a = dActor_c::FindWithID(id);
        if (a == 0)
            continue;
        type = a->actorID;
        isPlayer = type == HANA_ACTOR_PLAYER;
        if (isPlayer == 0)
            continue;
        src = &a->mPos;
        playerPos = *src;
        if (IsStompedBy(cyl, a) != 0) {
            ((daPly_c *)a)->Bounce(FX32_CONST(40));
            PlayBank3SoundAt(NCS_SE_SCT_HNA_DAMAGE, &mCamSpacePos);
            if ((unsigned int)i > 1) {
                mSegmentBounceTimer[i] = HANA_BOUNCE_FRAMES;
                return;
            }
            mSegmentBounceTimer[0] = HANA_BOUNCE_FRAMES;
            mPlayer = (daPly_c *)a;
            SetState(STATE_DAMAGE);
            return;
        }
        if (i == 0) {
            v = mPos;
            ((daPly_c *)a)->Hurt(v, 2, FX32_CONST(12), 1, 0, 1); /* Hurt's second argument: above 1 it plays the damage voice */
            SetState(STATE_DAMAGE_STOP);
        }
    }
    {
        int j;
        for (j = 0; j < HANA_NUM_SEGMENTS; j++) {
            unsigned int id;
            int isPlayer;
            u16 type;
            id = mdCc_cs2[j].otherOwner;
            if (id == 0)
                continue;
            a = dActor_c::FindWithID(id);
            if (a == 0)
                continue;
            type = a->actorID;
            isPlayer = type == HANA_ACTOR_PLAYER;
            if (isPlayer == 0)
                continue;
            hv = mPos;
            ((daPly_c *)a)->Hurt(hv, 0, FX32_CONST(5), 1, 0, 1);
        }
    }
}

/* Pulls each segment to its spacing behind the one ahead, sets it on the ground and moves its cylinders. */
void daHanachan_c::UpdateSegments() {
    Vector3 diff;
    Vector3 castPos;
    Vector3 sum;

    for (int seg = 1; seg < HANA_NUM_SEGMENTS; seg++) {
        Vector3 *cur = &mSegmentPos[seg];
        Vec3_Sub(&diff, cur, &mSegmentPos[seg - 1]);
        if (NormalizeVec3IfNonZero(&diff) != 0) {
            Vec3_MulScalarInPlace(&diff, mSegmentSpacing[seg]);
        }
        Vector3 *prev = &mSegmentPos[seg - 1];
        mSegmentRot[seg].y = Vec3_HorzAngle(cur, prev);
        Vec3_Add(&sum, prev, &diff);

        mSegmentPos[seg] = sum;
        mdCc_cs1[seg].pos = mSegmentPos[seg];
        mdCc_cs2[seg].pos = mSegmentPos[seg];

        if (mFalling == 0) {
            dBgCh_Gnd ray;
            castPos = mSegmentPos[seg];
            castPos.y += FX32_CONST(60);
            ray.SetObjAndPos(castPos, 0);
            if (ray.DetectClsn() != 0) {
                if (mSegmentPos[seg].y <= ray.clsnY)
                    mSegmentPos[seg].y = ray.clsnY;
            }
        }
    }
}

/* Copies each segment's rotation and position into its model matrix. */
void daHanachan_c::UpdateSegmentModels() {
    /* The rotation call takes its matrix through a model pointer (the ROM
       steps &mAnmModels[i] and adds 0x1c at the call); the translation stores
       index the array. Spelling the call as &mAnmModels[i].mat4x3 folds the
       0x1c into the base, and routing the stores through model moves them
       onto its register too. */
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        dExtAnmModel_c *model = &mAnmModels[i];
        Matrix4x3_FromRotationY(&model->mat4x3, mSegmentRot[i].y);
        mAnmModels[i].mat4x3.t.x = mSegmentPos[i].x >> 3;
        mAnmModels[i].mat4x3.t.y = mSegmentPos[i].y >> 3;
        mAnmModels[i].mat4x3.t.z = mSegmentPos[i].z >> 3;
    }
}

/* Releases all five entries of each of the seven file tables. */
int daHanachan_c::CleanupResources() {
    int i;
    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        sSegmentModelFiles[i]->Release();
        sSegmentTexSeqFiles[i]->Release();
        sSegmentWaitAnims[i]->Release();
        sSegmentWalkAnims[i]->Release();
        sSegmentWalkStartAnims[i]->Release();
        sSegmentWalkEndAnims[i]->Release();
        sSegmentDamageAnims[i]->Release();
    }
    return 1;
}

/* Animates each segment's texture and draws the segment at its scale. */
int daHanachan_c::Render() {
    for (int i = 0; i < HANA_NUM_SEGMENTS; i++) {
        dExtAnmModel_c &model = mAnmModels[i];
        mTextureSequences[i].Update(model.data);
        model.Render(&mSegmentScale[i]);
    }
    return 1;
}

/* vtable slot 6. Runs the state, advances the segment animations and the
 * stomp bounce, then moves the body, its cylinders and, while mDriveCamera is
 * set, the camera. */
int daHanachan_c::Behavior() {
    AnimFile *animFile;
    s32 i;
    Vector3 head;
    Vector3 part;
    Vector3 camA;
    Vector3 camB;
    Vector3 scratch;
    Vector3 t0;
    Vector3 t1;

    if (mFalling != 0) {
        if (mHomePos.y + mPos.y < -FX32_CONST(500))
            MarkForDestruction();
    }

    ExecState();

    if (mSpeed.y <= 0) {
        ApproachLinear(mSegmentRot[0].y, mTargetAngleY, ((mHorzSpeed / 0x1000) * HANA_TURN_RATE_PER_SPEED));
    }

    if (mWithMeshClsn.JustHitGround() != 0) {
        mVertAccel = -FX32_CONST(1.0);
        LandingDust(true);
    }

    if (mAnmModels[0].file == sSegmentWalkStartAnims[0]->filePtr ||
        mAnmModels[0].file == sSegmentWalkAnims[0]->filePtr ||
        mAnmModels[0].file == sSegmentWalkEndAnims[0]->filePtr) {
        if (mWithMeshClsn.IsOnGround() != 0) {
            if ((((u32)mAnmModels[0].currFrame << 4) >> 16) == HANA_WALK_STEP_FRAME) {
                if (mHealth == HANA_RUNNING_HEALTH)
                    PlayBank3SoundAt(NCS_SE_SCT_HNA_WALK, &mCamSpacePos);
                else
                    PlayBank3SoundAt(NCS_SE_SCT_HNA_SLOWWALK, &mCamSpacePos);
            }
            if (mHealth == HANA_RUNNING_HEALTH) {
                Particle::RunningSlidingDustAt(mPos.x, mPos.y, mPos.z);
            }
        }
    }

    animFile = sSegmentDamageAnims[0];
    if (mAnmModels[0].file == animFile->filePtr &&
        (((u32)mAnmModels[0].currFrame << 4) >> 16) == HANA_DOWN_SOUND_FRAME) {
        PlayBank3SoundAt(NCS_SE_SCT_HNA_DOWN, &mCamSpacePos);
    }

    for (i = 0; i < HANA_NUM_SEGMENTS; i++) {
        u16 n = HANA_MAX_HEALTH - mHealth;
        bool ok;
        if (n >= HANA_FINAL_STAGE_HITS)
            n = 0;
        ok = false; /* after the clamp: the ROM keeps two separate zero slots */
        if (n <= HANA_FINAL_STAGE_HITS - 1)
            ok = true;
        if (ok)
            mTextureSequences[i].currFrame = n << 12;

        if (mFalling == 0)
            mAnmModels[i].Advance();

        if (mDefeated == 0) {
            if (DecIfAbove0_Byte(&mSegmentBounceTimer[i]) != 0) {
                mSegmentBouncePhase[i] += DEG(25.312);
                mSegmentScale[i].y =
                    (FX_MUL(FX_CosIdx((u16)mSegmentBouncePhase[i] >> 4), FX32_CONST(3)) + FX32_CONST(12.0)) / 10; /* scale 1.2 plus or minus 0.075, in tenths */
            } else {
                ApproachLinear(mSegmentScale[i].y, FX32_ONE, FX32_CONST(0.0999));
            }
        }
    }

    if (mHealth == HANA_MAX_HEALTH) {
        if (mIntroDone != 0)
            mTextureSequences[0].currFrame = FX32_ONE;
        else
            mTextureSequences[0].currFrame = 0;
    }

    mPrevAngle.y = mSegmentRot[0].y;
    UpdatePos(0);

    if (mFalling == 0)
        UpdateWMClsn(mWithMeshClsn, 0);

    mSegmentPos[0].x = mPos.x;
    mSegmentPos[0].y = mPos.y;
    mSegmentPos[0].z = mPos.z;
    UpdateSegments();

    mSegmentPos[0].y = mSegmentPos[1].y + FX32_ONE;
    head = mSegmentPos[0];
    head.x += FX_MUL(FX_SinIdx((u16)mSegmentRot[0].y >> 4), FX32_CONST(100));
    head.z += FX_MUL(FX_CosIdx((u16)mSegmentRot[0].y >> 4), FX32_CONST(100));
    mdCc_cs1[0].pos = head;
    mdCc_cs2[0].pos = head;

    if (mAnmModels[0].file != animFile->filePtr) {
        u32 n = (u8)(HANA_MAX_HEALTH - mHealth);
        if (n < HANA_FINAL_STAGE_HITS) {
            part = mSegmentPos[0];
            part.x += FX_MUL(FX_SinIdx((u16)mSegmentRot[0].y >> 4), FX32_CONST(35));
            part.z += FX_MUL(FX_CosIdx((u16)mSegmentRot[0].y >> 4), FX32_CONST(35));
            if (n == 0)
                part.y += FX32_CONST(137);
            else
                part.y += FX32_CONST(185);
            if (mIntroDone != 0) {
                mParticle = (void *)Particle::System::New((u32)mParticle, sSegmentParticleIds[n],
                                                          part.x, part.y, part.z, 0, 0);
            }
        }
    }

    UpdateSegmentModels();

    {
        int j;
        for (j = 0; j < HANA_NUM_SEGMENTS; j++) {
            mdCc_cs1[j].Clear();
            mdCc_cs1[j].Update();
            mdCc_cs2[j].Clear();
            mdCc_cs2[j].Update();
        }
    }

    if (mDriveCamera != 0) {
        dCamera_c *cam = gCamera;
        camA.x = 0;
        camA.y = FX32_CONST(128);
        camA.z = 0;
        camB.x = 0;
        camB.y = FX32_CONST(128);
        camB.z = FX32_CONST(500);
        scratch.x = 0;
        scratch.y = 0;
        scratch.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mSegmentRot[0].y);
        MTX_MultVec43(&camA, &gScratchMtx, &scratch);
        Vec3_Add(&t0, &mPos, &scratch);
        camA = t0;
        scratch.x = 0;
        scratch.y = 0;
        scratch.z = 0;
        MTX_MultVec43(&camB, &gScratchMtx, &scratch);
        Vec3_Add(&t1, &mPos, &scratch);
        camB = t1;
        Camera_EaseOutToward(cam, &cam->lookAt, &camA);
        Camera_EaseOutToward(cam, &cam->pos, &camB);
    }

    return 1;
}

int daHanachan_c::InitResources() {
    /* Kept: every row as mSegmentPos[i] / mSegmentRot[i] /
       mSegmentScale[i] / mTextureSequences[i] / mSegmentRot[prev] is 0x468
       but 42 words off: the strength-reduced rows rank below segPos.
       r96: every row indexed under a block-scoped `for (s32 i ...)`, with
       the file pointers, prev and radius declared where they are set, is
       0x468 but 26 words off: those locals still take the first frame
       slots, ahead of the spilled rows. */
    char *c = (char *)this;
    s32 i;
    dExtAnmModel_c *animRow;
    dExtAnmTexPat_c *texSeq;
    char *posRow;
    char *rotRow;
    Vector3 *segPos;
    char *texRow;
    dCcAcPos_c *cyl1;
    dCcAcPos_c *cyl2;
    ModelFile *modelFile;
    AnimFile *animFile;
    TexSeqFile *texFile;
    s32 prev;
    s32 radius;
    s32 one;
    s32 minusOne;
    s32 zeroA;
    s32 zeroB;
    s32 zeroC;
    s32 cyl1Height;
    s32 cyl1Flags;
    s32 cyl2Height;
    Vector3 va;
    Vector3 vb;
    Vector3 out;
    s32 j;

    mStarID = param1;
    if (mStarID == STAR_ID_NONE) {
        mStarID = 0;
    }
    mStarTrackID = TrackStar(mStarID, HANA_STAR_MARKER_TYPE);

    i = 0;
    cyl1 = &mdCc_cs1[0];
    cyl2 = &mdCc_cs2[0];
    cyl1Height = FX32_CONST(120);
    cyl1Flags = DCC_ENEMY;
    cyl2Height = FX32_CONST(50);
    one = 1;
    /* These three start at this and step by one element. Measured:
       indexing mSegmentPos[i] / mSegmentRot[i] / mSegmentScale[i] /
       mTextureSequences[i] instead is 42/282 off; indexing segPos too is 27,
       and every pointer walk (texSeq, animRow, cyl1, cyl2) 26. What is left is
       the stack slot order of the spilled row pointers. Even the lone
       (c + prev * 6) read spelled mSegmentRot[prev].y is 6/282: prev and
       radius trade stack slots, and swapping their declarations, scoping
       either to its branch or dropping prev for i - 1 all stay at 6. */
    texRow = c;
    posRow = c;
    rotRow = c;
    animRow = &mAnmModels[0];
    texSeq = &mTextureSequences[0];
    segPos = &mSegmentPos[0];
    minusOne = -1;
    zeroA = 0;
    zeroB = 0;
    zeroC = 0;
    do {
        mSegmentSpacing[i] = sSegmentSpacing[i];
        modelFile = sSegmentModelFiles[i];
        dExtSimpleModel_c::LoadFile(*modelFile);
        texFile = sSegmentTexSeqFiles[i];
        dExtAnmTexPat_c::LoadFile(*texFile);
        animFile = sSegmentWaitAnims[i];
        dExtFrameCtrl_c::LoadFile(*animFile);
        dExtFrameCtrl_c::LoadFile(*sSegmentWalkAnims[i]);
        dExtFrameCtrl_c::LoadFile(*sSegmentWalkStartAnims[i]);
        dExtFrameCtrl_c::LoadFile(*sSegmentWalkEndAnims[i]);
        dExtFrameCtrl_c::LoadFile(*sSegmentDamageAnims[i]);
        animRow->SetFile((BMD_File *)modelFile->filePtr, one, minusOne);
        (animRow)->SetAnim((BCA_File *)animFile->filePtr, zeroA, FX32_ONE, zeroA);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)modelFile->filePtr, *(BTP_File *)texFile->filePtr);
        texSeq->SetFile(*(BTP_File *)texFile->filePtr, zeroB, FX32_ONE, zeroB);
        ((daHanachan_c *)texRow)->mTextureSequences[0].speed = zeroC;
        if (i == 0) {
            ((daHanachan_c *)posRow)->mSegmentPos[0].x = mPos.x;
            ((daHanachan_c *)posRow)->mSegmentPos[0].y = mPos.y;
            ((daHanachan_c *)posRow)->mSegmentPos[0].z = mPos.z;
            ((daHanachan_c *)rotRow)->mSegmentRot[0].x = mAngle.x;
            ((daHanachan_c *)rotRow)->mSegmentRot[0].y = mAngle.y;
            ((daHanachan_c *)rotRow)->mSegmentRot[0].z = mAngle.z;
            mPrevAngle.y = ((daHanachan_c *)rotRow)->mSegmentRot[0].y;
        } else {
            va.z = 0 - mSegmentSpacing[i];
            va.x = zeroC;
            va.y = zeroC;
            vb.x = zeroC;
            vb.y = zeroC;
            vb.z = zeroC;
            Matrix4x3_FromRotationY(&gScratchMtx, mSegmentRot[0].y);
            MTX_MultVec43(&va, &gScratchMtx, &vb);
            prev = i - 1;
            Vec3_Add(&out, &mSegmentPos[prev], &vb);
            ((daHanachan_c *)posRow)->mSegmentPos[0].x = out.x;
            ((daHanachan_c *)posRow)->mSegmentPos[0].y = out.y;
            ((daHanachan_c *)posRow)->mSegmentPos[0].z = out.z;
            ((daHanachan_c *)rotRow)->mSegmentRot[0].y =
                ((daHanachan_c *)(c + prev * 6))->mSegmentRot[0].y;  /* a mSegmentRot element is 6 bytes */
        }
        ((daHanachan_c *)posRow)->mSegmentScale[0].x = FX32_ONE;
        ((daHanachan_c *)posRow)->mSegmentScale[0].y = FX32_ONE;
        ((daHanachan_c *)posRow)->mSegmentScale[0].z = FX32_ONE;
        radius = sSegmentClipRadius[i];
        cyl1->Init(this, *segPos, radius + FX32_CONST(10), cyl1Height, cyl1Flags, HANA_CYL_HIT_MASK);
        cyl2->Init(this, *segPos, radius, cyl2Height, DCC_CHAR_PROJECTILE | DCC_ENEMY, HANA_CYL_HIT_MASK);
        texRow += 0x14; /* sizeof one mTextureSequences element */
        animRow++;
        cyl1++;
        texSeq++;
        posRow += 0xc; /* sizeof one Vector3 */
        rotRow += 6; /* sizeof one mSegmentRot element */
        segPos++;
        cyl2++;
        i += 1;
    } while (i < HANA_NUM_SEGMENTS);

    mVertAccel = -FX32_CONST(1.0);
    mTerminalVelocity = -FX32_CONST(100);
    mAnmModels[0].SetAnim((BCA_File *)sSegmentWalkAnims[0]->filePtr, ANIM_LOOP, FX32_ONE, HANA_FIRST_WALK_PHASE);
    for (j = 1; j < HANA_NUM_SEGMENTS; j++) {
        mAnmModels[j].SetAnim((BCA_File *)sSegmentWalkAnims[j]->filePtr, ANIM_LOOP, FX32_ONE,
                              (s16)((HANA_NUM_SEGMENTS - j) * HANA_SEGMENT_STAGGER_FRAMES));
    }

    SetState(STATE_DEMOWAIT);
    mWithMeshClsn.Init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);
    mHealth = HANA_MAX_HEALTH;
    UpdateSegmentModels();
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    return 1;
}

daHanachan_c *daHanachan_c_classInit() {
    return new daHanachan_c;
}

SpawnInfo<daHanachan_c> g_profile_HANACHAN = {daHanachan_c_classInit,
                                              0x00f8,
                                              0x006a,
                                              0x00000006,
                                              0x00100000,
                                              0x00800000,
                                              0x01000000,
                                              0x01000000};

ModelFile gHanachanHeadModelFile(ASSET_HANACHAN_HEAD_BMD);
ModelFile gHanachanBody01ModelFile(ASSET_HANACHAN_BODY01_BMD);
ModelFile gHanachanBody02ModelFile(ASSET_HANACHAN_BODY02_BMD);
ModelFile gHanachanBody03ModelFile(ASSET_HANACHAN_BODY03_BMD);
ModelFile gHanachanBody04ModelFile(ASSET_HANACHAN_BODY04_BMD);
AnimFile gHanachanHeadWalkAnimationFile(ASSET_HANACHAN_HEAD_WALK_BCA);
AnimFile gHanachanBody01WalkAnimationFile(ASSET_HANACHAN_BODY01_WALK_BCA);
AnimFile gHanachanBody02WalkAnimationFile(ASSET_HANACHAN_BODY02_WALK_BCA);
AnimFile gHanachanBody03WalkAnimationFile(ASSET_HANACHAN_BODY03_WALK_BCA);
AnimFile gHanachanBody04WalkAnimationFile(ASSET_HANACHAN_BODY04_WALK_BCA);
AnimFile gHanachanHeadWalkStartAnimationFile(ASSET_HANACHAN_HEAD_WALK_START_BCA);
AnimFile gHanachanBody01WalkStartAnimationFile(ASSET_HANACHAN_BODY01_WALK_START_BCA);
AnimFile gHanachanBody02WalkStartAnimationFile(ASSET_HANACHAN_BODY02_WALK_START_BCA);
AnimFile gHanachanBody03WalkStartAnimationFile(ASSET_HANACHAN_BODY03_WALK_START_BCA);
AnimFile gHanachanBody04WalkStartAnimationFile(ASSET_HANACHAN_BODY04_WALK_START_BCA);
AnimFile gHanachanHeadWalkEndAnimationFile(ASSET_HANACHAN_HEAD_WALK_END_BCA);
AnimFile gHanachanBody01WalkEndAnimationFile(ASSET_HANACHAN_BODY01_WALK_END_BCA);
AnimFile gHanachanBody02WalkEndAnimationFile(ASSET_HANACHAN_BODY02_WALK_END_BCA);
AnimFile gHanachanBody03WalkEndAnimationFile(ASSET_HANACHAN_BODY03_WALK_END_BCA);
AnimFile gHanachanBody04WalkEndAnimationFile(ASSET_HANACHAN_BODY04_WALK_END_BCA);
AnimFile gHanachanHeadWaitAnimationFile(ASSET_HANACHAN_HEAD_WAIT_BCA);
AnimFile gHanachanBody01WaitAnimationFile(ASSET_HANACHAN_BODY01_WAIT_BCA);
AnimFile gHanachanBody02WaitAnimationFile(ASSET_HANACHAN_BODY02_WAIT_BCA);
AnimFile gHanachanBody03WaitAnimationFile(ASSET_HANACHAN_BODY03_WAIT_BCA);
AnimFile gHanachanBody04WaitAnimationFile(ASSET_HANACHAN_BODY04_WAIT_BCA);
AnimFile gHanachanHeadDamageAnimationFile(ASSET_HANACHAN_HEAD_DAMAGE_BCA);
AnimFile gHanachanBody01DamageAnimationFile(ASSET_HANACHAN_BODY01_DAMAGE_BCA);
AnimFile gHanachanBody02DamageAnimationFile(ASSET_HANACHAN_BODY02_DAMAGE_BCA);
AnimFile gHanachanBody03DamageAnimationFile(ASSET_HANACHAN_BODY03_DAMAGE_BCA);
AnimFile gHanachanBody04DamageAnimationFile(ASSET_HANACHAN_BODY04_DAMAGE_BCA);
TexSeqFile gHanachanHeadTextureSequenceFile(ASSET_HANACHAN_HEAD_BTP);
TexSeqFile gHanachanBody01TextureSequenceFile(ASSET_HANACHAN_BODY01_BTP);
TexSeqFile gHanachanBody02TextureSequenceFile(ASSET_HANACHAN_BODY02_BTP);
TexSeqFile gHanachanBody03TextureSequenceFile(ASSET_HANACHAN_BODY03_BTP);
TexSeqFile gHanachanBody04TextureSequenceFile(ASSET_HANACHAN_BODY04_BTP);

/* Tables the body-segment code indexes by part: talk message ids, particle
 * ids, the model/texture-sequence/animation handles, segment spacing and clip
 * radius. */
const short sTalkMessageIds[4] = {0x00c6, 0x00c7, 0x00c8, 0x00c9};
const u32 sSegmentParticleIds[4] = {0x6a, 0x6b, 0x6c, 0};
ModelFile *const sSegmentModelFiles[5] = {
    &gHanachanHeadModelFile,   &gHanachanBody01ModelFile, &gHanachanBody02ModelFile,
    &gHanachanBody03ModelFile, &gHanachanBody04ModelFile,
};
TexSeqFile *const sSegmentTexSeqFiles[5] = {
    &gHanachanHeadTextureSequenceFile,   &gHanachanBody01TextureSequenceFile,
    &gHanachanBody02TextureSequenceFile, &gHanachanBody03TextureSequenceFile,
    &gHanachanBody04TextureSequenceFile,
};
AnimFile *const sSegmentWaitAnims[5] = {
    &gHanachanHeadWaitAnimationFile,   &gHanachanBody01WaitAnimationFile,
    &gHanachanBody02WaitAnimationFile, &gHanachanBody03WaitAnimationFile,
    &gHanachanBody04WaitAnimationFile,
};
AnimFile *const sSegmentWalkAnims[5] = {
    &gHanachanHeadWalkAnimationFile,   &gHanachanBody01WalkAnimationFile,
    &gHanachanBody02WalkAnimationFile, &gHanachanBody03WalkAnimationFile,
    &gHanachanBody04WalkAnimationFile,
};
AnimFile *const sSegmentWalkStartAnims[5] = {
    &gHanachanHeadWalkStartAnimationFile,   &gHanachanBody01WalkStartAnimationFile,
    &gHanachanBody02WalkStartAnimationFile, &gHanachanBody03WalkStartAnimationFile,
    &gHanachanBody04WalkStartAnimationFile,
};
AnimFile *const sSegmentWalkEndAnims[5] = {
    &gHanachanHeadWalkEndAnimationFile,   &gHanachanBody01WalkEndAnimationFile,
    &gHanachanBody02WalkEndAnimationFile, &gHanachanBody03WalkEndAnimationFile,
    &gHanachanBody04WalkEndAnimationFile,
};
AnimFile *const sSegmentDamageAnims[5] = {
    &gHanachanHeadDamageAnimationFile,   &gHanachanBody01DamageAnimationFile,
    &gHanachanBody02DamageAnimationFile, &gHanachanBody03DamageAnimationFile,
    &gHanachanBody04DamageAnimationFile,
};
const int sSegmentSpacing[5] = {0, 0x00057b2b, 0x000858c9, 0x0007afaf, 0x00081a98};
const s32 sSegmentClipRadius[5] = {0x0004399a, 0x0003e666, 0x0004b666, 0x0003e666, 0x0004b666};

/* Per-health state timer. */
unsigned char sDemoWaitTimeByHealth[4] = {0x5e, 0x40, 0x22, 0x5e};

/* Per-segment walk speed targets (20.12: 16.0, 20.0, 24.0, 4.0). */
int sWalkSpeedByIndex[4] = {0x10000, 0x14000, 0x18000, 0x4000};

daHanachan_c::State sHanachanStates[11] = {
    {&daHanachan_c::StateDemoWaitInit, &daHanachan_c::StateDemoWaitMain, "DEMOWAIT"},
    {&daHanachan_c::StateDemoCallInit, &daHanachan_c::StateDemoCallMain, "DEMOCALL"},
    {&daHanachan_c::StateMoveStopInit, &daHanachan_c::StateMoveStopMain, "MOVE_STOP"},
    {&daHanachan_c::StateMoveStartInit, &daHanachan_c::StateMoveStartMain, "MOVE_START"},
    {&daHanachan_c::StateMoveInit, &daHanachan_c::StateMoveMain, "MOVE"},
    {&daHanachan_c::StateDamageInit, &daHanachan_c::StateDamageMain, "DAMAGE"},
    {&daHanachan_c::StateDamageTalkInit, &daHanachan_c::StateDamageTalkMain, "DAMAGETALK"},
    {&daHanachan_c::StateDeadInit, &daHanachan_c::StateDeadMain, "DEAD"},
    {&daHanachan_c::StateDamageStopInit, &daHanachan_c::StateDamageStopMain, "DAMAGE_STOP"},
    {&daHanachan_c::StateDamageWaitInit, &daHanachan_c::StateDamageWaitMain, "DAMAGE_WAIT"},
    {&daHanachan_c::StateDamageStartInit, &daHanachan_c::StateDamageStartMain, "DAMAGE_START"},
};

extern "C" {
u32 sHanachanBssTail[1];
}
