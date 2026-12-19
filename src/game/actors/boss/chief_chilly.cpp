enum daKing_Donketu_c_AssetId {
    ASSET_KING_ICE_DONKETU_DAMAGE_BCA = 0x0354,
    ASSET_KING_ICE_DONKETU_DEAD_BCA = 0x0355,
    ASSET_KING_ICE_DONKETU_HIT_BCA = 0x0356,
    ASSET_KING_ICE_DONKETU_JUMP_ED_BCA = 0x0357,
    ASSET_KING_ICE_DONKETU_JUMP_ST_BCA = 0x0358,
    ASSET_KING_ICE_DONKETU_MODEL_BMD = 0x0359,
    ASSET_KING_ICE_DONKETU_WAIT_BCA = 0x035a,
    ASSET_KING_ICE_DONKETU_WALK_BCA = 0x035b
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/boss/chief_chilly.h"
#include "game/game_decls.h"
#include "engine/math/calc.h"
#include "base_types.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/save/save_file.h"
#include "menu/message/message_screen.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/collision/terrain_query_ray.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define KING_DONKETU_COINS_FOR_MUSHROOM 30
#define KING_DONKETU_MAX_LEAP_HOPS 7
#define KING_DONKETU_TURN_WAIT_FRAMES 30
#define KING_DONKETU_TALK_CAMERA_FLAG_3 2
#define KING_DONKETU_FOOT_JOINT 2
#define KING_DONKETU_DROP_RAND_MASK 7
#define KING_DONKETU_DROP_COUNT_MASK 3
#define KING_DONKETU_COIN_ANGLE_RAND_MASK 0xf
#define KING_DONKETU_KEY_SPAWN_PARAM 4
#define KING_DONKETU_EDGE_WOBBLE_FRAMES 130
#define KING_DONKETU_SLIDE_SPEED 10
#define KING_DONKETU_CHASE_PAUSE_RAND_MASK 7
#define KING_DONKETU_CHASE_PAUSE_FRAMES 15
#define KING_DONKETU_CHASE_TURN_STEP 0x1d0
#define KING_DONKETU_STEP_FRAME_A 0
#define KING_DONKETU_STEP_FRAME_B 0xe
#define KING_DONKETU_INTRO_STOMP_FRAME 7
#define KING_DONKETU_PTCL_STEP_A 0x77
#define KING_DONKETU_PTCL_STEP_B 0x78

#define KING_DONKETU_HITS_PHASE_B 2

#define KING_DONKETU_LANDED_WAYPOINT 0xff

#define KING_DONKETU_MSG_UPDATE_DEFEAT_CUTSCENE2_BASE 0xe7
#define KING_DONKETU_MSG_UPDATE_INTRO_TALK_BASE 0xe3

#define KING_DONKETU_NUM_FOOT_POS 2
#define KING_DONKETU_NUM_WAYPOINTS 8

#define KING_DONKETU_HANDLE_HIT_HIT_COOLDOWN_FRAMES 16
#define KING_DONKETU_HANDLE_HIT_STATE_TIMER_FRAMES 30
#define KING_DONKETU_ENTER_DEFEAT_CUTSCENE1_STATE_TIMER_FRAMES 50
#define KING_DONKETU_ENTER_LEAP_TO_SPAWN_STATE_TIMER_FRAMES 10
#define KING_DONKETU_ENTER_WAYPOINT_HOP_STATE_TIMER_FRAMES 2
#define KING_DONKETU_ENTER_FIRST_WAYPOINT_HOP_STATE_TIMER_FRAMES 10
#define KING_DONKETU_ENTER_EDGE_WOBBLE_STATE_TIMER_FRAMES 90
#define KING_DONKETU_UPDATE_TURN_TO_SPAWN_STATE_TIMER_FRAMES 30

#define KING_DONKETU_BLEND_FRAMES 4

#define KING_DONKETU_POS_SHIFT 3

#define KING_DONKETU_HIT_MASK (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | 0x10000)
#define KING_DONKETU_HIT_MASK_2 (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_FIRE | 0x10000)
#define KING_DONKETU_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_FIRE | 0x10000)

#define KING_DONKETU_SHADOW_ALPHA 15
#define KING_DONKETU_EMIT_RADIUS 0x14
#define KING_DONKETU_NUM_KEY_MODELS 4
#define KING_DONKETU_HITS_PHASE_A 3

#define CHASE_PHASE_WALK 0
#define CHASE_PHASE_BRAKE 1
#define CHASE_PHASE_BRAKE_AFTER_HIT 2
#define CHASE_PHASE_PAUSE 3

enum KingDonketuActorID {
    ACTOR_PLAYER = 191,
    ACTOR_SCALEUP_KINOKO = 277,
    ACTOR_OBJ_KEY = 282,
    ACTOR_COIN = 288,
    ACTOR_OBJ_BLUE_FIRE = 317
};

enum KingDonketuSound {
    SND_ANIM_FRAME_STOMP = 0x167,
    SND_CHASE_STEP = 0x168,
    SND_CHASE_BRAKE = 0x169,
    SND_REVERSE_AFTER_HURT = 0x16a,
    SND_HIT_REGISTERED = 0x16b,
    SND_BIG_LANDING = 0x16c,
    SND_HOP_LANDING = 0x16d,
    SND_HOP_LAUNCH = 0x16f,
    SND_TALK_DONE = 0x12a,
    SND_POOF = 0xbb
};

struct C;
typedef int (C::*PMF)();
struct C { char pad[0x37c]; PMF *pp; };

enum Bool { FALSE, TRUE };

extern AnimFile gKingIceDonketuDeadAnimationFile;
extern AnimFile gKingIceDonketuWalkAnimationFile;
extern AnimFile gKingIceDonketuJumpEdAnimationFile;
extern ModelFile gKingIceDonketuModelModelFile;
extern AnimFile gKingIceDonketuHitAnimationFile;
extern AnimFile gKingIceDonketuDamageAnimationFile;
extern AnimFile gKingIceDonketuJumpStAnimationFile;
extern AnimFile gKingIceDonketuWaitAnimationFile;

struct CylinderOffset {
    fx32 x, y, z;
};
extern CylinderOffset sKingDonketuCylinderOffset;

extern daKing_Donketu_c::State sWaypointHopState;
extern daKing_Donketu_c::State sKingDonketuIntroTalkState;
extern daKing_Donketu_c::State sLeapToSpawnState;
extern daKing_Donketu_c::State sIntroTalkEndState;
extern daKing_Donketu_c::State sKingDonketuChaseState;
extern daKing_Donketu_c::State sDefeatState;
extern daKing_Donketu_c::State sJumpEndState;
extern daKing_Donketu_c::State sTurnToSpawnState;
extern daKing_Donketu_c::State sHitReactionState;
extern daKing_Donketu_c::State sDefeatCutscene1State;
extern daKing_Donketu_c::State sKnockedOffEdgeState;
extern daKing_Donketu_c::State sEdgeWobbleState;
extern daKing_Donketu_c::State sDefeatCutscene2State;
extern daKing_Donketu_c::State sDefeatFallState;
extern daKing_Donketu_c::State sFirstWaypointHopState;
extern daKing_Donketu_c::State sDefeatCutscene3State;

extern "C" {
struct BCA_File;
extern ModelFile gScaleUpKinokoModelFile;
extern short Vec3_HorzAngle(const Vector3 *a, const Vector3 *b);
extern void Matrix4x3_FromRotationY(Matrix4x3 *m, int angle);
extern void MTX_MultVec43(const VecFx32 *in, const Matrix4x3 *m, VecFx32 *out);
extern void MTX_Concat43(void *dst, void *a, void *b);
extern dCamera_c *gCamera;
extern union Matrix4x3 gScratchMtx;
extern void Vec3_Sub(Vector3 *out, const Vector3 *a, const Vector3 *b);
extern fx32 Vec3_HorzLen(const Vector3 *v);
extern int Vec3_ApproachHorz(Vector3 *, Vector3 *, int);

}
int ChiefChilly_ChangeState(C *c, PMF *p);
extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);
extern "C" {
extern void Matrix4x3_ApplyInPlaceToRotationX(union Matrix4x3 *m, short angX);

extern void Vec3_Asr(Vector3 *d, Vector3 *s, int sh);
extern void Matrix4x3_FromTranslation(union Matrix4x3 *m, int x, int y, int z);
extern void Matrix4x3_ApplyInPlaceToRotationXYZExt(void* m, int x, int y, int z);
}
extern s16 Vec3_VertAngle(const Vector3 *a, const Vector3 *b);
extern void UnloadKeyModels(int i);

