#include "game/actors/trigger/endless_stairs_music.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "engine/render/distance_fog.h"
#include "game/game_decls.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "engine/save/save_section.h"
#include "game/camera/camera.h"
#include "game/player/player_actor.h"
#include "game/actors/object/door.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define MUGEN_BGM_PARAM1_MASK 15
#define MUGEN_BGM_TRACK_MODE_BEHIND 2
#define MUGEN_BGM_FOG_FAR 0xffff
#define MUGEN_BGM_STARS_TO_ESCAPE 80
#define MUGEN_BGM_FOG_SCALE 0x40
#define MUGEN_BGM_FOG_NEAR_MIN 0x700
#define MUGEN_BGM_FADE_RATE 0x1451

extern signed char sEndlessStairsFogAreaId;
extern signed char gCurrentAreaId;
extern Fog *sEndlessStairsFog;
extern u8 gLocalPlayerId;
extern daPly_c *gPlayers[];
extern Vector3 gZeroVector3;
extern dCamera_c *gCamera;

u8 NumStars(void);
daMugenBGM_c *daMugenBGM_c_classInit(void) {
    return new daMugenBGM_c;
}

extern "C" SpawnInfo<daMugenBGM_c> g_profile_MUGEN_BGM = {
    daMugenBGM_c_classInit,
    0x015f,
    0x015f,
    0,
    0,
    0,
    0,
    0,
};

int daMugenBGM_c::InitResources() {
    Fog *p;

    const daMugenBGM_c *ro = this;
    param1 = ro->param1 & MUGEN_BGM_PARAM1_MASK;
    if (param1 != 1) {
        sEndlessStairsFogAngle = mAngle.y;
        p = new Fog;
        sEndlessStairsFog = p;
        if (p != 0) {
            p->Init(0, FX32_CONST(0.4375), FX32_CONST(0.8125));
        }
        sEndlessStairsFogAreaId = mAreaId;
    }
    mAreaId = -1;
    mAngle.y = -mAngle.y;
    return 1;
}

int daMugenBGM_c::Behavior() {
    int vol;
    int flag;
    int depth;
    int color;
    Vector3 diff;
    Vector3 rotated;

    Vec3_Sub(&diff, &gPlayers[gLocalPlayerId]->mPos, &mPos);
    Vec3_RotateYAndTranslate(&rotated, &gZeroVector3, mAngle.y, &diff);

    if (param1 == 1) {
        int z = rotated.z;
        int x = rotated.x;
        int az = (z < 0) ? -z : z;
        if (x < 0)
            x = -x;
        if (x < FX32_CONST(800)) {
            int y = rotated.y;
            if (y > -FX32_CONST(300) && y < FX32_CONST(1500) && az > FX32_CONST(50) && az < FX32_CONST(200))
                gMusicTrackModeOverride = (z < 0) ? MUGEN_BGM_TRACK_MODE_BEHIND : -1;
        }
        return 1;
    }

    depth = MUGEN_BGM_FOG_FAR;
    vol = SOUND_VOLUME_MAX;
    color = depth;
    flag = 0;

    if (NumStars() < MUGEN_BGM_STARS_TO_ESCAPE || gSaveBlock.file.mCharacter != PLAYER_CHAR_MARIO) {
        int x = rotated.x;
        color = GX_RGB(0, 8, 3);
        if (x < 0)
            x = -x;
        if (x < FX32_CONST(512)) {
            int y = rotated.y;
            if (y > -FX32_CONST(50) && y < FX32_CONST(4096) && rotated.z < 0) {
                int d;
                vol = 0;
                flag = SOUND_VOLUME_MAX;
                d = AngleDiff(mAngle.y, gCamera->mAngleY) - DEG(45);
                if (d < 0)
                    d = 0;
                else if (d > FX32_CONST(4))
                    d = FX32_CONST(4);
                depth = FX_MUL(rotated.z, (MUGEN_BGM_FOG_SCALE - (d >> 8))) + MUGEN_BGM_FOG_FAR;
                if (depth < MUGEN_BGM_FOG_NEAR_MIN)
                    depth = MUGEN_BGM_FOG_NEAR_MIN;
            }
        }
    }

    {
        Fog *fog = sEndlessStairsFog;
        if (fog != 0)
            fog->Init(0, (u16)depth, color);
    }

    if (mHorzSpeed == 0) {
        if (daDoor_c::IsKuppaMsgBgmOver() == 0)
            return 1;
        mHorzSpeed = 1;
    }

    if (Sound::PlaySub(NCS_BGM_MUGEN, vol, flag, MUGEN_BGM_FADE_RATE, 0) != 0) {
        if (flag == 0)
            mHorzSpeed = 0;
    }
    return 1;
}

int daMugenBGM_c::Render() {
    return 1;
}

void daMugenBGM_c::OnPendingDestroy() {}

int daMugenBGM_c::CleanupResources() {
    return 1;
}

Fog *daMugenBGM_c::GetActiveFog() {
    if (sEndlessStairsFogAreaId == gCurrentAreaId)
        return sEndlessStairsFog;
    return 0;
}
