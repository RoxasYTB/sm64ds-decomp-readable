//cpp
/* daKrpa_c -- the flame spitter (KERONPA), ov070; it spits KERONPA_FIRE.
 *
 * It turns toward the closest visible player within 700.0 (0x800 a frame)
 * and pulses in size from a frame table. With a player tracked, and while
 * it stands above gWaterHeight, it counts 115 frames and then spits: on
 * frame 30 of that animation it spawns KERONPA_FIRE (actor 0x10f, see
 * d_a_kp_fr.cpp) 80.0 in front of itself and plays sound 0x105. A collider
 * hit with flag 0x10 knocks it away tumbling (a mega kill, state 3). A
 * touch while it is being eaten (flag 0x20000) sends it to state 2, which
 * poofs it once neither 0x20000 nor 0x40000 is set.
 *
 * One TU, 25 functions. It began as the old one-function files
 * concatenated in reverse ROM order.
 *
 * DO NOT "TIDY" THESE -- each one is load-bearing:
 *   mwcc emits one .text section per ordinary definition in reverse source
 *   order; the inline destructor group comes out retail D1 then D0, no D2.
 *   ExecuteKnockedAway calls dBgCh_Actr_UpdateDiscreteNoLava_veneer: the
 *   veneer is the retail call destination.
 */

// What stays, and why:
// - The data_ov070_* SharedFilePtr / BCA / frame tables / state records are
//   overlay .data, not this TU's data claim (consumers: the spit sequencer
//   and the size-pulse reader in this TU).
// - The two Matrix4x3_FromRotation* helpers keep a local extern "C": this
//   TU's Matrix4x3 is the nested one, and math/MtxStack.h does not declare
//   FromRotationXYZExt.
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_krpa_AssetId { ASSET_KERONPA_BMD = 0x0351 };

#include "daKrpa_c.h"
#include "SpawnInfo.h"
#include "dBgCh_Gnd.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "BCA_File.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define KRPA_ENTER_IDLE_STATE_TIMER_FRAMES 115
#define KRPA_EXECUTE_IDLE_STATE_TIMER_FRAMES 115
#define KRPA_ENTER_KNOCKED_AWAY_STATE_TIMER_FRAMES 45

/* Opacity (0..31) of the drop shadow. */
#define KRPA_SHADOW_ALPHA 15
#define KRPA_IDLE_CURVE_FRAMES 100 /* frames of sKrpaIdleScaleCurve */
#define KRPA_SPIT_CURVE_FRAMES 71 /* frames of sKrpaSpitScaleCurve */
#define KRPA_SPIT_FIRE_FRAME 30 /* spit scale-curve frame on which the fireball leaves */
#define KRPA_SHADOW_RADIUS 70 /* shadow radius per unit of scale */

/* sKrpaStates indices: the state ChangeState installs. */
#define STATE_IDLE 0
#define STATE_SPIT 1
#define STATE_EATEN 2
#define STATE_KNOCKED_AWAY 3



/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_KERONPA_FIRE 271

extern int gWaterHeight;

daKrpa_c *daKrpa_c_classInit() {
    return new daKrpa_c();
}

extern "C" SpawnInfo<daKrpa_c> g_profile_KERONPA = {
    daKrpa_c_classInit, 0x010e, 0x0081, 0x00000003, 0x00000000, 0x0002d000, 0x01000000, 0x00ed8000};
void daKrpaFrameController::SetFrames(const u32 *frames, u32 count, u32 mode) {
    this->frames = frames;
    this->count = count;
    this->mode = mode;
    this->cursor = 0;
}
u32 daKrpaFrameController::NextFrame() {
    switch (this->mode) {
    case 0:
        if (this->cursor < this->count)
            ++this->cursor;
        break;
    case 1:
        ++this->cursor;
        this->cursor %= this->count;
        break;
    }
    return this->frames[this->cursor];
}

extern ModelFile gKeronpaModelFile;