daKing_Donketu_c::~daKing_Donketu_c()
{
}

void daKing_Donketu_c::RenewLoopedParticles() {
    Vector3 pos, in, out;
    int y;
    pos.x = mPos.x;
    y = mPos.y;
    pos.y = y;
    pos.z = mPos.z;
    pos.y = y + FX_MUL(mScale.x, FX32_CONST(30));

    Vec3_HorzAngle(&mPos, &mSpawnPos);
    in.z = 0; in.z = FX32_CONST(200); in.x = 0; in.y = 0;
    out.x = 0; out.y = 0; out.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);
    pos.x = pos.x + out.x;
    pos.z = pos.z + out.z;
    mParticleId0 = Particle::System::New(mParticleId0, KING_DONKETU_PTCL_STEP_A, pos.x, pos.y, pos.z, 0, 0);
    mParticleId1 = Particle::System::New(mParticleId1, KING_DONKETU_PTCL_STEP_B, pos.x, pos.y, pos.z, 0, 0);
    if (mParticleId0 != 0) {
        Particle::System *sys = Particle::System::FromUniqueID(mParticleId0);
        if (sys != 0)
            sys->emitRadius = mScale.x * KING_DONKETU_EMIT_RADIUS;
    }
    if (mParticleId1 == 0)
        return;
    {
        Particle::System *sys = Particle::System::FromUniqueID(mParticleId1);
        if (sys != 0)
            sys->emitRadius = mScale.x * KING_DONKETU_EMIT_RADIUS;
    }
}

void daKing_Donketu_c::SpawnLandingEffects(int strength) {
    Vector3 bonePos;
    Vector3 pos;
    Vector3 offset;
    Vector3 rotated;
    Vector3 shifted;
    Vector3 dustPos;
    gCamera->ShakeFromPoint(&mPos, strength);
    gScratchMtx = mBlendAnmModel.mat4x3;
    MTX_Concat43(&mBlendAnmModel.data.transforms[mStepBoneIdx], &gScratchMtx, &gScratchMtx);
    mStepBoneIdx ^= 1;
    bonePos.x = gScratchMtx.t.x;
    bonePos.y = gScratchMtx.t.y;
    bonePos.z = gScratchMtx.t.z;
    Vec3_Lsl(&shifted, &bonePos, KING_DONKETU_POS_SHIFT);
    bonePos = shifted;
    if (mState == &sKingDonketuChaseState) {
        dustPos = bonePos;
        HugeLandingDustAt(dustPos, 1);
        return;
    }
    pos = mPos;
    if (mState == &sKnockedOffEdgeState || mState == &sDefeatFallState) {
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
        offset.z = -FX32_CONST(230);
        rotated.x = 0;
        rotated.y = 0;
        rotated.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&offset, &gScratchMtx, &rotated);
        pos.x += rotated.x;
        pos.z += rotated.z;
    }
    Particle::System::NewSimple(kPtclChiefChillyStepA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclChiefChillyStepB, pos.x, pos.y, pos.z);
}

void daKing_Donketu_c::SpawnHitParticles(dActor_c *b) {
    Vector3 dir, pos, aim, diff;
    s16 yaw, pitch;
    fx32 radius, horz;

    const Vector3 &target = b->mPos;
    pos = mPos;
    aim = target;
    radius = mdCcAcPos_c.radius;
    pos.y += mdCcAcPos_c.height;
    aim.y += FX32_CONST(70);
    Vec3_Sub(&diff, &aim, &pos);
    dir = diff;
    yaw = cstd::atan2(dir.x, dir.z);
    pitch = cstd::atan2(dir.y, Vec3_HorzLen(&dir));
    horz = FX_MUL(radius, FX_CosIdx((u16)pitch >> 4));
    pos.x += FX_MUL(horz, FX_SinIdx((u16)yaw >> 4));
    pos.y += FX_MUL(radius, FX_SinIdx((u16)pitch >> 4));
    pos.z += FX_MUL(horz, FX_CosIdx((u16)yaw >> 4));
    Particle::System::NewSimple(kPtclChiefChillyHitA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclChiefChillyHitB, pos.x, pos.y, pos.z);
}

