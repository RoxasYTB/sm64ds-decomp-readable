//cpp
/* The water bomb. Variant 0 is an invisible dropper that waits for a player
 * to pass beneath it and drops a variant-1 bomb ahead of them. A variant-1
 * bomb falls, squashes and hops toward the closest player, and bursts into
 * five variant-2 fragments on its third landing or when it hits a player.
 * Behavior runs one of three states out of a pointer-to-member table that
 * the module's static initializer fills:
 *
 *   0 StateDrop    dropper: wait for a player below, drop a bomb
 *   1 StateFall    falling
 *   2 StateBounce  squash, stretch and hop after a landing
 *
 * Land, Burst, StateDrop, StateFall and StateBounce are coined method
 * names; the ROM keeps no names for them. The state table reaches the three
 * state bodies only by address, through the .data words the static
 * initializer copies into it.
 * The destructor is inline and empty in the class header, so Behavior is the
 * key function and this TU emits _ZTV7daWbm_c, _ZTI7daWbm_c and _ZTS7daWbm_c
 * with the inherited bases' RTTI records. D1 and D0 are emitted from the
 * header, so there is no destructor text here to mark. The factory's
 * `new daWbm_c` synthesizes the constructor the ROM inlines into it.
 *
 * Function order is deliberately the reverse of the ROM's. mwccarm 2004/b56
 * emits one .text section per function in the REVERSE of source order, so
 * the highest-address ROM function, the factory, is written FIRST here. Do
 * not reorder.
 *
 * leftovers:
 * - The hit check and the placement helper are members but keep their
 *   func_ov098_* address names.
 * - The fragment angle table (sBurstFragmentAngles), defined here, keeps its
 *   address name; PlayBank3SoundAt, the sound call, is an unnamed arm9
 *   function.
 * - Sound ids, particle ids and timer lengths stay numeric.
 */

/* daWbm_c::mVariant (param1 & 0xf) and mState, the index into sWbmStates. */
#define WBM_VARIANT_DROPPER 0
#define WBM_VARIANT_BOMB 1
#define WBM_VARIANT_FRAGMENT 2
#define WBM_VARIANT_RISING 3
#define WBM_STATE_DROP 0
#define WBM_STATE_FALL 1
#define WBM_STATE_BOUNCE 2
#define WBM_VARIANT_MASK 0xf /* param1's low nibble */
#define WBM_POLYGON_ID 0x16 /* SetFile: the model's polygon ID */
#define WBM_DROP_HEIGHT FX32_CONST(1152) /* a dropped bomb appears this far above the player */
#define WBM_LEAD_UNITS_PER_SPEED 0x1c /* the drop is aimed ahead of the player by 28 units per unit of speed... */
#define WBM_LEAD_BASE 0x64 /* ...plus 100 units */
#define WBM_DROP_COOLDOWN_FRAMES 150 /* frames before the dropper drops again */
#define WBM_NUM_BOUNCES 3 /* the bomb bursts on the landing after this many bounces */
#define WBM_SQUASH_BURST FX32_CONST(0.0625) /* squash scale the final landing reaches before it bursts */
#define WBM_SQUASH_BOUNCE FX32_CONST(0.1875) /* squash scale of a landing that bounces */
#define WBM_SQUASH_DAMPING FX32_CONST(0.6875) /* mSquashSpeed factor per frame while squashing */
#define WBM_STRETCH_GROWTH FX32_CONST(1.25) /* ... and while stretching back */
#define WBM_BOUNCE_BASE_SPEED FX32_CONST(48) /* hop speed: this plus 2 units per bounce so far */
#define WBM_NUM_FRAGMENTS 5 /* fragments of a burst (entries of sBurstFragmentAngles) */
#define WBM_SHADOW_RADIUS 0xa0 /* shadow radius per unit of scale, in units */
#define WBM_SHADOW_ALPHA 6

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daWbm_c_AssetId {
    ASSET_WATER_BOMB_BMD = 0x042c
};

#include "common.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "daWbm_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "WbmCarryOffset.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"

typedef void (daWbm_c::*State)();

/* Actor ids are from symbols/actor_debug_names.tsv. */
enum { ACTOR_PLAYER = 191, ACTOR_BOMBHEI = 206, ACTOR_WATERBOMB = 208 };