int daKrpa_c::InitResources() {
    Vector3 offset;
    BMD_File *bmd = dExtSimpleModel_c::LoadFile(gKeronpaModelFile);
    int groundDistance;
    mAnmModel.SetFile(bmd, 1, 1);
    if (!mShadowModel.InitCylinder())
        return 0;

    offset.x = 0;
    offset.y = -FX32_CONST(50);
    offset.z = 0;
    mdCcAcPos_c.Init(this, offset, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    mVertAccel = 0;
    mTerminalVelocity = 0;
    ChangeState(STATE_IDLE);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mMatrix = IDENTITY_MATRIX4X3;

    dBgCh_Gnd ground;
    ground.SetObjAndPos(mPos, this);
    if (ground.DetectClsn())
        groundDistance = (mPos.y - ground.clsnY) + FX32_CONST(30);
    else
        groundDistance = FX32_CONST(500);
    mGroundDistance = groundDistance;
    UpdateModelAndShadow();
    return 1;
}

int daKrpa_c::Behavior() {
    ExecuteState();
    UpdateModelAndShadow();
    return 1;
}

int daKrpa_c::Render() {
    mAnmModel.Render(&mScale);
    return 1;
}


void daKrpa_c::OnPendingDestroy() {}


int daKrpa_c::CleanupResources() {
    gKeronpaModelFile.Release();
    return 1;
}
extern daKrpaState sKrpaStates[];
void daKrpa_c::ChangeState(int state) {
    this->mStateMethods = &sKrpaStates[state];
    this->EnterState();
}
void daKrpa_c::EnterState() {
    daKrpaStateMethod *method = &this->mStateMethods->init;
    (this->**method)();
}
void daKrpa_c::ExecuteState() {
    daKrpaStateMethod *method = &this->mStateMethods->behavior;
    (this->**method)();
}
extern const s16 sKrpaIdleRotationKeys[2] = {
    0,
    0,
};

extern const s32 sKrpaSpitTranslationKeys[1] = {
    0x0000,
};

/* Idle: two bones, scale keyed every frame on both, vertical translation on
 * the first bone. */
extern const BCA_BoneTrack sKrpaIdleBoneTracks[2] = {
    {{{0, 1, 0}, {0, 1, 0}, {0, 1, 0}},
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
     {{0, 0, 0}, {0, 1, 1}, {0, 0, 0}}},
    {{{0, 0, 99}, {0, 0, 99}, {0, 0, 99}},
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}},
};

/* Spit: two bones, scale on both, pitch on the first. */
extern const BCA_BoneTrack sKrpaSpitBoneTracks[2] = {
    {{{0, 1, 0}, {0, 1, 0}, {0, 1, 0}},
     {{0, 1, 0}, {0, 0, 70}, {0, 0, 70}},
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}},
    {{{0, 0, 70}, {0, 0, 70}, {0, 0, 70}},
     {{0, 0, 70}, {0, 0, 70}, {0, 0, 70}},
     {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}},
};

extern const s16 sKrpaSpitRotationKeys[72] = {
    2,    6,    12,  20,  28,   35,   42,   47,   49,   48,   43,   32,   18,   0,    -19,
    -39,  -59,  -78, -96, -112, -126, -138, -148, -156, -162, -164, -163, -159, -151, -139,
    -123, -103, -78, 147, 226,  260,  245,  231,  217,  204,  191,  178,  166,  154,  143,
    132,  122,  112, 102, 93,   85,   76,   68,   61,   54,   47,   41,   36,   30,   26,
    21,   17,   13,  10,  8,    5,    3,    2,    1,    0,    0,    0,
};

extern const s32 sKrpaScaleTranslationKeys[272] = {
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
    /* Translation cycles through one rise and fall over the 100-frame idle. */
    0x0000, 0x07a7, 0x06b5, 0x05ce, 0x04f5, 0x0429, 0x036c, 0x02bf, 0x0222, 0x0197, 0x011f,
    0x00ba, 0x006a, 0x0030, 0x000c, 0x0000, 0x000c, 0x0030, 0x006a, 0x00ba, 0x011f, 0x0197,
    0x0222, 0x02bf, 0x036c, 0x0429, 0x04f5, 0x05ce, 0x06b5, 0x07a7, 0x08a4, 0x09ab, 0x0aba,
    0x0bd2, 0x0cf0, 0x0e14, 0x0f3e, 0x106b, 0x119b, 0x12cd, 0x1400, 0x1533, 0x1665, 0x1795,
    0x18c2, 0x19ec, 0x1b10, 0x1c2e, 0x1d46, 0x1e55, 0x1f5c, 0x2059, 0x214b, 0x2232, 0x230b,
    0x23d7, 0x2494, 0x2541, 0x25de, 0x2669, 0x26e1, 0x2746, 0x2796, 0x27d0, 0x27f4,
    0x2800, 0x27f4, 0x27d0, 0x2796, 0x2746, 0x26e1, 0x2669, 0x25de, 0x2541, 0x2494, 0x23d7, 0x230b,
    0x2232, 0x214b, 0x2059, 0x1f5c, 0x1e55, 0x1d46, 0x1c2e, 0x1b10, 0x19ec, 0x18c2, 0x1795, 0x1665,
    0x1533, 0x1400, 0x12cd, 0x119b, 0x106b, 0x0f3e, 0x0e14, 0x0cf0, 0x0bd2, 0x0aba, 0x09ab, 0x08a4,
};