s32 daKing_Donketu_c::HandleHit() {
    dActor_c* target;
    s32 hit;
    u32 id;

    if (DecIfAbove0_Short(&mHitCooldown) != 0)
        return 0;
    id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return 0;
    target = dActor_c::FindWithID(id);
    if (!target)
        return 0;

    hit = 0;
    if (mdCcAcPos_c.hitFlags & (DCC_EGG | DCC_EXPLOSION)) {
        SpawnHitParticles(this);
        mHorzSpeed = FX32_CONST(32);
        hit = 1;
    }

    {
        int isBf = (target->actorID == ACTOR_PLAYER);
        if (isBf == 1) {
            daPly_c *player = (daPly_c *)target;
            if (player->mIsMega != 0) {
                s32 flags = mdCcAcPos_c.hitFlags & KING_DONKETU_HIT_MASK;
                if (flags) {
                    mHorzSpeed = FX32_CONST(65);
                    hit = 1;
                }
            }
            if (hit == 0) {
                s32 flags = mdCcAcPos_c.hitFlags & KING_DONKETU_HIT_MASK_2;
                if (flags) {
                    SpawnHitParticles(this);
                    mHorzSpeed = FX32_CONST(45);
                    hit = 1;
                }
            }
            if (hit == 0) {
                if ((mdCcAcPos_c.hitFlags & (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH)) || (player->mIsMetal != 0) ||
                    (JumpedOnByPlayer(mdCcAcPos_c, *player) != 0)) {
                    SpawnHitParticles(this);
                    mHorzSpeed = FX32_CONST(32);
                    hit = 1;
                }
            }
        }
    }

    if (hit == 0) {
        if (mdCcAcPos_c.hitFlags & DCC_DIVE) {
            SpawnHitParticles(this);
            mHorzSpeed = FX32_CONST(61);
            hit = 1;
        }
    }

    if (hit != 0) {
        s32 count;
        s32 i;
        s32 shortY;
        Vector3 v;
        s32 rnd;

        mHitCooldown = KING_DONKETU_HANDLE_HIT_HIT_COOLDOWN_FRAMES;
        PlayBank3SoundAtPosition(SND_HIT_REGISTERED, &mCamSpacePos);
        rnd = RandomIntInternal(&gActorRng.value);
        if (((rnd >> 8) & KING_DONKETU_DROP_RAND_MASK) == 0) {
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            count = (rnd >> 0xc) & KING_DONKETU_DROP_COUNT_MASK;
            v.y = v.y + FX32_CONST(100);
            if (count == 0)
                count = 1;
            i = 0;
            if (count > 0) {
                do {
                    dActor_c *actor = dActor_c::Spawn(ACTOR_COIN, 0, v, 0, mAreaId, -1);
                    if (actor != 0) {
                        rnd = RandomIntInternal(&gActorRng.value);
                        shortY = ((s32)((((u32)rnd >> 8) & KING_DONKETU_COIN_ANGLE_RAND_MASK) << 0x1c)) >> 0x10;
                        actor->mPrevAngle.x = 0;
                        actor->mPrevAngle.y = (s16)shortY;
                        actor->mPrevAngle.z = 0;
                        actor->mHorzSpeed = FX32_CONST(10);
                        if (SaveData::IsCharacterUnlocked(PLAYER_CHAR_WARIO) != 0) {
                            mCoinsSpawned += 1;
                            if (mCoinsSpawned > KING_DONKETU_COINS_FOR_MUSHROOM) {
                                dActor_c *actor2 =
                                    dActor_c::Spawn(ACTOR_SCALEUP_KINOKO, 0, v, 0, mAreaId, -1);
                                if (actor2 != 0) {
                                    actor2->mPrevAngle.x = 0;
                                    actor2->mPrevAngle.y = (s16)shortY;
                                    actor2->mPrevAngle.z = 0;
                                    actor2->mHorzSpeed = FX32_CONST(10);
                                }
                                mCoinsSpawned = 0;
                            }
                        }
                    }
                    i = i + 1;
                } while (i < count);
            }
        }
        {
            void *anim = mState;
            if (anim != &sEdgeWobbleState && anim != &sHitReactionState) {
                ChiefChilly_ChangeState((C *)(this), (PMF *)&sHitReactionState);
            }
        }
        return 1;
    }

    Vector3 v2;
    v2.x = mPos.x;
    v2.y = mPos.y;
    v2.z = mPos.z;
    if (((daPly_c *)target)->Hurt(v2, 0, FX32_CONST(20), 1, 0, 1) != 0) {
        s32 *pv = &target->mPos.x;
        Particle::System::NewSimple(kPtclChiefChillyHitPlayer, pv[0], pv[1], pv[2]);
        if (mState == &sEdgeWobbleState) {
            PlayBank3SoundAtPosition(SND_HIT_REGISTERED, &mCamSpacePos);
            return 1;
        }
        mPrevAngle.y += DEG(180);
        PlayBank3SoundAtPosition(SND_REVERSE_AFTER_HURT, &mCamSpacePos);
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sKingDonketuChaseState);
        mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuHitAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_PLAY_ONCE,
                               FX32_ONE, 0);
        mBlendAnmModel.speed = FX32_ONE;
        mPhase = CHASE_PHASE_BRAKE_AFTER_HIT;
        mStateParam = FX32_CONST(2);
        mStateTimer = KING_DONKETU_HANDLE_HIT_STATE_TIMER_FRAMES;
    }
    return 0;
}

int daKing_Donketu_c::UpdateDefeat() {
    dCamera_c *cam;
    dActor_c* spawned;
    dActor_c* found;

    volatile struct Vector3_16 rot;
    struct Vector3 pos;
    cam = gCamera;
    cam->SetFlag_3();
    ApproachLinear(mScale.x, 0, FX32_CONST(0.03125));
    mScale.z = mScale.x;
    mScale.y = mScale.z;
    RenewLoopedParticles();
    if (mScale.x < FX32_CONST(0.0625)) {
        pos.x = mSpawnPos.x;
        pos.y = mSpawnPos.y;
        pos.z = mSpawnPos.z;
        Message::EndTalk();
        Sound::StopLoadedMusic_Layer3();
        Sound_SetRange0();
        Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
        pos.y = pos.y + FX32_CONST(400);
        SpawnBossLandingDustHere(1);

        {
            unsigned short a = *(unsigned short *)&mAngle.x;
            unsigned short b = *(unsigned short *)&mAngle.y;
            rot.x = b ? a : a;
            rot.y = b;
            rot.z = *(unsigned short *)&mAngle.z;
            rot.y = HorzAngleToCPlayer();
        }

        spawned = dActor_c::Spawn(ACTOR_OBJ_KEY, KING_DONKETU_KEY_SPAWN_PARAM, pos, 0, mAreaId, -1);
        found = dActor_c::FindWithActorID(ACTOR_OBJ_BLUE_FIRE, 0);
        PlayBank3SoundAtPosition(SND_POOF, &mCamSpacePos);
        if (found != 0) {
            struct Vector3 fp;
            const s32 *pv = &found->mPos.x;
            fp.x = pv[0];
            fp.y = pv[1];
            fp.z = pv[2];
            PoofDustAt(fp);
            found->MarkForDestruction();
        }
        if (spawned != 0) {
            cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
            MarkForDestruction();
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterDefeat() {
    return 1;
}

int daKing_Donketu_c::UpdateDefeatCutscene3() {
    daPly_c *pl = mTalkPlayer;
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_KID_DOWN_LV, mCamSpacePos, 0);
    gCamera->SetFlag_3();
    RenewLoopedParticles();
    if (pl->GetTalkState() == PLAYER_TALK_NONE) {
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sDefeatState);
    }
    return 1;
}

int daKing_Donketu_c::EnterDefeatCutscene3() {
    return 1;
}

int daKing_Donketu_c::UpdateDefeatCutscene2() {
    struct Vector3 msgpos[2];
    struct Vector3 la, ps, in, out;
    daPly_c *player;
    dCamera_c* cam;

    player = ClosestPlayer();
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_KID_DOWN_LV, mCamSpacePos, 0);
    if (player == 0) return 1;

    RenewLoopedParticles();

    {
        const s32 *pv = &player->mPos.x;
        msgpos[0].x = pv[0];
        msgpos[0].y = pv[1];
        msgpos[0].z = pv[2];
    }
    cam = gCamera;
    msgpos[1].x = mPos.x;
    msgpos[1].y = mPos.y;
    msgpos[1].z = mPos.z;

    cam->SetFlag_3();

    in.x = 0; in.y = 0; in.z = 0;
    out.x = 0; out.y = 0; out.z = 0;

    la.x = mSpawnPos.x;
    la.y = mSpawnPos.y;
    la.z = mSpawnPos.z;
    ps.x = mPos.x;
    ps.y = mPos.y;
    ps.z = mPos.z;

    la.y -= FX32_CONST(768);
    in.z = -FX32_CONST(1374);

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);

    ps.x = ps.x + out.x;
    ps.y = ps.y + FX32_CONST(512);
    ps.z = ps.z + out.z;

    cam->SetLookAt(la);
    cam->SetPos(ps);

    if (player != 0) {
        int msg;
        mTalkPlayer = player;
        msg = (short)(mTalkPlayer->param1 + KING_DONKETU_MSG_UPDATE_DEFEAT_CUTSCENE2_BASE);
        Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
        Message::PrepareTalk();
        if (mTalkPlayer->StartTalk(*this, 1)) {
            cam->SetFlag_3();
            if (mTalkPlayer->ShowMessage(*this, msg, &msgpos[1], 0, KING_DONKETU_TALK_CAMERA_FLAG_3)) {
                PlayBank3SoundAtPosition(SND_TALK_DONE, &mCamSpacePos);
                ChiefChilly_ChangeState((C *)(this), (PMF *)(&sDefeatCutscene3State));
            }
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterDefeatCutscene2() {
    return 1;
}

int daKing_Donketu_c::UpdateDefeatCutscene1() {
    struct Vector3 look, pos, in, out;
    daPly_c *player;
    dCamera_c* cam;

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_KID_DOWN_LV, mCamSpacePos, 0);

    player = ClosestPlayer();
    if (player != 0 && player->mIsAirborne == 0) {
        int angle;
        player->StartTalk(*this, 1);
        angle = HorzAngleToCPlayer();
        player->mAngle.x = 0;
        player->mAngle.y = angle + DEG(180);
        player->mAngle.z = 0;
    }

    RenewLoopedParticles();

    cam = gCamera;
    cam->SetFlag_3();

    in.x = 0; in.y = 0; in.z = 0;
    out.x = 0; out.y = 0; out.z = 0;

    look.x = mPos.x;
    look.y = mPos.y;
    look.z = mPos.z;
    pos.x = mSpawnPos.x;
    pos.y = mSpawnPos.y;
    pos.z = mSpawnPos.z;

    look.y += FX32_CONST(256);
    in.z = -FX32_CONST(1436);

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&in, &gScratchMtx, &out);

    pos.y -= FX32_CONST(256);
    pos.x = pos.x + out.x;
    pos.z = pos.z + out.z;

    cam->SetLookAt(look);
    cam->SetPos(pos);

    if (mStateTimer == 0) {
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sDefeatCutscene2State);
    }
    return 1;
}

