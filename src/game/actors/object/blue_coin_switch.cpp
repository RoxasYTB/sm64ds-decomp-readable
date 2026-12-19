enum d_a_obj_bc_switch_AssetId {
    ASSET_B_COIN_SWITCH_BMD = 0x043c,
    ASSET_B_COIN_SWITCH_KCL = 0x043d
};

#include "game/actors/object/blue_coin_switch.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_decls.h"
#include "game/stage/stage_events.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_BC_SWITCH_INIT_RESOURCES_COIN_TIMER_SEED_FRAMES 250

#define OBJ_BC_SWITCH_EVENT_BIT_PARAM_MASK 15
#define OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_SHIFT 8
#define OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_MASK 0xff
#define OBJ_BC_SWITCH_SEED_UNSET 0xff
#define OBJ_BC_SWITCH_SEED_UNIT_FRAMES 10
#define OBJ_BC_SWITCH_FAST_TICK_FRAMES 45
#define OBJ_BC_SWITCH_MUSIC_FADE_RESTORE 0x64cc
#define OBJ_BC_SWITCH_MUSIC_FADE_DUCK 0xc999

#define OBJ_BC_SWITCH_CLSN_SCALE 0x199

enum d_a_obj_bc_switch_ActorId {
    ACTOR_PLAYER = 191,
    ACTOR_BLUE_COIN = 290,
};

extern ClsnFile daObjBC_Switch_c_ClsnFile;
extern ModelFile daObjBC_Switch_c_ModelFile;
extern CLPS_Block gBcSwitchClps;

extern u8 IsAreaShowing(s32 idx);

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

daObjBC_Switch_c *daObjBC_Switch_c_classInit(void) {
    return new daObjBC_Switch_c();
}

extern "C" SpawnInfo<daObjBC_Switch_c> g_profile_BC_SWITCH = {
    daObjBC_Switch_c_classInit,
    0x000a,
    0x014b,
    0x00000002,
    0x000c8000,
    0x000c8000,
    0x01000000,
    0x01000000,
};

void daObjBC_Switch_c::StoodOnCallback(dBgW *collider, dActor_c *self, dActor_c *other) {
    ((daObjBC_Switch_c *)self)->OnStoodOn(other);
}

void daObjBC_Switch_c::OnStoodOn(dActor_c *other) {
    if (!IsPlayerActor(other))
        return;
    if (((daPly_c *)other)->IsGroundPounding() != 0)
        mPressed = 1;
}

int daObjBC_Switch_c::InitResources() {
    void *bmd;
    void *kcl;

    bmd = dExtSimpleModel_c::LoadFile(daObjBC_Switch_c_ModelFile);
    mModel.SetFile((BMD_File *)bmd, 1, -1);

    mEventBit = param1 & OBJ_BC_SWITCH_EVENT_BIT_PARAM_MASK;
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    kcl = dBgW_Kc::LoadFile(daObjBC_Switch_c_ClsnFile);
    mMeshCollider.SetFile((KCL_File *)kcl, mClsnMat, OBJ_BC_SWITCH_CLSN_SCALE, mAngle.y, gBcSwitchClps);

    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);

    mPressed = 0;

    mStopPosY = mPos.y - FX32_CONST(100);
    mCoinTimerSeed = (param1 >> OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_SHIFT) & OBJ_BC_SWITCH_COIN_TIMER_SEED_PARAM_MASK;
    mHomeAreaId = mAreaId;

    if (mCoinTimerSeed == OBJ_BC_SWITCH_SEED_UNSET || mCoinTimerSeed == 0) {
        mCoinTimerSeed = OBJ_BC_SWITCH_INIT_RESOURCES_COIN_TIMER_SEED_FRAMES;
    } else {
        mCoinTimerSeed *= OBJ_BC_SWITCH_SEED_UNIT_FRAMES;
    }
    return 1;
}

s32 daObjBC_Switch_c::Behavior() {
    u16 t;

    if (mPressed == 1) {
        mAreaId = -1;
        if (IsAreaShowing(mHomeAreaId) == 0)
            Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(63));
    }
    if (mPressed == 1) {
        if (mPos.y > mStopPosY) {
            mPos.y = mPos.y - FX32_CONST(20);
            if (mPos.y <= mStopPosY) {
                mPos.y = mStopPosY;
                Event::SetBit(mEventBit);
                mCoinTimer = mCoinTimerSeed;
                mMeshCollider.Disable();
                PoofDust();
            }
        }
        if (mCoinTimer != 0) {
            if (DecIfAbove0_Short(&mCoinTimer) == 0) {
                mCoinTimer = 1;
                if (Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, OBJ_BC_SWITCH_MUSIC_FADE_RESTORE) != 0)
                    KillAndTrackInDeathTable();
            } else {
                t = mCoinTimer;
                if (t == OBJ_BC_SWITCH_FAST_TICK_FRAMES)
                    mTickSound = 0;
                else if (t < OBJ_BC_SWITCH_FAST_TICK_FRAMES)
                    mTickSound = PlayBank2IfNotActive(mTickSound, NCS_SE_SYS_TIMER_FAST, 0);
                else
                    mTickSound = PlayBank2IfNotActive(mTickSound, NCS_SE_SYS_TIMER_SLOW, 0);
                Sound::ChangeMusicVolume(SOUND_VOLUME_HALF, OBJ_BC_SWITCH_MUSIC_FADE_DUCK);
                if (dActor_c::FindWithActorID(ACTOR_BLUE_COIN, 0) == 0)
                    mCoinTimer = 1;
            }
        }
    }
    UpdateModelPosAndRotY();
    if (IsClsnInRange(FX32_CONST(500), 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

int daObjBC_Switch_c::Render() {
    if (mPos.y > mStopPosY)
        mModel.Render(0);
    return 1;
}

int daObjBC_Switch_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    daObjBC_Switch_c_ModelFile.Release();
    daObjBC_Switch_c_ClsnFile.Release();
    return 1;
}

ModelFile daObjBC_Switch_c_ModelFile(ASSET_B_COIN_SWITCH_BMD);
ClsnFile daObjBC_Switch_c_ClsnFile(ASSET_B_COIN_SWITCH_KCL);

int gWaterfallSoundsDisabled[4];