/* The ROM templates UpdateFileOffsets rebases on load. */
BCA_File sKrpaIdleAnimation = {
    {2, 0},
    100,
    0,
    {0, 0, 0},
    (s32 *)(sKrpaScaleTranslationKeys + 71),
    (s16 *)sKrpaIdleRotationKeys,
    (s32 *)(sKrpaScaleTranslationKeys + 171),
    (BCA_BoneTrack *)sKrpaIdleBoneTracks,
};
BCA_File sKrpaSpitAnimation = {
    {2, 0},
    70,
    0,
    {0, 0, 0},
    (s32 *)sKrpaScaleTranslationKeys,
    (s16 *)sKrpaSpitRotationKeys,
    (s32 *)sKrpaSpitTranslationKeys,
    (BCA_BoneTrack *)sKrpaSpitBoneTracks,
};
extern const u32 sKrpaSpitScaleCurve[] = {
    0x1007, 0x100b, 0x1012, 0x101e, 0x1036, 0x105d, 0x1098, 0x10eb, 0x115c, 0x11ee, 0x1379, 0x1638,
    0x1948, 0x1bc6, 0x1ccd, 0x1c7c, 0x1bc4, 0x1af7, 0x1b5b, 0x1bc9, 0x1c3b, 0x1cad, 0x1d1a, 0x1d7b,
    0x1dcc, 0x1e08, 0x1e29, 0x1e2b, 0x1e07, 0x1dba, 0x1d3d, 0x1c8b, 0x1ba0, 0x118e, 0x800,  0x804,
    0x811,  0x826,  0x842,  0x866,  0x88f,  0x8bf,  0x8f5,  0x92f,  0x96e,  0x9b2,  0x9f9,  0xa43,
    0xa8f,  0xade,  0xb2f,  0xb81,  0xbd3,  0xc26,  0xc79,  0xccb,  0xd1c,  0xd6b,  0xdb8,  0xe03,
    0xe4a,  0xe8e,  0xece,  0xf09,  0xf3f,  0xf70,  0xf9a,  0xfbf,  0xfdc,  0xff2,  0x1000,
};
extern const u32 sKrpaIdleScaleCurve[] = {
    0x1001, 0x1003, 0x1006, 0x100b, 0x1011, 0x1018, 0x1021, 0x102a, 0x1035, 0x1040, 0x104c, 0x1059,
    0x1067, 0x1076, 0x1085, 0x1094, 0x10a5, 0x10b6, 0x10c7, 0x10d8, 0x10ea, 0x10fc, 0x110e, 0x1121,
    0x1133, 0x1146, 0x1158, 0x116a, 0x117c, 0x118e, 0x11a0, 0x11b1, 0x11c2, 0x11d2, 0x11e2, 0x11f1,
    0x11ff, 0x120d, 0x121a, 0x1227, 0x1232, 0x123c, 0x1246, 0x124e, 0x1255, 0x125b, 0x1260, 0x1264,
    0x1266, 0x1266, 0x1266, 0x1264, 0x1260, 0x125b, 0x1255, 0x124e, 0x1246, 0x123c, 0x1232, 0x1227,
    0x121a, 0x120d, 0x11ff, 0x11f1, 0x11e2, 0x11d2, 0x11c2, 0x11b1, 0x11a0, 0x118e, 0x117c, 0x116a,
    0x1158, 0x1146, 0x1133, 0x1121, 0x110e, 0x10fc, 0x10ea, 0x10d8, 0x10c7, 0x10b6, 0x10a5, 0x1094,
    0x1085, 0x1076, 0x1067, 0x1059, 0x104c, 0x1040, 0x1035, 0x102a, 0x1021, 0x1018, 0x1011, 0x100b,
    0x1006, 0x1003, 0x1001, 0x1000,
};