short daKing_Donketu_c::EnterDefeatCutscene1() {
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuDeadAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mStateTimer = KING_DONKETU_ENTER_DEFEAT_CUTSCENE1_STATE_TIMER_FRAMES;
    return 1;
}

int daKing_Donketu_c::UpdateJumpEnd() {
    if (mBlendAnmModel.Finished()) {
        mLandedWaypoint = KING_DONKETU_LANDED_WAYPOINT;
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sKingDonketuChaseState);
    }
    return 1;
}

struct BCA_File;
int daKing_Donketu_c::EnterJumpEnd() {
    mEdgeRecovered = 0;
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuJumpEdAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_PLAY_ONCE,
                           FX32_ONE, 0);
    return 1;
}

int daKing_Donketu_c::UpdateLeapToSpawn() {
    u16 state = mStateTimer;
    if (state != 0) {
        if (state == 1) {
            mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuJumpStAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES,
                                   ANIM_PLAY_ONCE, FX32_ONE, 0);
            mBlendAnmModel.speed = FX32_ONE;
            mSpeed.y = FX32_CONST(70);
            mLandedWaypoint = KING_DONKETU_LANDED_WAYPOINT;
            mVertAccel = -FX32_CONST(3);
            if (mEdgeRecovered != 0) {
                PlayBank3SoundAtPosition(SND_HOP_LAUNCH, &mCamSpacePos);
            }
        }
        return 1;
    }
    if (mStateScratch == 0) {
        Vector3 offset;
        Vector3 rotated;
        s16 horz;
        ApproachLinear(mAngle.x, 0, DEG(45));
        horz = Vec3_HorzAngle(&mPos, &mSpawnPos);
        Vec3_VertAngle(&mPos, &mSpawnPos);
        ApproachLinear(mPrevAngle.y, horz, DEG(11.25));
        offset.x = 0;
        offset.y = 0;
        offset.z = 0;
        rotated.x = 0;
        rotated.y = 0;
        rotated.z = 0;
        if (mHitsRemaining == KING_DONKETU_HITS_PHASE_B) {
            offset.z = FX32_CONST(50);
        } else {
            offset.z = FX32_CONST(30);
        }
        Matrix4x3_FromRotationY(&gScratchMtx, horz);
        MTX_MultVec43(&offset, &gScratchMtx, &rotated);
        mSpeed.x = rotated.x;
        mSpeed.z = rotated.z;
        if (mSpeed.y < 0) {
            int id = mdCcAcPos_c.otherOwner;
            if (id != 0) {
                dActor_c *actor = dActor_c::FindWithID(id);
                if (actor != 0) {
                    enum Bool eq = (enum Bool)(actor->actorID == ACTOR_PLAYER);
                    if (eq != FALSE) {
                        VecFx32 pos = *(VecFx32 *)&actor->mPos;
                        if (mPos.y > pos.y) {
                            ((daPly_c *)actor)->CrushFromAbove(1);
                        }
                    }
                }
            }
        }
    }
    if (mWithMeshClsn.IsOnGround() != 0) {
        if (mStateScratch == 0) {
            mHorzSpeed = 0;
            mSpeed.x = 0;
            mSpeed.y = 0;
            mSpeed.z = 0;
            SpawnLandingEffects(FX32_CONST(5000));
            PlayBank3SoundAtPosition(SND_HOP_LANDING, &mCamSpacePos);
        }
        if (mHitsRemaining == 1 && mEdgeRecovered == 0) {
            mLandedWaypoint = 0;
            if (mStateScratch == 0) {
                mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuJumpEdAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES,
                                       ANIM_PLAY_ONCE, FX32_ONE, 0);
            }
            mStateScratch += 1;
            if (mStateScratch < KING_DONKETU_EDGE_WOBBLE_FRAMES) {
                return 1;
            }
        }
        ChiefChilly_ChangeState((C *)this, (PMF *)&sJumpEndState);
    }
    mAngle.y = mPrevAngle.y;
    return 1;
}

int daKing_Donketu_c::EnterLeapToSpawn() {
    mStateScratch = 0;
    mStateTimer = KING_DONKETU_ENTER_LEAP_TO_SPAWN_STATE_TIMER_FRAMES;
    return 1;
}

int daKing_Donketu_c::UpdateWaypointHop() {
    Vector3 v;

    if (mStateTimer != 0) {
        if (mStateTimer == 1) {
            mSpeed.y = FX32_CONST(90);
            mVertAccel = -FX32_CONST(5);
            mWaypointCursor++;
            mWaypointCursor &= KING_DONKETU_NUM_WAYPOINTS - 1;

            mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuDamageAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP,
                                   FX32_ONE, 0);
            mBlendAnmModel.speed = FX32_CONST(2);
        }
        return 1;
    }

    if (mHitsRemaining == KING_DONKETU_HITS_PHASE_B) {
        v = mWaypointsB[mWaypointCursor];
    } else {
        v = mWaypointsA[mWaypointCursor];
    }
    {
        short hz = Vec3_HorzAngle(&mPos, &v);
        short vt = Vec3_VertAngle(&mPos, &v);
        Vector3 in;
        Vector3 out;
        ApproachLinear(mPrevAngle.y, hz, DEG(11.25));
        in.x = 0;
        in.y = 0;
        in.z = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        in.z = FX32_CONST(80);
        Matrix4x3_FromRotationY(&gScratchMtx, hz);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, vt);
        MTX_MultVec43(&in, &gScratchMtx, &out);
        mSpeed.x = out.x;
        mSpeed.z = out.z;
    }
    if (mWithMeshClsn.IsOnGround() != 0) {
        mLandedWaypoint = mWaypointCursor;
        mHorzSpeed = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
        SpawnLandingEffects(FX32_CONST(2000));
        PlayBank3SoundAtPosition(SND_HOP_LANDING, &mCamSpacePos);
        mJumpCount++;
        if (mJumpCount > KING_DONKETU_MAX_LEAP_HOPS) {
            ChiefChilly_ChangeState((C *)this, (PMF *)&sLeapToSpawnState);
        } else {
            ChiefChilly_ChangeState((C *)this, (PMF *)&sWaypointHopState);
        }
    }
    mAngle.y = mPrevAngle.y;
    return 1;
}

