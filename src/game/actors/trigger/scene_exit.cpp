#include "game/game_common.h"
#include "game/actors/trigger/scene_exit.h"
#include "game/scene/scene_base.h"
#include "engine/display/fader_color.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/actor/spawn_params.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define ACTOR_DOKAN 298

extern "C" {
void StartExitFaderWipe(int);
}
void LoadLevel(int levelID, u32 entranceID, int starID, u32 arg3, s8 returnState);
int IsStarCollectedInLevel(signed char levelID, int starID);

extern u8 gLevelEntryBand;
extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
extern signed char gNextSublevel;
extern signed char gCurrentSublevel;
extern unsigned char gCurrentStarId;
extern dCamera_c *gCamera;
extern dFdColor_c gSceneColorFader;

daChScene_c *daChScene_c_classInit() {
    return new daChScene_c();
}

extern "C" SpawnInfo<daChScene_c> g_profile_CH_SCENE = {
    daChScene_c_classInit,
    0x015d,
    0x015d,
    0,
    0,
    0,
    0,
    0,
};

s32 daChScene_c::InitResources() {
    if (gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE && gCurrentStarId != 1) {
        if (IsStarCollectedInLevel(SUBLEVEL_KAIZOKU_IRIE, 1) != 0)
            return 0;
    }

    if ((unsigned char)(param1 >> 24) == SUBLEVEL_WATER_LAND) {
        if (IsStarCollectedInLevel(SUBLEVEL_WATER_LAND, 1) != 0) {
            mPos.x += FX32_CONST(2050);
        }
    }

    if (gCurrentSublevel == SUBLEVEL_HORISOKO) {
        mScale.x = FX32_CONST(11200);
        mScale.y = FX32_CONST(12800);
    } else if (gCurrentSublevel == SUBLEVEL_RAINBOW_MARIO) {
        mScale.x = FX32_CONST(16000);
        mScale.y = FX32_CONST(16000);
    } else {
        mScale.x = (((param1 & 15) + 1) * FX32_CONST(100)) >> 1;
        mScale.y = (((param1 >> 4) & 15) + 1) * FX32_CONST(100);
    }

    if (mAngle.x == 0) {
        mScale.x += FX32_CONST(100);
        mScale.y += FX32_CONST(100);
        mPos.y -= FX32_CONST(50);
    }

    Matrix4x3_FromTranslation(&mInvMat, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&mInvMat, -mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&mInvMat, -mAngle.x);
    MTX_Inverse43(&mInvMat, &mInvMat);

    mPos.y += mScale.y >> 1;
    return 1;
}

s32 daChScene_c::Behavior() {
    Vector3 out1;
    Vector3 out2;
    daPly_c *player = gPlayers[gLocalPlayerId];
    if (mHorzSpeed != 0) {
        MTX_MultVec43(&player->mPos, &mInvMat, &out1);
        if (out1.z > mHorzSpeed || out1.z < -FX32_CONST(768)) {
            out1.z = mHorzSpeed;
            gScratchMtx = mInvMat;
            MTX_Inverse43(&gScratchMtx, &gScratchMtx);
            MTX_MultVec43(&out1, &gScratchMtx, &player->mPos);
        }
        mHorzSpeed -= FX32_CONST(32);
        if (mHorzSpeed < -FX32_CONST(768)) {
            mHorzSpeed = -FX32_CONST(768);
            if (gNextSublevel < 0) {
                LoadDestinationLevel();
                dScene_c::SetAndStopColorFader();
                gSceneColorFader.color = GX_RGB(31, 31, 31);
            }
        }
    } else {
        if (gNextSublevel < 0) {
            if (player->IsStateEnteringLevel() == 0) {
                MTX_MultVec43(&player->mPos, &mInvMat, &out2);
                {
                    int a = out2.x;
                    if (a < 0)
                        a = -a;
                    if (a <= mScale.x) {
                        if (out2.y >= 0 && out2.y <= mScale.y) {
                            if ((out2.z ^ mScale.z) < 0) {
                                dCamera_c *cam;
                                mAngle.z = 0;
                                if (out2.y > FX32_CONST(256)) {
                                    mAngle.z = 2;
                                } else if (out2.y > FX32_CONST(96)) {
                                    mAngle.z = 1;
                                }
                                cam = gCamera;
                                if (player->IsInNoControlKind(PLAYER_NOCTRL_ENTER_DOOR)) {
                                    LoadDestinationLevel();
                                    StartExitFaderWipe(6);
                                    cam->SetFlag_3();
                                } else {
                                    player->SetNoControlState(PLAYER_NOCTRL_WARP, -1, 0);
                                    if (mAngle.x != 0) {
                                        dActor_c *o;
                                        LoadDestinationLevel();
                                        StartExitFaderWipe(5);
                                        cam->SetFlag_3();
                                        o = dActor_c::FindWithActorID(ACTOR_DOKAN, 0);
                                        while (o != 0) {
                                            if (Vec3_Dist(&o->mPos, &mPos) < FX32_CONST(300))
                                                break;
                                            o = dActor_c::FindWithActorID(ACTOR_DOKAN, o);
                                        }
                                        if (o != 0) {
                                            Sound_PlayBank2_2D(NCS_SE_SYS_DOKAN_IN);
                                        } else if (gNextSublevel == SUBLEVEL_CAVE) {
                                            Sound_PlayBank2_2D(NCS_SE_SYS_DECIDE);
                                        } else {
                                            Sound_PlayBank2_2D(NCS_SE_SYS_PIPEWARP);
                                        }
                                    } else {
                                        int t = (signed char)(int)((param1 >> 24));
                                        if (t == SUBLEVEL_CLOCK_TOWER || t == SUBLEVEL_WATER_LAND) {
                                            LoadDestinationLevel();
                                            dScene_c::SetAndStopColorFader();
                                            gSceneColorFader.color = GX_RGB(31, 31, 31);
                                        }
                                        mHorzSpeed = out2.z;
                                        cam->LookAtExit(*this);
                                        Sound_PlayBank2_2D(NCS_SE_SYS_DECIDE);
                                    }
                                }
                            }
                        }
                    }
                }
                mScale.z = out2.z;
            }
        }
    }
    return 1;
}

s32 daChScene_c::Render() {
    return 1;
}

void daChScene_c::OnPendingDestroy() {}

s32 daChScene_c::CleanupResources() {
    return 1;
}

void daChScene_c::LoadDestinationLevel() {
    gLevelEntryBand = (u8)mAngle.z;
    {
        u32 v = param1;
        u32 hi = v >> 24;
        u32 mid = (v >> 8) & 0xff;
        if (mid == 0xff )
            mid = -1;
        LoadLevel((s8)hi, (u8)(v >> 16), -1, 0, (s8)mid);
    }
}
