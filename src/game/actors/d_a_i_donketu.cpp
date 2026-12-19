//cpp
/* daIDonketu_c -- Chill Bully (ICE_DONKETU, ov027), child of the daOts_c
 * Bully base in ov064. Own resources, own run/death states; otherwise the
 * base's common workers. _ZTS/_ZTV prove the class name; the ICE_DONKETU
 * profile proves the registry slot. The tree used to call it `ChillBully`,
 * which is coined.
 *
 * One load-bearing spelling, measured:
 *
 *   Function order is the REVERSE of the ROM's -- mwccarm emits one .text
 *   section per function in reverse source order. Do not reorder (the
 *   destructor D0/D1/D2 group is the only exception).
 *
 * Notes:
 * - The TU claims .text and the .data resource block sIDonketuFileTable;
 *   g_profile_ICE_DONKETU stays outside it.
 * - TurnTowardPlayer (run) and UpdateDeathSink (death) are daOts_c
 *   workers in ov064; they keep their labels with that class.
 * - D1/D0 are not written here: the inline destructor in the header
 *   emits them in cartridge order with no homeless D2. Behavior, the
 *   first declared virtual, keeps this TU the key-function TU, so it
 *   still owns the _ZTV/_ZTI/_ZTS group.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_i_donketu_AssetId {
    ASSET_ICE_DONKETU_BMD = 0x02e4,
    ASSET_ICE_DONKETU_DEAD_BCA = 0x02e5,
    ASSET_ICE_DONKETU_HIT_BCA = 0x02e6,
    ASSET_ICE_DONKETU_TURN_BCA = 0x02e7,
    ASSET_ICE_DONKETU_WALK_BCA = 0x02e8
};

#include "daIDonketu_c.h"
#include "SharedFilePtr.h"

#define I_DONKETU_STAR_MARKER_TYPE 2 /* TrackStar's marker type */
#define I_DONKETU_KILL_MODE 0 /* last argument of UpdateKillByInvincibleChar */
#define I_DONKETU_KILL_POOFS 2 /* its result that makes it poof and drop its star */
#define I_DONKETU_STAR_PARAM_FLAG 0x40 /* or-ed into the star's spawnParam */
#define I_DONKETU_BYTE_MASK 0xff
#define I_DONKETU_STAR_SPAWN_HOW 4 /* UntrackAndSpawnStar's howToSpawnStar */
#define I_DONKETU_WINDUP_FRAMES 10 /* mStateTimer values the hold-still branch spans before it resets to 0 */
#define I_DONKETU_WINDUP_TURN_STEP 0x700 /* TurnTowardPlayer's per-frame step */
#define I_DONKETU_RUN_FRAMES 36 /* mStateTimer values the run branch spans before it resets to 0 */

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define I_DONKETU_STAR_IDX_PARAM_MASK 0xf

/* The Chill Bully's resource block (daOts_c.h); overlay .data owns the bytes. */
extern BullyResourceConfig sIDonketuFileTable;

/* -------------------------------------------------------------------------- */
daIDonketu_c *daIDonketu_c_classInit(void) {
    return new daIDonketu_c();
}

/* -------------------------------------------------------------------------- */
/* daOts_c leaves slot 0 pure virtual (the word in its vtable is a literal zero), so
 * every one of its three children has to supply this. This one points the shared
 * file table at its own list and then claims a star slot. */
int daIDonketu_c::InitResources() {
    mFileTable = &sIDonketuFileTable;
    int r = InitResourcesCommon();
    mStarIdx = param1 & I_DONKETU_STAR_IDX_PARAM_MASK;
    mStarSlot = TrackStar(mStarIdx, I_DONKETU_STAR_MARKER_TYPE);
    return r;
}