int daKing_Donketu_c::EnterWaypointHop() {
    mBlendAnmModel.speed = 0;
    mStateScratch = 0;
    mStateTimer = KING_DONKETU_ENTER_WAYPOINT_HOP_STATE_TIMER_FRAMES;
    return 1;
}

int daKing_Donketu_c::UpdateFirstWaypointHop() {
    Vector3 v;

    if (mStateTimer != 0) {
        if (mStateTimer == 1) {
            mSpeed.y = FX32_CONST(90);
            mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuDamageAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP,
                                   FX32_ONE, 0);
            mBlendAnmModel.speed = FX32_CONST(2);
        }
        return 1;
    }

    ApproachLinear(mAngle.x, 0, DEG(45));
    if (mHitsRemaining == KING_DONKETU_HITS_PHASE_B) {
        v = mWaypointsB[mWaypointCursor];
    } else {
        v = mWaypointsA[mWaypointCursor];
    }
    {
        short hz = Vec3_HorzAngle(&mPos, &v);
        short vt = Vec3_VertAngle(&mPos, &v);
        Vector3 in;
        Vector3 out;
        in.z = 0;
        in.x = 0;
        in.y = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        in.z = FX32_CONST(40);
        Matrix4x3_FromRotationY(&gScratchMtx, hz);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, vt);
        MTX_MultVec43(&in, &gScratchMtx, &out);
        mSpeed.x = out.x;
        if (mStateScratch != 0 || mSpeed.y < 0) {
            mSpeed.y = out.y;
            mStateScratch = 1;
        }
        mSpeed.z = out.z;
    }
    if (mWithMeshClsn.IsOnGround() != 0) {
        mLandedWaypoint = mWaypointCursor;
        mHorzSpeed = 0;
        mSpeed.x = 0;
        mSpeed.y = 0;
        mSpeed.z = 0;
        SpawnLandingEffects(FX32_CONST(2000));
        PlayBank3SoundAtPosition(SND_HOP_LANDING, &mCamSpacePos);
        mJumpCount = 1;
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sWaypointHopState);
    }
    mAngle.y = mPrevAngle.y;
    return 1;
}

int daKing_Donketu_c::EnterFirstWaypointHop() {
    mStateTimer = KING_DONKETU_ENTER_FIRST_WAYPOINT_HOP_STATE_TIMER_FRAMES;
    mStateScratch = 0;
    mJumpCount = 0;
    mLandedWaypoint = KING_DONKETU_LANDED_WAYPOINT;
    return 1;
}

int daKing_Donketu_c::UpdateDefeatFall() {
    ApproachLinear(mAngle.x, -DEG(90), DEG(5.625));
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_KID_DOWN_LV, mCamSpacePos, 0);
    if (mSpawnPos.y > mPos.y && mWithMeshClsn.IsOnGround()) {
        SpawnLandingEffects(FX32_CONST(2000));
        PlayBank3SoundAtPosition(SND_BIG_LANDING, &mCamSpacePos);
        mHorzSpeed = 0;
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sDefeatCutscene1State);
    }
    return 1;
}

int daKing_Donketu_c::EnterDefeatFall() {
    mHorzSpeed = FX32_CONST(20);
    mSpeed.y = FX32_CONST(30);
    mVertAccel = -FX32_CONST(3);
    mSoundHandle = 0;
    return 1;
}

int daKing_Donketu_c::UpdateEdgeWobble() {
    Vector3 in;
    Vector3 out;

    mVertAccel = 0;
    mHorzSpeed = 0;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;

    if (mStateTimer == 0) {
        mHitsRemaining = 1;
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sLeapToSpawnState);
        mEdgeRecovered = 1;
        mPrevAngle.y = mAngle.y;
        return 1;
    }

    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_KID_HOLDOUT_LV, mCamSpacePos, 0);

    in.z = 0;
    in.z = FX32_CONST(120);
    in.x = 0;
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, (s16)(mAngle.y + DEG(180)));
    MTX_MultVec43(&in, &gScratchMtx, &out);
    in.x = mEdgePos.x + out.x;
    in.y = mEdgePos.y;
    in.z = mEdgePos.z + out.z;
    Vec3_ApproachHorz(&mPos, &in, FX32_CONST(20));
    mAngle.y = Vec3_HorzAngle(&mPos, &mSpawnPos);
    mPrevAngle.y = mAngle.y + DEG(180);
    mStateScratch += DEG(7.03125);
    ApproachLinear(mAngle.x, FX_MUL(mStateParam, FX_SinIdx((u16)(s16)mStateScratch >> 4)), DEG(5.625));
    if (HandleHit()) {
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sDefeatFallState);
    }
    return 1;
}

int daKing_Donketu_c::EnterEdgeWobble() {
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWalkAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mBlendAnmModel.speed = FX32_CONST(4);
    mAngle.x = 0;
    mStateScratch = 0;
    mVertAccel = 0;
    mHorzSpeed = 0;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mStateParam = -FX32_CONST(1);
    mEdgePos.x = mGroundMissPos.x;
    mEdgePos.y = mGroundMissPos.y;
    mEdgePos.z = mGroundMissPos.z;
    mSoundHandle = 0;
    mStateTimer = KING_DONKETU_ENTER_EDGE_WOBBLE_STATE_TIMER_FRAMES;
    return 1;
}