/* Carry-offset rows the block actor reads. Vector3's ctor would move this
 * out of .rodata, so the row is a POD triple. Interior labels stay in symbols.txt. */
extern const WbmCarryOffset sWbmCarryOffsets[4] = {
    {0x00028000, 0x00000000, 0x0002d000},
    {0x00028000, 0x00000000, 0x00046000},
    {0x00030000, 0x00010000, 0x00000000},
    {0x00030000, 0x00000000, 0x0003c000},
};

extern "C" {
/* dExtSimpleModel_c files: the fragment's, which the other variants load too. */
extern ModelFile gAbukuModelFile;
/* The five fragments' launch angles. */
extern const u16 sBurstFragmentAngles[6] = {0x0000, 0x3000, 0x6000, 0x9000, 0xc000, 0x0000};
}

/* ------------------------------------------------------------------------
 * The model handle and the state table's three member pointers, in
 * static-initializer order: the initializer constructs the handle, registers
 * its destructor, then copies the pointers from .data. The cannon preloads
 * the same bomb model for the bombs it fires.
 * ------------------------------------------------------------------------ */
ModelFile gWaterBombModelFile(ASSET_WATER_BOMB_BMD);

/* The member pointers the initializer copies into the table. Each record is one
   eight-byte {fn, adj} pair. */
extern State sWbmStateDropPmf;
extern State sWbmStateFallPmf;
extern State sWbmStateBouncePmf;

State sWbmStates[3] = {
    sWbmStateDropPmf,
    sWbmStateFallPmf,
    sWbmStateBouncePmf,
};

int *daWbm_c_classInit(void) {
    return (int *)new daWbm_c;
}