/* -------------------------------------------------------------------------- */
/* daOts_c leaves slot 6 pure virtual, so each of its three children supplies its
 * own. This one is the star-carrying one: if an invincible character killed it, it
 * poofs, drops its star a little above itself, and marks itself for destruction;
 * otherwise it falls through to the shared behaviour in ov064.
 *
 * Every call below is a real method, so the compiler mangles the names and the
 * signatures become falsifiable -- including UntrackAndSpawnStar's `s8 &`, which is
 * why mStarSlot is signed. See the long note on that symbol in dActor_c.h. */
int daIDonketu_c::Behavior() {
    int r = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, I_DONKETU_KILL_MODE);
    if (r != 0) {
        if (r == I_DONKETU_KILL_POOFS) {
            Vector3 v;
            TriplePoofDust();
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            v.y = v.y + FX32_CONST(100);
            UntrackAndSpawnStar(mStarSlot, (mStarIdx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK, v, I_DONKETU_STAR_SPAWN_HOW);
            MarkForDestruction();
        }
        return 1;
    }
    return BehaviorCommon();
}

/* daIDonketu_c::UpdateDeathState -- vtable slot 32, daOts_c's state-4 hook. The
 * same star drop as Behavior's kill path without the invincible-character test: by
 * the time state 4 runs the death is already decided. */
void daIDonketu_c::UpdateDeathState() {
    int result = UpdateDeathSink();
    if (result == 0)
        return;
    TriplePoofDust();
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(100);
    UntrackAndSpawnStar(mStarSlot, (mStarIdx | I_DONKETU_STAR_PARAM_FLAG) & I_DONKETU_BYTE_MASK, pos, I_DONKETU_STAR_SPAWN_HOW);
}

/* -------------------------------------------------------------------------- */
/* daIDonketu_c::UpdateRunState -- vtable slot 31, daOts_c's state-1 hook.
 * Hold still while the wind-up plays out over the first ten frames, then run. */
void daIDonketu_c::UpdateRunState() {
    if (mStateTimer < I_DONKETU_WINDUP_FRAMES) {
        mHorzSpeed = 0;
        if (TurnTowardPlayer(I_DONKETU_WINDUP_TURN_STEP))
            return;
        if (mStateTimer == I_DONKETU_WINDUP_FRAMES - 1)
            mStateTimer = 0;
    } else {
        mHorzSpeed = FX32_CONST(20);
        if (mStateTimer > I_DONKETU_RUN_FRAMES - 1)
            mStateTimer = 0;
    }
}
/* D1/D0 emit from the header's inline destructor: written out-of-line here
 * it would produce D0 before D1 and a homeless D2. The empty body still
 * chains two vptr stores and the member destructor calls
 * (dExtShadowModel_c, dCcAc_c, dBgCh_Actr, dExtAnmModel_c, then dEnemyBase_c);
 * D0 adds the inherited inline operator delete. */

/* The Chill Bully's model and animation handles, in the sinit call order the
 * sIDonketuFileTable file table repeats. The code reaches them through that
 * resource block. */
ModelFile gIceDonketuModelFile(ASSET_ICE_DONKETU_BMD);
AnimFile gIceDonketuDeadAnimationFile(ASSET_ICE_DONKETU_DEAD_BCA);
AnimFile gIceDonketuHitAnimationFile(ASSET_ICE_DONKETU_HIT_BCA);
AnimFile gIceDonketuTurnAnimationFile(ASSET_ICE_DONKETU_TURN_BCA);
AnimFile gIceDonketuWalkAnimationFile(ASSET_ICE_DONKETU_WALK_BCA);

/* The Chill Bully's resource block mFileTable points at. */
BullyResourceConfig sIDonketuFileTable = {
    {&gIceDonketuModelFile, &gIceDonketuDeadAnimationFile, &gIceDonketuHitAnimationFile,
     &gIceDonketuTurnAnimationFile, &gIceDonketuWalkAnimationFile},
    0x5a000,
    0xaa000,
    0x2800,
    0,
    0x78000,
    0xa0000,
    0x5000,
    121,
};