int daKing_Donketu_c::UpdateKnockedOffEdge() {
    ApproachLinear(mAngle.x, -DEG(90), DEG(5.625));
    if (mSpawnPos.y > mPos.y) {
        if (mWithMeshClsn.IsOnGround()) {
            SpawnLandingEffects(FX32_CONST(4000));
            mHorzSpeed = 0;
            mPrevAngle.y = Vec3_HorzAngle(&mPos, &mSpawnPos);
            mAngle.y = mPrevAngle.y;
            PlayBank3SoundAtPosition(SND_BIG_LANDING, &mCamSpacePos);
            ChiefChilly_ChangeState((C *)(this), (PMF *)&sFirstWaypointHopState);
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterKnockedOffEdge() {
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWalkAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mBlendAnmModel.speed = FX32_CONST(4);
    mHorzSpeed = FX32_CONST(20);
    mSpeed.y = FX32_CONST(30);
    mAngle.x = 0;
    mVertAccel = -FX32_CONST(3);
    mStateScratch = 0;
    return 1;
}

int daKing_Donketu_c::UpdateHitReaction() {
    int a = mHorzSpeed;
    if (a < 0)
        a = -a;
    if (a > KING_DONKETU_SLIDE_SPEED) {
        int i = 0;
        do {
            Particle::RunningSlidingDustAt(mFootPos[i].x, mFootPos[i].y, mFootPos[i].z);
            i++;
        } while (i < KING_DONKETU_NUM_FOOT_POS);
    }
    if (mNoGroundAhead == 1) {
        mHitsRemaining -= 1;
        if (mHitsRemaining != 0)
            ChiefChilly_ChangeState((C *)(this), (PMF *)&sKnockedOffEdgeState);
        else
            ChiefChilly_ChangeState((C *)(this), (PMF *)&sEdgeWobbleState);
        return 1;
    }
    ApproachLinear(mHorzSpeed, 0, FX32_ONE);
    if (mBlendAnmModel.Finished()) {
        int b = mHorzSpeed;
        if (b < 0)
            b = -b;
        if (b < KING_DONKETU_SLIDE_SPEED) {
            mHorzSpeed = 0;
            mPrevAngle.y = mAngle.y;
            ChiefChilly_ChangeState((C *)(this), (PMF *)&sKingDonketuChaseState);
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterHitReaction() {
    int fix;
    unsigned short t;
    short ang;

    fix = FX32_ONE;
    t = 0;
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuDamageAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_PLAY_ONCE,
                           fix, t);
    mBlendAnmModel.speed = fix;
    ang = HorzAngleToCPlayer();
    mPrevAngle.y = ang;
    mPrevAngle.y += DEG(180);
    return 1;
}

int daKing_Donketu_c::UpdateTurnToSpawn() {
    ApproachLinear(mPrevAngle.y, mTargetAngle, DEG(7.03125));
    if (AngleDiff(mTargetAngle, mAngle.y) < DEG(1.40625)) {
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sKingDonketuChaseState);
        mStateTimer = KING_DONKETU_UPDATE_TURN_TO_SPAWN_STATE_TIMER_FRAMES;
    }
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    return 1;
}

int daKing_Donketu_c::EnterTurnToSpawn() {
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWalkAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mBlendAnmModel.speed = FX32_CONST(2);
    mTargetAngle = Vec3_HorzAngle(&mPos, &mSpawnPos);
    mStateScratch = 0;
    mPrevAngle.y = mAngle.y;
    return 1;
}

static inline int IsNoControl(daPly_c *player) {
    return player->mIsNoControl != 0;
}

int daKing_Donketu_c::UpdateChase() {
    if (mNoGroundAhead == 1) {
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sTurnToSpawnState);
        return 1;
    }

    switch (mPhase) {
    case CHASE_PHASE_WALK:
        if (mStateTimer == 0) {
            mTargetAngle = HorzAngleToCPlayer();
            mStateScratch = 0;
            if (AngleDiff(mPrevAngle.y, mTargetAngle) <= DEG(45)) {
                mStateTimer = KING_DONKETU_TURN_WAIT_FRAMES;
                break;
            } else {
                mStateTimer = 0;
                mStateParam = FX32_CONST(1);
                (mPhase)++;
                PlayBank3SoundAtPosition(SND_CHASE_BRAKE, &mCamSpacePos);
                break;
            }
        } else {
            ApproachLinear(mHorzSpeed, FX32_CONST(30), FX32_CONST(3));
            if (mStateScratch == 0) {
                if (DistToCPlayer() < FX32_CONST(500)) {
                    mStateScratch = 1;
                    if ((((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x18) & KING_DONKETU_CHASE_PAUSE_RAND_MASK) ==
                        0) {
                        mPhase = CHASE_PHASE_PAUSE;
                        mHorzSpeed = 0;
                        mStateTimer = KING_DONKETU_CHASE_PAUSE_FRAMES;
                    }
                }
            }
            ApproachLinear(mPrevAngle.y, mTargetAngle, KING_DONKETU_CHASE_TURN_STEP);
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;
            break;
        }

    case CHASE_PHASE_PAUSE:
        if (mStateTimer == 0) {
            mStateParam = FX32_CONST(1);
            mPhase = CHASE_PHASE_BRAKE;
        }
        break;

    case CHASE_PHASE_BRAKE:
    case CHASE_PHASE_BRAKE_AFTER_HIT: {
        int d;
        int i;
        mStateScratch = 0;
        d = mHorzSpeed;
        if (d < 0)
            d = -d;
        if (d > KING_DONKETU_SLIDE_SPEED) {
            i = 0;
            do {
                Particle::RunningSlidingDustAt(mFootPos[i].x, mFootPos[i].y, mFootPos[i].z);
                i++;
            } while (i < KING_DONKETU_NUM_FOOT_POS);
        }
        ApproachLinear(mHorzSpeed, 0, mStateParam);
        if (mPhase == CHASE_PHASE_BRAKE) {
            mTargetAngle = HorzAngleToCPlayer();
            ApproachLinear(mAngle.y, mTargetAngle, DEG(7.03125));
        }
        d = mHorzSpeed;
        if (d < 0)
            d = -d;
        if (d >= KING_DONKETU_SLIDE_SPEED)
            break;
        if (mStateTimer != 0)
            break;
        if (mPhase == CHASE_PHASE_BRAKE_AFTER_HIT) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                if (p->GetHurtState() == HURT_KIND_AIR || p->GetHurtState() == HURT_KIND_AIR_FROM_BEHIND || IsNoControl(p) == 1)
                    mTargetAngle = Vec3_HorzAngle(&mPos, &mSpawnPos);
                else
                    mTargetAngle = HorzAngleToCPlayer();
            }
        }
        mHorzSpeed = 0;
        mPrevAngle.y = mAngle.y;
        mStateTimer = KING_DONKETU_TURN_WAIT_FRAMES;
        mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWalkAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE,
                               0);
        mBlendAnmModel.speed = FX32_CONST(2);
        mStateScratch = 0;
        mPhase = CHASE_PHASE_WALK;
        break;
    }
    }

    if (mPhase == CHASE_PHASE_WALK) {
        if (mBlendAnmModel.WillHitFrame(KING_DONKETU_STEP_FRAME_A) != 0 || mBlendAnmModel.WillHitFrame(KING_DONKETU_STEP_FRAME_B) != 0) {
            SpawnLandingEffects(FX32_CONST(1000));
            PlayBank3SoundAtPosition(SND_CHASE_STEP, &mCamSpacePos);
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterChase() {
    mStateTimer = 0;
    mPhase = CHASE_PHASE_WALK;
    mStateParam = FX32_CONST(2);
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWalkAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    mBlendAnmModel.speed = FX32_CONST(2);
    return 1;
}

int daKing_Donketu_c::UpdateIntroTalkEnd() {
    struct Vector3 la;
    struct Vector3 ps;
    dCamera_c *cam;
    daPly_c *player;

    cam = gCamera;
    player = mTalkPlayer;
    cam->SetFlag_3();

    la.x = mPos.x;
    la.y = mPos.y;
    la.z = mPos.z;
    ps.x = mPos.x;
    ps.y = mPos.y;
    ps.z = mPos.z;
    la.y = la.y + FX32_CONST(112);
    la.z = la.z - FX32_CONST(672);
    ps.x = ps.x - FX32_CONST(768);
    ps.y = ps.y + FX32_CONST(32);
    ps.z = ps.z - FX32_CONST(1484);

    cam->SetLookAt(la);
    cam->SetPos(ps);

    if (player->GetTalkState() == PLAYER_TALK_NONE) {
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
        Sound_SetRange7();
        ChiefChilly_ChangeState((C *)(this), (PMF *)&sKingDonketuChaseState);
    }
    return 1;
}

int daKing_Donketu_c::EnterIntroTalkEnd() {
    mPhase = 0;
    return 1;
}

int daKing_Donketu_c::UpdateIntroTalk() {
    struct Vector3 vplayer;
    struct Vector3 vmsg;
    struct Vector3 la;
    struct Vector3 ps;
    daPly_c *player;
    dCamera_c *cam;
    int msg;
    daPly_c *p;

    player = ClosestPlayer();
    if (player == 0) return 1;

    {
        const s32 *pv = &player->mPos.x;
        vplayer.x = pv[0];
        vplayer.y = pv[1];
        vplayer.z = pv[2];
    }
    cam = gCamera;
    vmsg.x = mPos.x;
    vmsg.y = mPos.y;
    vmsg.z = mPos.z;

    cam->SetFlag_3();

    la.x = mPos.x;
    la.y = mPos.y;
    la.z = mPos.z;
    ps.x = mPos.x;
    ps.y = mPos.y;
    ps.z = mPos.z;
    la.y = la.y + FX32_CONST(112);
    la.z = la.z - FX32_CONST(672);
    ps.x = ps.x - FX32_CONST(768);
    ps.y = ps.y + FX32_CONST(32);
    ps.z = ps.z - FX32_CONST(1484);

    cam->SetLookAt(la);
    cam->SetPos(ps);

    vmsg.y = vmsg.y + FX32_CONST(100);
    ApproachLinear(mPrevAngle.y, Vec3_HorzAngle(&mPos, &vplayer), DEG(11.25));

    mTalkPlayer = player;
    p = mTalkPlayer;
    msg = (short)(p->param1 + KING_DONKETU_MSG_UPDATE_INTRO_TALK_BASE);
    if (p->StartTalk(*this, 1)) {
        if (mPhase == 0) {
            Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSSINTRO);
            mPhase = 0;
        }

        if (mTalkPlayer->ShowMessage(*this, msg, &vmsg, 0, KING_DONKETU_TALK_CAMERA_FLAG_3)) {
            PlayBank3SoundAtPosition(SND_TALK_DONE, &mCamSpacePos);
            ChiefChilly_ChangeState((C *)(this), (PMF *)&sIntroTalkEndState);
        }
    }
    return 1;
}

int daKing_Donketu_c::EnterIntroTalk() {
    mPhase = 0;
    mBlendAnmModel.SetAnim(*(BCA_File *)gKingIceDonketuWaitAnimationFile.filePtr, KING_DONKETU_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int ChiefChilly_ChangeState(C *c, PMF *p) {
    c->pp = p;
    PMF *q = c->pp;
    if (*q == 0)
        return 1;
    return (c->**q)();
}

void daKing_Donketu_c::UpdateModelAndShadow() {
    int sh;
    Vector3 v;
    Vector3 out;
    void* m;
    Matrix4x3 *saved;
    int i;
    Vector3 *p;

    Vec3_Asr(&v, &mPos, KING_DONKETU_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);

    p = mFootPos;
    mBlendAnmModel.mat4x3 = gScratchMtx;
    saved = &mBlendAnmModel.mat4x3;
    sh = KING_DONKETU_POS_SHIFT;
    i = 0;
    for (; i < KING_DONKETU_NUM_FOOT_POS; i++) {
        gScratchMtx = *saved;
        MTX_Concat43(&mBlendAnmModel.data.transforms[i + KING_DONKETU_FOOT_JOINT], &gScratchMtx, &gScratchMtx);
        p->x = gScratchMtx.t.x;
        p->y = gScratchMtx.t.y;
        p->z = gScratchMtx.t.z;
        Vec3_Lsl(&out, p, sh);
        mFootPos[i].x = out.x;
        mFootPos[i].y = out.y;
        mFootPos[i].z = out.z;
        p++;
    }

    m = mState;
    if (m == &sDefeatCutscene1State)
        return;
    if (m == &sDefeatCutscene2State)
        return;
    if (m == &sDefeatCutscene3State)
        return;
    if (m == &sDefeatFallState)
        return;
    if (m == &sDefeatState)
        return;

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(10)) >> 3, mPos.z >> 3);
    mShadowMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(300), FX32_CONST(1000), KING_DONKETU_SHADOW_ALPHA);
}

int daKing_Donketu_c::CleanupResources() {
    UnloadKeyModels(KING_DONKETU_NUM_KEY_MODELS);
    gKingIceDonketuDeadAnimationFile.Release();
    gKingIceDonketuHitAnimationFile.Release();
    gKingIceDonketuWalkAnimationFile.Release();
    gKingIceDonketuDamageAnimationFile.Release();
    gKingIceDonketuJumpEdAnimationFile.Release();
    gKingIceDonketuJumpStAnimationFile.Release();
    gKingIceDonketuWaitAnimationFile.Release();
    gScaleUpKinokoModelFile.Release();
    gKingIceDonketuModelModelFile.Release();
    return 1;
}

void daKing_Donketu_c::OnPendingDestroy()
{
}

int daKing_Donketu_c::Render()
{
    mBlendAnmModel.Render(&mScale);
    return 1;
}

#pragma push
#pragma opt_propagation off

int daKing_Donketu_c::Behavior()
{
    Vector3 bonePos;
    Vector3 start;
    Vector3 end;
    Vector3 dir;
    Vector3 ray;
    Vector3 shifted;
    Vector3 dustPos;
    Vector3 offset;
    short pitch;

    gCamera->mFramedActor = this;
    DecIfAbove0_Short(&mStateTimer);

    State *state = (State *)mState;
    if (state->update != 0)
        (this->*state->update)();

    if (mState != &sFirstWaypointHopState && mState != &sWaypointHopState &&
        mState != &sLeapToSpawnState) {
        UpdatePos(&mdCcAcPos_c);
    } else {
        int vertSpeed = mSpeed.y + mVertAccel;
        int clamped = mTerminalVelocity;
        int keep = mSpeed.z;
        if (vertSpeed >= clamped)
            clamped = vertSpeed;
        mSpeed.y = clamped;
        mSpeed.z = keep;
        UpdatePosWithOnlySpeed(&mdCcAcPos_c);
    }

    if ((mState == &sKingDonketuIntroTalkState || mState == &sIntroTalkEndState) &&
        mBlendAnmModel.WillHitFrame(KING_DONKETU_INTRO_STOMP_FRAME) != 0) {
        gScratchMtx = mBlendAnmModel.mat4x3;
        MTX_Concat43(&mBlendAnmModel.data.transforms[2], &gScratchMtx, &gScratchMtx);
        bonePos.x = gScratchMtx.t.x;
        bonePos.y = gScratchMtx.t.y;
        bonePos.z = gScratchMtx.t.z;
        Vec3_Lsl(&shifted, &bonePos, KING_DONKETU_POS_SHIFT);
        bonePos = shifted;
        PlayBank3SoundAtPosition(SND_ANIM_FRAME_STOMP, &mCamSpacePos);
        dustPos = bonePos;
        HugeLandingDustAt(dustPos, 1);
    }

    if (mState != &sKnockedOffEdgeState && mState != &sEdgeWobbleState &&
        mState != &sDefeatFallState && mState != &sFirstWaypointHopState &&
        mState != &sWaypointHopState && mState != &sLeapToSpawnState &&
        mState != &sJumpEndState) {
        dBgCh_Lin line;
        start.x = 0;
        start.y = 0;
        start.z = 0;
        end.x = 0;
        end.y = 0;
        end.z = 0;
        dir.x = 0;
        dir.y = 0;
        dir.z = 0;
        ray.x = 0;
        ray.y = 0;
        ray.z = 0;
        start = mPos;
        pitch = DEG(45);
        start.y += FX32_CONST(120);
        if (mHitsRemaining > 1)
            dir.z = FX32_CONST(600);
        else
            dir.z = FX32_CONST(300);
        Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, pitch);
        MTX_MultVec43(&dir, &gScratchMtx, &ray);
        end = start;
        end.x += ray.x;
        end.y += ray.y;
        end.z += ray.z;
        line.SetObjAndLine(start, end, this);
        if (!line.DetectClsn()) {
            if (mHorzSpeed > FX32_CONST(10))
                mNoGroundAhead = 1;
            mGroundMissPos.x = mPos.x;
            mGroundMissPos.y = mPos.y;
            mGroundMissPos.z = mPos.z;
            if (mState != &sHitReactionState) {
                mPos.x = mPrevPos.x;
                mPos.y = mPrevPos.y;
                mPos.z = mPrevPos.z;
                mHorzSpeed = 0;
            }
        } else {
            mNoGroundAhead = 0;
        }
    }

    UpdateWMClsn(mWithMeshClsn, 0);

    offset.x = sKingDonketuCylinderOffset.x;
    offset.y = sKingDonketuCylinderOffset.y;
    offset.z = sKingDonketuCylinderOffset.z;
    mdCcAcPos_c.SetPosRelativeToActor(offset);

    if (mState == &sKingDonketuChaseState || mState == &sTurnToSpawnState)
        HandleHit();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    UpdateModelAndShadow();
    mBlendAnmModel.Advance();
    return 1;
}

extern void LoadKeyModels(int idx);

#pragma pop

int daKing_Donketu_c::InitResources()
{
    struct BMD_File* f;
    Vector3 v;
    int i;
    LoadKeyModels(KING_DONKETU_NUM_KEY_MODELS);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuDeadAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuHitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuWalkAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuDamageAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuJumpEdAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuJumpStAnimationFile);
    dExtFrameCtrl_c::LoadFile(gKingIceDonketuWaitAnimationFile);
    dExtSimpleModel_c::LoadFile(gScaleUpKinokoModelFile);
    f = dExtSimpleModel_c::LoadFile(gKingIceDonketuModelModelFile);
    mBlendAnmModel.SetFile(f, 1, -1);
    mShadowModel.InitCylinder();
    mVertAccel = -FX32_CONST(3);
    mTerminalVelocity = -FX32_CONST(60);
    v.x = sKingDonketuCylinderOffset.x;
    v.y = sKingDonketuCylinderOffset.y;
    v.z = sKingDonketuCylinderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(164), FX32_CONST(484), DCC_ENEMY, KING_DONKETU_VULN_FLAGS);
    mBlendAnmModel.speed = FX32_CONST(2);
    mWithMeshClsn.Init(this, FX32_CONST(150), FX32_CONST(148), 0, 0);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    for (i = 0; i < KING_DONKETU_NUM_WAYPOINTS; i++) {
        mWaypointsA[i].x = mPos.x;
        mWaypointsA[i].y = mPos.y;
        mWaypointsA[i].z = mPos.z;
        mWaypointsB[i].x = mPos.x;
        mWaypointsB[i].y = mPos.y;
        mWaypointsB[i].z = mPos.z;
    }
    mLandedWaypoint = KING_DONKETU_LANDED_WAYPOINT;
    mPrevAngle.y = HorzAngleToCPlayer();
    mAngle.y = mPrevAngle.y;
    mTargetAngle = mAngle.y;
    mStepBoneIdx = KING_DONKETU_FOOT_JOINT;
    mHitsRemaining = KING_DONKETU_HITS_PHASE_A;
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    ChiefChilly_ChangeState((C *)this, (PMF *)&sKingDonketuIntroTalkState);
    return 1;
}