int daKrpa_c::EnterIdle() {
    this->mAnmModel.SetAnim(&sKrpaIdleAnimation, ANIM_LOOP, FX32_ONE, 0);
    this->mFrameController.SetFrames(sKrpaIdleScaleCurve, KRPA_IDLE_CURVE_FRAMES, 1);
    this->mStateTimer = KRPA_ENTER_IDLE_STATE_TIMER_FRAMES;
    this->mStateIndex = STATE_IDLE;
    return 1;
}
int daKrpa_c::ExecuteIdle() {
    if (this->mPlayer) {
        if (this->mPos.y > gWaterHeight) {
            if (DecIfAbove0_Byte(&this->mStateTimer) == 0)
                this->ChangeState(STATE_SPIT);
        }
    } else {
        this->mStateTimer = KRPA_EXECUTE_IDLE_STATE_TIMER_FRAMES;
    }
    this->mAnmModel.Advance();
    u32 frame = this->mFrameController.NextFrame();
    this->mScale.x = frame;
    this->mScale.y = frame;
    this->mScale.z = frame;
    this->TrackClosestPlayer();
    this->HandlePlayerHit();
    this->mdCcAcPos_c.Clear();
    this->mdCcAcPos_c.Update();
    return 1;
}
int daKrpa_c::EnterSpit() {
    this->mAnmModel.SetAnim(&sKrpaSpitAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);
    this->mFrameController.SetFrames(sKrpaSpitScaleCurve, KRPA_SPIT_CURVE_FRAMES, 0);
    this->mStateIndex = STATE_SPIT;
    return 1;
}
int daKrpa_c::ExecuteSpit() {
    if (this->mFrameController.cursor == KRPA_SPIT_FIRE_FRAME) {
        Vector3 firePos;
        int cosv = FX_CosIdx((u16)this->mAngle.y >> 4);
        int sinv = FX_SinIdx((u16)this->mAngle.y >> 4);
        int offZ = FX_MUL(cosv, FX32_CONST(80));
        int offX = FX_MUL(sinv, FX32_CONST(80));
        int x = this->mPos.x + offX;
        int z = this->mPos.z + offZ;
        int y = this->mPos.y - FX32_CONST(41);
        firePos.x = x;
        firePos.z = z;
        firePos.y = y;
        dActor_c::Spawn(ACTOR_KERONPA_FIRE, 0, firePos, &this->mAngle, this->mAreaId, -1);
        PlayBank3SoundAt(NCS_SE_SCT_SPK_FIRE, &this->mCamSpacePos);
    }
    if (this->mFrameController.cursor == this->mFrameController.count)
        this->ChangeState(STATE_IDLE);
    this->mAnmModel.Advance();
    u32 frame = this->mFrameController.NextFrame();
    this->mScale.x = frame;
    this->mScale.y = frame;
    this->mScale.z = frame;
    this->TrackClosestPlayer();
    this->HandlePlayerHit();
    this->mdCcAcPos_c.Clear();
    this->mdCcAcPos_c.Update();
    return 1;
}
int daKrpa_c::EnterEaten() {
    this->mdCcAcPos_c.Clear();
    this->mStateIndex = STATE_EATEN;
    return 1;
}
int daKrpa_c::ExecuteEaten() {
    int flags = this->mFlags;
    int blocked = (flags & MFLAG_YOSHI_MOUTH_A) != 0;
    if (!blocked) {
        blocked = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (!blocked) {
            this->PoofDust();
            this->MarkForDestruction();
        }
    }
    return 1;
}
int daKrpa_c::EnterKnockedAway() {
    Sound::PlayBank0(NCS_SE_PT_HIT_S, this->mCamSpacePos);
    this->mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    this->mVertAccel = -FX32_CONST(2);
    this->mTerminalVelocity = -FX32_CONST(60);
    this->mHorzSpeed = FX32_CONST(10);
    this->mSpeed.y = FX32_CONST(40);
    this->mScale.x = FX32_ONE;
    this->mScale.y = FX32_ONE;
    this->mScale.z = FX32_ONE;
    this->mStateTimer = KRPA_ENTER_KNOCKED_AWAY_STATE_TIMER_FRAMES;
    this->mAnmModel.SetAnim(&sKrpaIdleAnimation, ANIM_LOOP, FX32_ONE, 0);
    Particle::System::NewSimple(kPtclKnockAwayA, this->mPos.x, this->mPos.y, this->mPos.z);
    Particle::System::NewSimple(kPtclKnockAwayB, this->mPos.x, this->mPos.y, this->mPos.z);
    this->mStateIndex = STATE_KNOCKED_AWAY;
    return 1;
}
/* The collision update veneer is retained because it is the retail call
 * destination; the rest are ordinary real class calls. */