int daWbm_c::InitResources()
{
    BMD_File *bmd;

    mVariant = param1 & WBM_VARIANT_MASK;

    if (mVariant == WBM_VARIANT_FRAGMENT)
    {
        bmd = dExtSimpleModel_c::LoadFile(gAbukuModelFile);
        if (mModel.SetFile(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    }
    else
    {
        dExtSimpleModel_c::LoadFile(gAbukuModelFile);
        bmd = dExtSimpleModel_c::LoadFile(gWaterBombModelFile);
        if (mModel.SetFile(bmd, 1, WBM_POLYGON_ID) == 0)
            return 0;
    }

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    if (mVariant == WBM_VARIANT_DROPPER)
        mState = WBM_STATE_DROP;
    else
        mState = WBM_STATE_FALL;

    if (mVariant != WBM_VARIANT_DROPPER)
    {
        if (mVariant == WBM_VARIANT_FRAGMENT)
        {
            mScale.x = FX32_CONST(0.5);
            mScale.y = FX32_CONST(0.5);
            mScale.z = FX32_CONST(0.5);
            mdCcAc_c.Init(this, FX32_CONST(20), FX32_CONST(40), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
            mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
        }
        else
        {
            mScale.x = FX32_ONE;
            mScale.y = FX32_ONE;
            mScale.z = FX32_ONE;
            mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_EXPLOSION | DCC_ENEMY, 0);
            mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
        }
    }

    mStateTimer = 0;
    mBounceCount = 0;
    mUnusedValue = 0;
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;

    if ((unsigned int)(mVariant - WBM_VARIANT_BOMB) <= 1)
    {
        mVertAccel = -FX32_CONST(3);
        mTerminalVelocity = -FX32_CONST(80);
    }

    return 1;
}

int daWbm_c::Behavior()
{
    if (CheckBurstHit()) {
        UpdateModelAndShadow();
        mdCcAc_c.Clear();
        return 1;
    }

    (this->*sWbmStates[mState])();

    if (mVariant != WBM_VARIANT_DROPPER) {
        UpdatePos(&mdCcAc_c);
        UpdateWMClsn(mWithMeshClsn, 0);
        if (mWithMeshClsn.IsOnWall()) {
            if (mVariant == WBM_VARIANT_BOMB)
                Burst();
            else
                MarkForDestruction();
            return 0;
        }
        UpdateModelAndShadow();
        mdCcAc_c.Clear();
        mdCcAc_c.Update();
    } else {
        DecIfAbove0_Short(&mStateTimer);
    }
    return 1;
}

int daWbm_c::Render()
{
    if (mVariant != WBM_VARIANT_DROPPER) {
        mModel.Render(&mScale);
    }
    return 1;
}

int daWbm_c::CleanupResources()
{
    if (mVariant == WBM_VARIANT_FRAGMENT) {
        gAbukuModelFile.Release();
    } else {
        gAbukuModelFile.Release();
        gWaterBombModelFile.Release();
    }
    return 1;
}

/* State 1, falling. A bomb that lands squashes and hops; a fragment that
 * lands is gone. A variant-3 bomb ignores the ground and is destroyed once
 * it rises to 6144 units; nothing in this TU spawns one. */
void daWbm_c::StateFall()
{
    if (mVariant != WBM_VARIANT_RISING) {
        if (mWithMeshClsn.IsOnGround() == 0)
            return;
        if (mVariant == WBM_VARIANT_BOMB) {
            mState = WBM_STATE_BOUNCE;
            Land();
            StateBounce();
            return;
        }
        MarkForDestruction();
        return;
    }
    if (mPos.y < FX32_CONST(6144))
        return;
    MarkForDestruction();
}

/* State 0, the dropper. Once the cooldown has run out, and the closest player
 * is within 1500 units horizontally and not above the dropper, drop a bomb
 * 1152 units above the player, led ahead of them by their speed. The arithmetic is
 * kept one step per statement: folded, the function is 8 bytes shorter. */
void daWbm_c::StateDrop()
{
    Vector3 spawnPos;
    daPly_c *player;
    s32 angle;
    s32 speed;
    u32 uangle;
    int lead;
    int angleIdx;
    s16 sine, cosine;
    int x, y, z;
    int playerY, bombY;

    if (mStateTimer != 0)
        return;
    player = ClosestPlayer();
    if (player == 0)
        return;
    {
        const Vector3 &pos = player->mPos;
        spawnPos.x = pos.x;
        spawnPos.y = pos.y;
        spawnPos.z = pos.z;
    }
    if (Vec3_HorzDist(&spawnPos, &mPos) > FX32_CONST(1500))
        return;
    playerY = spawnPos.y;
    bombY = mPos.y;
    if (playerY > bombY)
        return;

    angle = player->mPrevAngle.y;
    speed = player->mHorzSpeed;
    y = playerY + WBM_DROP_HEIGHT;
    uangle = (u32)(angle << 16) >> 16;
    angleIdx = (int)uangle >> 4;
    lead = speed >> 12;
    lead = lead * WBM_LEAD_UNITS_PER_SPEED;
    sine = FX_SinIdx(angleIdx);
    cosine = FX_CosIdx(angleIdx);
    lead = lead + WBM_LEAD_BASE;
    x = lead * sine + spawnPos.x;
    spawnPos.y = y;
    spawnPos.x = x;
    z = lead * cosine + spawnPos.z;
    spawnPos.z = z;
    dActor_c::Spawn(ACTOR_WATERBOMB, WBM_VARIANT_BOMB, spawnPos, 0, mAreaId, -1)->mHorzSpeed = 0;
    mStateTimer = WBM_DROP_COOLDOWN_FRAMES;
    PlayBank3SoundAt(NCS_SE_SCT_WAT_FALL, &mCamSpacePos);
}

/* State 2, after a landing. Phase 0 squashes, and on the third landing the
 * bomb bursts at the bottom of the squash. Phase 1 stretches back up and hops
 * toward the closest player. Phase 2 is the hop; on the way down the bomb is
 * falling again. */
void daWbm_c::StateBounce()
{
    int state = mBouncePhase;
    if (state == 0) {
        if (mBounceCount >= WBM_NUM_BOUNCES) {
            if (ApproachLinear(mSquashScale, WBM_SQUASH_BURST, mSquashSpeed) != 0) {
                Burst();
                return;
            }
        } else {
            if (ApproachLinear(mSquashScale, WBM_SQUASH_BOUNCE, mSquashSpeed) != 0)
                mBouncePhase++;
        }
        mSquashSpeed = FX_Div(FX_MUL(mSquashSpeed, WBM_SQUASH_DAMPING), FX32_ONE);
        mScale.y = mSquashScale;
        mScale.z = FX32_CONST(2) - mScale.y;
        mScale.x = mScale.z;
    } else if (state == 1) {
        int approach = ApproachLinear(mSquashScale, FX32_ONE, mSquashSpeed);
        if (approach != 0) {
            daPly_c *player;
            mBouncePhase++;
            mSpeed.y = (mBounceCount << 13) + WBM_BOUNCE_BASE_SPEED;
            mHorzSpeed = FX32_CONST(6);
            player = ClosestPlayer();
            if (player != 0) {
                mPrevAngle.y = Vec3_HorzAngle(&mPos, &player->mPos);
            } else {
                Burst();
                return;
            }
        }
        mSquashSpeed = FX_Div(FX_MUL(mSquashSpeed, WBM_STRETCH_GROWTH), FX32_ONE);
        mScale.y = mSquashScale;
        mScale.z = FX32_CONST(2) - mScale.y;
        mScale.x = mScale.z;
    } else {
        if (mSpeed.y >= 0) {
            mScale.x = FX32_CONST(0.9375);
            mScale.y = FX32_CONST(1.125);
            mScale.z = FX32_CONST(0.9375);
        } else {
            mState = WBM_STATE_FALL;
            mScale.x = FX32_ONE;
            mScale.y = FX32_ONE;
            mScale.z = FX32_ONE;
        }
    }
}

/* The hit check. Touching a player hurts them, and a bomb
 * bursts with a splash; touching a BOMBHEI (actor 206) bursts a bomb too. Returns 1
 * when the bomb burst. */
int daWbm_c::CheckBurstHit()
{
    Vector3 pos;
    u32 otherID = mdCcAc_c.otherOwner;
    if (otherID != 0) {
        daPly_c *other = static_cast<daPly_c *>(dActor_c::FindWithID(otherID));
        if (other != 0) {
            u16 actorID = other->actorID;
            /* Tested as a flag first: tested inline, or as a switch, the
               function is shorter than the ROM's. */
            int cmp = actorID == ACTOR_PLAYER;
            if (cmp) {
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                other->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                if (mVariant == WBM_VARIANT_BOMB) {
                    Particle::System::NewSimple(kPtclWaterBombBurstA, mPos.x, mPos.y, mPos.z);
                    Particle::System::NewSimple(kPtclWaterBombBurstB, mPos.x, mPos.y, mPos.z);
                    Burst();
                    return 1;
                }
            } else {
                cmp = actorID == ACTOR_BOMBHEI;
                if (cmp) {
                    if (mVariant == WBM_VARIANT_BOMB) {
                        Burst();
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Throw five fragments out at the table's angles, play the splash and go. */
void daWbm_c::Burst()
{
    int i;
    for (i = 0; i < WBM_NUM_FRAGMENTS; i++) {
        dActor_c *frag =
            dActor_c::Spawn(ACTOR_WATERBOMB, WBM_VARIANT_FRAGMENT, mPos, (const Vector3_16 *)0, mAreaId, -1);
        frag->mSpeed.x = 0;
        frag->mSpeed.y = FX32_CONST(20);
        frag->mSpeed.z = 0;
        frag->mHorzSpeed = FX32_CONST(20);
        frag->mPrevAngle.x = 0;
        frag->mPrevAngle.y = sBurstFragmentAngles[i];
        frag->mPrevAngle.z = 0;
    }
    PlayBank3SoundAt(NCS_SE_SCT_WAT_SPLASH, &mCamSpacePos);
    MarkForDestruction();
}

/* Place the model and the drop shadow at the bomb's position. */
void daWbm_c::UpdateModelAndShadow() {
    Vector3 shadowPos;
    Vec3_Asr(&shadowPos, &mPos, 3); /* matrix units are position >> 3 */
    Matrix4x3_FromTranslation(&gScratchMtx, shadowPos.x, shadowPos.y, shadowPos.z);
    mShadowMat = gScratchMtx;
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mModel.mat4x3 = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, mScale.x * WBM_SHADOW_RADIUS, FX32_CONST(1000), WBM_SHADOW_ALPHA);
}

/* Stop, start the squash from the current height and count the bounce. */
void daWbm_c::Land()
{
    mSquashSpeed = FX32_CONST(0.375);
    mSquashScale = mScale.y;
    mBounceCount++;
    mUnusedValue = 0;
    mSpeed.y = 0;
    mHorzSpeed = 0;
    mBouncePhase = 0;
    PlayBank3SoundAt(NCS_SE_SCT_WAT_BOUND, &mCamSpacePos);
}

/* Bound tail of this TU's .bss. One object; interior labels stay in symbols.txt. */
u8 sWbmBssTail[0x18];