s32 daKing_Donketu_c::OnAimedAtWithEgg()
{
    return FX32_CONST(100);
}

daKing_Donketu_c *daKing_Donketu_c_classInit() {
    return new daKing_Donketu_c;
}

ModelFile gKingIceDonketuModelModelFile(ASSET_KING_ICE_DONKETU_MODEL_BMD);
AnimFile gKingIceDonketuDeadAnimationFile(ASSET_KING_ICE_DONKETU_DEAD_BCA);
AnimFile gKingIceDonketuHitAnimationFile(ASSET_KING_ICE_DONKETU_HIT_BCA);
AnimFile gKingIceDonketuWalkAnimationFile(ASSET_KING_ICE_DONKETU_WALK_BCA);
AnimFile gKingIceDonketuDamageAnimationFile(ASSET_KING_ICE_DONKETU_DAMAGE_BCA);
AnimFile gKingIceDonketuJumpEdAnimationFile(ASSET_KING_ICE_DONKETU_JUMP_ED_BCA);
AnimFile gKingIceDonketuJumpStAnimationFile(ASSET_KING_ICE_DONKETU_JUMP_ST_BCA);
AnimFile gKingIceDonketuWaitAnimationFile(ASSET_KING_ICE_DONKETU_WAIT_BCA);

CylinderOffset sKingDonketuCylinderOffset = {0, -0x60000, 0};