int daKrpa_c::ExecuteKnockedAway() {
    this->mAngle.x = this->mAngle.x - DEG(22.5);
    this->mAnmModel.Advance();
    this->UpdatePos(&this->mdCcAcPos_c);
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&this->mWithMeshClsn);
    if (this->mWithMeshClsn.JustHitGround() || DecIfAbove0_Byte(&this->mStateTimer) == 0) {
        this->PoofDust();
        this->MarkForDestruction();
    }
    return 1;
}
void daKrpa_c::UpdateModelAndShadow() {
    if (this->mStateIndex == STATE_KNOCKED_AWAY) {
        Matrix4x3_FromRotationXYZExt(&this->mAnmModel.mat4x3, this->mAngle.x, this->mAngle.y,
                                     this->mAngle.z);
    } else {
        Matrix4x3_FromRotationY(&this->mAnmModel.mat4x3, this->mAngle.y);
    }
    this->mAnmModel.mat4x3.t.x = this->mPos.x >> 3;
    this->mAnmModel.mat4x3.t.y = this->mPos.y >> 3;
    this->mAnmModel.mat4x3.t.z = this->mPos.z >> 3;
    this->mMatrix.t.x = this->mPos.x >> 3;
    this->mMatrix.t.y = this->mPos.y >> 3;
    this->mMatrix.t.z = this->mPos.z >> 3;
    DropShadowRadHeight(this->mShadowModel, this->mMatrix, this->mScale.x * KRPA_SHADOW_RADIUS,
                        this->mGroundDistance, KRPA_SHADOW_ALPHA);
}

void daKrpa_c::TrackClosestPlayer() {
    daPly_c *player = this->ClosestNonVanishPlayer();
    if (!player) {
        this->mPlayer = 0;
        return;
    }
    if (Vec3_Dist(&this->mPos, &player->mPos) >= FX32_CONST(700)) {
        this->mPlayer = 0;
        return;
    }
    this->mPlayer = player;
    ApproachLinear(this->mAngle.y, Vec3_HorzAngle(&this->mPos, &player->mPos), DEG(11.25));
}
static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daKrpa_c::HandlePlayerHit() {
    u32 id = this->mdCcAcPos_c.otherOwner;
    if (id == 0)
        return;
    dActor_c *found = dActor_c::FindWithID(id);
    if (found == 0)
        return;
    if (!IsPlayerActor(found))
        return;
    daPly_c *player = (daPly_c *)found;
    if (IsBeingEaten(this)) {
        this->ChangeState(STATE_EATEN);
        return;
    }
    if ((this->mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) == 0)
        return;
    this->mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &this->mPos);
    this->mAngle.y = (short)(this->mPrevAngle.y + DEG(180));
    player->IncMegaKillCount();
    this->ChangeState(STATE_KNOCKED_AWAY);
}


int daKrpa_c::OnYoshiTryEat() {
    return YOSHI_EAT_FIRE;
}


/* No separate body: the inline class destructor plus vtable instantiation
 * makes mwcc emit the retail deleting variant after D1. */


/* No separate body: the inline class destructor emits this complete variant
 * first, through the class vtable instantiated in this TU. */

/* Retail initializer order is the model handle (file 0x351) with its
 * destructor registration, then the eight {init,behavior} state-method
 * records copied in ascending table slot. */
ModelFile gKeronpaModelFile(ASSET_KERONPA_BMD);
daKrpaState sKrpaStates[4] = {
    {(daKrpaStateMethod)&daKrpa_c::EnterIdle, (daKrpaStateMethod)&daKrpa_c::ExecuteIdle},
    {(daKrpaStateMethod)&daKrpa_c::EnterSpit, (daKrpaStateMethod)&daKrpa_c::ExecuteSpit},
    {(daKrpaStateMethod)&daKrpa_c::EnterEaten, (daKrpaStateMethod)&daKrpa_c::ExecuteEaten},
    {(daKrpaStateMethod)&daKrpa_c::EnterKnockedAway,
     (daKrpaStateMethod)&daKrpa_c::ExecuteKnockedAway},
};
