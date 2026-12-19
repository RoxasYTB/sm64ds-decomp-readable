//cpp
/**
 * Endless BGM / fog controller (registry profile MUGEN_BGM).
 *
 * param1 == 1 steers gMusicTrackModeOverride from the rotated offset; otherwise it
 * drives Fog depth/color from the rotated offset, star count and
 * gSaveBlock.file.mCharacter, then keeps Sound sub 0x2e playing while
 * IsKuppaMsgBgmOver gates mHorzSpeed.
 *
 * This TU owns text only: ov002 delinks no .data here, so the _ZTV / _ZTI /
 * _ZTS group the class names is compiler-only output, compared against the
 * cartridge's own copies.
 *
 * GetActiveFog is this TU's fog accessor: dScStage_c::RenderFog asks it
 * for the stored Fog instance, which it returns only while the stored area
 * is the current one.
 *
 * Notes:
 * - sEndlessStairsFogAreaId, sEndlessStairsFogAngle and sEndlessStairsFog are
 *   this TU's stored area, angle and Fog instance; gLocalPlayerId, gPlayers, gZeroVector3, gSaveBlock,
 *   gCamera, gMusicTrackModeOverride and gCurrentAreaId are arm9 scene state this TU does
 *   not own.
 * - g_profile_MUGEN_BGM is the 0x1c actor descriptor for this class.
 */

#include "daMugenBGM_c.h"
#include "SpawnInfo.h"
#include "types.h"
#include "Fog.h"
#include "decl_common.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "SaveBlock.h"
#include "dCamera_c.h"
#include "daPly_c.h"
#include "daDoor_c.h"
#include "math/CalcLib.h"
#include "sound_data.h"

#define MUGEN_BGM_PARAM1_MASK 15 /* param1's low nibble: 1 = the track-switch trigger, otherwise the fog and music zone */
#define MUGEN_BGM_TRACK_MODE_BEHIND 2 /* gMusicTrackModeOverride while the player is on the negative-z side of the trigger */
#define MUGEN_BGM_FOG_FAR 0xffff /* fog depth (and colour mask) when the stairs are not hiding anything */
#define MUGEN_BGM_STARS_TO_ESCAPE 80 /* stars Mario needs for the stairs to let him through; below it (or other characters) the fog closes in */
#define MUGEN_BGM_FOG_SCALE 0x40 /* the largest value of the camera-angle term d >> 8 (d is capped at 4.0); it is taken from this to scale the fog depth */
#define MUGEN_BGM_FOG_NEAR_MIN 0x700 /* the fog depth never gets closer than this */
#define MUGEN_BGM_FADE_RATE 0x1451 /* Sound::PlaySub's fx32 argument (about 1.27) for NCS_BGM_MUGEN */

extern signed char sEndlessStairsFogAreaId;
extern signed char gCurrentAreaId;
extern Fog *sEndlessStairsFog;
extern u8 gLocalPlayerId;
extern daPly_c *gPlayers[];
extern Vector3 gZeroVector3;
extern dCamera_c *gCamera;

u8 NumStars(void);
/* -------------------------------------------------------------------------- */
/* Factory: `return new` inherits fBase_c::operator new. */
/* -------------------------------------------------------------------------- */
daMugenBGM_c *daMugenBGM_c_classInit(void) {
    return new daMugenBGM_c;
}

extern "C" SpawnInfo<daMugenBGM_c> g_profile_MUGEN_BGM = {
    daMugenBGM_c_classInit,
    0x015f, /* behavior priority */
    0x015f, /* render priority */
    0,
    0,
    0,
    0,
    0,
};

/* -------------------------------------------------------------------------- */
int daMugenBGM_c::InitResources() {
    Fog *p;
    /* The param1 mask reads through a const view of `this`: `param1 &= 0xf`
       makes mwcc CSE the +8 field address into r1 (add r1,r4,#8 / ldr r0,[r1] /
       str r0,[r1]) and the function grows a word; the cartridge re-issues
       ldr/str [r4,#8]. Same lever as dScMgPachinko2_c::StartRound. */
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

/* -------------------------------------------------------------------------- */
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

/* -------------------------------------------------------------------------- */
int daMugenBGM_c::Render() {
    return 1;
}

/* -------------------------------------------------------------------------- */
void daMugenBGM_c::OnPendingDestroy() {}

/* -------------------------------------------------------------------------- */
int daMugenBGM_c::CleanupResources() {
    return 1;
}

/* -------------------------------------------------------------------------- */
Fog *daMugenBGM_c::GetActiveFog() {
    if (sEndlessStairsFogAreaId == gCurrentAreaId)
        return sEndlessStairsFog;
    return 0;
}

/* -------------------------------------------------------------------------- */
/* Both destructors come from the inline `~daMugenBGM_c() {}` in
 * include/daMugenBGM_c.h; the `new daMugenBGM_c` in the factory instantiates
 * them. An out-of-line definition here emits D0 before D1 (the cartridge has
 * D1 at daMugenBGM_c, D0 at daMugenBGM_c) plus a D2 the cartridge never had. */