daKing_Donketu_c::State sKingDonketuIntroTalkState = {&daKing_Donketu_c::EnterIntroTalk,
                                               &daKing_Donketu_c::UpdateIntroTalk};
daKing_Donketu_c::State sIntroTalkEndState = {&daKing_Donketu_c::EnterIntroTalkEnd,
                                               &daKing_Donketu_c::UpdateIntroTalkEnd};
daKing_Donketu_c::State sKingDonketuChaseState = {&daKing_Donketu_c::EnterChase,
                                               &daKing_Donketu_c::UpdateChase};
daKing_Donketu_c::State sTurnToSpawnState = {&daKing_Donketu_c::EnterTurnToSpawn,
                                               &daKing_Donketu_c::UpdateTurnToSpawn};
daKing_Donketu_c::State sHitReactionState = {&daKing_Donketu_c::EnterHitReaction,
                                               &daKing_Donketu_c::UpdateHitReaction};
daKing_Donketu_c::State sKnockedOffEdgeState = {&daKing_Donketu_c::EnterKnockedOffEdge,
                                               &daKing_Donketu_c::UpdateKnockedOffEdge};
daKing_Donketu_c::State sEdgeWobbleState = {&daKing_Donketu_c::EnterEdgeWobble,
                                               &daKing_Donketu_c::UpdateEdgeWobble};
daKing_Donketu_c::State sDefeatFallState = {&daKing_Donketu_c::EnterDefeatFall,
                                               &daKing_Donketu_c::UpdateDefeatFall};
daKing_Donketu_c::State sFirstWaypointHopState = {&daKing_Donketu_c::EnterFirstWaypointHop,
                                               &daKing_Donketu_c::UpdateFirstWaypointHop};
daKing_Donketu_c::State sWaypointHopState = {&daKing_Donketu_c::EnterWaypointHop,
                                               &daKing_Donketu_c::UpdateWaypointHop};
daKing_Donketu_c::State sLeapToSpawnState = {&daKing_Donketu_c::EnterLeapToSpawn,
                                               &daKing_Donketu_c::UpdateLeapToSpawn};
daKing_Donketu_c::State sJumpEndState = {&daKing_Donketu_c::EnterJumpEnd,
                                               &daKing_Donketu_c::UpdateJumpEnd};
daKing_Donketu_c::State sDefeatCutscene1State = {(int(daKing_Donketu_c::*)()) &
                                                   daKing_Donketu_c::EnterDefeatCutscene1,
                                               &daKing_Donketu_c::UpdateDefeatCutscene1};
daKing_Donketu_c::State sDefeatCutscene2State = {&daKing_Donketu_c::EnterDefeatCutscene2,
                                               &daKing_Donketu_c::UpdateDefeatCutscene2};
daKing_Donketu_c::State sDefeatCutscene3State = {&daKing_Donketu_c::EnterDefeatCutscene3,
                                               &daKing_Donketu_c::UpdateDefeatCutscene3};
daKing_Donketu_c::State sDefeatState = {&daKing_Donketu_c::EnterDefeat,
                                               &daKing_Donketu_c::UpdateDefeat};
