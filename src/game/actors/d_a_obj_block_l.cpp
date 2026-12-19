//cpp
/* Big brick blocks: one class, six actor IDs (0xf, 0x10, 0x11, 0x12,
 * 0x13, 0x2e) -- item blocks, the star block, the switch-activated
 * block. Kill is a switchboard on actorID: coins, stars, particles,
 * then destroy, except the 0x13 block which the event bit re-enables.
 * The TU is nineteen functions of ov002; it ends
 * with the five per-profile registry factories, each `new daObjBlockL_c()`.
 *
 * Notes:
 * - the BigBrickBlockAssets resource table stays file-local: no shared
 *   header owns that 0xc row.
 * - linkedActor + 0x3b0 is an unnamed byte on the mega character
 *   (actor 0x121); no header names it.
 * - gCurrentSublevel (the level) and gCurrentStarId (the selected star)
 *   have no shared home (same pattern in the daObjBk_Botaosi_c TU).
 * - IsStarCollectedInCurLevel is a shared coined helper; naming
 *   belongs at its definition.
 */

#include "daObjBlockL_c.h"
#include "daCoin_c.h"
#include "daPly_c.h"
#include "dActor_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "daObjSwitch_c.h"
#include "dExtSimpleModel_c.h"
#include "Event.h"
#include "daObjBlockItemTag_c.h"
#include "Particle__System.h"
#include "nitro/fx/fx.h"
#include "sound_data.h"
#include "Sublevel.h"

#define OBJ_BLOCK_L_STAR_MARKER_TYPE 2 /* TrackStar's marker type */

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_BLOCK_L_BYTE1_PARAM_SHIFT 8
#define OBJ_BLOCK_L_BYTE1_PARAM_MASK 0xff
#define OBJ_BLOCK_L_EVENT_ID_PARAM_MASK 15
#define OBJ_BLOCK_L_BYTE1_TRACKED_STAR 0xff /* param1 byte 1 value: the star is tracked (TrackStar) and released with UntrackAndSpawnStar; any other value spawns it directly */
#define OBJ_BLOCK_L_STAR_SPAWN_HOW 4 /* UntrackAndSpawnStar's howToSpawnStar */
#define OBJ_BLOCK_L_STAR_PARAM_FLAG 0x40 /* or-ed into the star's spawnParam */
#define OBJ_BLOCK_L_NUM_COINS 3 /* coins SpawnCoins drops from a normal block */
#define OBJ_BLOCK_L_BREAK_PTCL 0xa /* effect spawned when a block breaks (first spawner: this actor) */
#define OBJ_BLOCK_L_BREAK_PTCL_LL 0xf /* the same for the large block (BLOCK_LL) */
#define OBJ_BLOCK_L_BREAK_PTCL_FUTA 0x48 /* the same for BK_FUTA */
#define OBJ_BLOCK_L_BLINK_FRAMES 45 /* the block blinks (skips every other frame) in the last frames of its switch timer */
#define OBJ_BLOCK_L_VARIANT_FUTA 2 /* mVariant of BK_FUTA; 0 is BLOCK_L and its relatives, 1 is BLOCK_LL */

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_BLOCK_L_CLSN_SCALE 0x199

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_STAR 178
#define ACTOR_ICE_BLOCK_LL 18

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjBlockL_c_ActorId {
    ACTOR_HANSWITCH = 11,
    ACTOR_BLOCK_L = 15,
    ACTOR_DP_BLOCK_L = 16,
    ACTOR_BLOCK_LL = 17,
    ACTOR_SW_BLOCK_L = 19,
    ACTOR_BK_FUTA = 46,
    ACTOR_RED_COIN = 289,
    ACTOR_BLK_OKINOKO_TAG = 321,
    ACTOR_BLK_SKINOKO_TAG = 322,
    ACTOR_BLK_GNSHELL_TAG = 323,
    ACTOR_BLK_SLVSTAR_TAG = 324,
};

/* One row of the table, indexed by mVariant: the model,
 * KCL and CLPS (see the header note above). */
struct BigBrickBlockAssets {
    SharedFilePtr *modelFile;
    SharedFilePtr *clsnFile;
    CLPS_Block *clps;
};

/* POD spelling of Vector3's 0x0c bytes: with a user-declared constructor on
   Vector3, copy-init lowers memberwise; the ROM copy is the block move, so the
   local copy in Render is a VecFx32. */

extern BigBrickBlockAssets gBigBrickBlockAssets[];
/* Star-block (actor 0x10) render scale. */
VecFx32 sBlockLRenderScale = {0x1800, 0x1800, 0x1800};
extern s8 gCurrentSublevel; /* current level */
extern u8 gCurrentStarId;

/* local extern: dBgW setters and a coined star helper with no shared header. */
int IsStarCollectedInCurLevel(int star);

/* One class, six actor IDs (see the banner), so most members branch on
 * actorID. The ROM materializes each comparison into a register and then
 * tests that (cmp/moveq #1/movne #0/cmp #0/b); this int-returning predicate
 * is what asks for that shape -- a bare `if (actorID == 0x11)` folds the test
 * into the branch and compiles shorter. */
static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

/* Emission order is ROM order: functions must stay ROM-ascending.
 * Do not reorder. */
#pragma defer_codegen off

/* ONE definition, TWO ROM functions. Two vtable stores and three destructor
 * calls, every one a consequence of `struct daObjBlockL_c : dBgActor_c`: its
 * own vptr, then dBgActor_c's -- inlined, because dBgActor_c's destructor is
 * defined in its class body -- then dBgActor_c's dExtSimpleModel_c and dBgW_KcMbg, then
 * dActor_c. This class adds no member with a destructor of its own. D0
 * additionally returns the object to the actor heap through the inline
 * operator delete, which is why nothing below mentions a heap. With deferred
 * code generation off the two variants land in the cartridge's order, D1
 * first and D0.
 */
daObjBlockL_c::~daObjBlockL_c() {}
/* Called from Kill. Follows mLinkedActor: clears mInBrickBlock on the red
   coin (actor 0x121, RED_COIN), or arms mActionPending on the item tag
   (actors 0x141..0x144) so the tag dispatches its stored action. */
void daObjBlockL_c::NotifyLinkedActor() {
    dActor_c *linkedActor = mLinkedActor;
    int actorID;
    if (linkedActor == 0)
        return;

    actorID = linkedActor->actorID;
    if (actorID <= ACTOR_RED_COIN) {
        if (actorID == ACTOR_RED_COIN)
            ((daCoin_c *)linkedActor)->mInBrickBlock = 0;
        return;
    }

    switch (actorID) {
    case ACTOR_BLK_OKINOKO_TAG:
    case ACTOR_BLK_SKINOKO_TAG:
    case ACTOR_BLK_GNSHELL_TAG:
    case ACTOR_BLK_SLVSTAR_TAG:
        ((daObjBlockItemTag_c *)linkedActor)->mActionPending = 1;
    }
}

/* Both callers are daObjBlockL_c methods in this TU. The field at 0x8c is the
   inherited dActor_c::mAngle.x; no external state participates. */
bool daObjBlockL_c::HasNonzeroAngleX() {
    return mAngle.x != 0;
}

/* Vtable slot 27. player.IncMegaKillCount() then this class's own Kill
 * (slot 31) through an unqualified virtual call. */
void daObjBlockL_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    Kill();
}

/* Vtable slot 24. `void`, NOT `int`: with two locals and two early returns,
 * mwcc allocates registers differently for `int` vs `void` even though the
 * ROM sets no r0 either way. Every other slot in this file (21/22/23/27)
 * byte-matches under `int`, so this is specific to this override.
 *
 * Every call is this class's own Kill (slot 31) through an unqualified
 * virtual call; the 0x2e branch calls Kill and falls through without
 * returning. */
void daObjBlockL_c::OnKicked(dActor_c &other) {
    int p1;
    if (IsActorID(this, ACTOR_BK_FUTA))
        Kill();
    p1 = other.param1;
    if (p1 == PLAYER_CHAR_YOSHI)
        return;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (p1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
    } else {
        Kill();
    }
}

/* Vtable slot 23. Both branches call this class's own Kill (slot 31)
 * through an unqualified virtual call. */
void daObjBlockL_c::OnAttacked2(dActor_c &other) {
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (other.param1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
        return;
    }
    Kill();
}

/* Vtable slot 22; `other` is never read. The single call is this class's
 * own Kill (slot 31) through an unqualified virtual call. */
void daObjBlockL_c::OnAttacked1(dActor_c &other) {
    if (IsActorID(this, ACTOR_BLOCK_LL))
        return;
    Kill();
}

/* Vtable slot 21. Both branches call this class's own Kill (slot 31)
 * through an unqualified virtual call. Neither branch sets r0, so the bare
 * `return;` in this `void` override compiles to the same bytes as the ROM's
 * stub, which never touches r0 either. */
void daObjBlockL_c::OnGroundPounded(dActor_c &other) {
    if (other.param1 == PLAYER_CHAR_YOSHI)
        return;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        if (other.param1 != PLAYER_CHAR_WARIO)
            return;
        Kill();
    } else {
        Kill();
    }
}

/* daObjBlockL_c::Kill() -- vtable slot 31, the one virtual dBgActor_c adds.
 *
 * ONE CLASS, FIVE ACTOR IDS, which is why this function is a switchboard rather
 * than five overrides: BrickBlock, daObjBlockL_c, BrickBlockSwitchActivated,
 * BlackBrickBlock and FortressTowerWall all allocate 816 bytes, run
 * dBgActor_c::dBgActor_c and store _ZTV13daObjBlockL_c. See include/daObjBlockL_c.h.
 *
 *   0x11  the block that holds a star. If mStarID is set it releases the star:
 *         through dActor_c::UntrackAndSpawnStar when param1's second byte is 0xff
 *         (the star was tracked, so the marker slot has to be freed too), and
 *         through dActor_c::Spawn of actor 0xb2 with the id tagged 0x40 otherwise.
 *         Its poof rides 0x96000 -- 150 20.12 units -- up instead of 0x64000,
 *         and uses particle 0xf.
 *   0x0f  and 0x11 when the star path did not fire: three coins, but only when
 *         mLinkedActor is null. NotifyLinkedActor handles that actor just below.
 *   0x2e  particle 0x48 rather than 0xa.
 *   0x13  the switch-activated one: it sets mBroken and returns WITHOUT
 *         destroying itself, because Behavior re-enables it from the event bit.
 *         Every other id falls through to MarkForDestruction.
 *
 * The ROM materialises every actorID comparison into a register first and
 * then tests THAT (see IsActorID above; argued in full in
 * src/game/actors/d_a_obj_fall_block.cpp). is11 and isF stay named locals:
 * the else-branch reuses the very register is11 was materialised into for
 * `isF || is11`, and spelling isF through IsActorID breaks that.
 *
 * The last Vector3 is memberwise on purpose: Vector3 declares a destructor
 * (types.h), so a whole-object assignment compiles to an ldm/stm pair, four
 * instructions where the ROM has six. */
void daObjBlockL_c::Kill() {
    Vector3 starPos;
    Vector3 pos;
    Vector3 coinPos;
    Vector3 dustPos;

    int is11 = (actorID == ACTOR_BLOCK_LL);
    if (is11 && mStarID != 0) {
        starPos.x = mPos.x;
        starPos.y = mPos.y;
        starPos.z = mPos.z;
        starPos.y += FX32_CONST(150);

        if (((param1 >> 8) & OBJ_BLOCK_L_BYTE1_PARAM_MASK) == OBJ_BLOCK_L_BYTE1_TRACKED_STAR) {
            UntrackAndSpawnStar(mTrackStarID, mStarID, starPos, OBJ_BLOCK_L_STAR_SPAWN_HOW);
        } else {
            Spawn(ACTOR_STAR, mStarID | OBJ_BLOCK_L_STAR_PARAM_FLAG, starPos, 0, mAreaId, -1);
        }
    } else {
        int isF = (actorID == ACTOR_BLOCK_L);
        if (isF || is11) {
            if (mLinkedActor == 0) {
                coinPos.x = mPos.x;
                coinPos.y = mPos.y;
                coinPos.z = mPos.z;
                SpawnCoins(coinPos, OBJ_BLOCK_L_NUM_COINS, FX32_CONST(15), 0);
            }
        }
    }

    {
        fx32 z = mPos.z;
        fx32 y = mPos.y + FX32_CONST(100);
        fx32 x = mPos.x;
        pos.x = x;
        pos.z = z;
        pos.y = y;
    }

    u32 kind = OBJ_BLOCK_L_BREAK_PTCL;
    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        pos.y = mPos.y + FX32_CONST(150);
        kind = OBJ_BLOCK_L_BREAK_PTCL_LL;
    }
    if (IsActorID(this, ACTOR_BK_FUTA)) {
        kind = OBJ_BLOCK_L_BREAK_PTCL_FUTA;
    }
    Particle::System::NewSimple(kind, pos.x, pos.y, pos.z);

    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    PoofDustAt(dustPos);

    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);

    NotifyLinkedActor();

    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        mBroken = 1;
        return;
    }

    if (HasNonzeroAngleX()) {
        SpawnSoundObj(1);
    }
    MarkForDestruction();
}

int daObjBlockL_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    gBigBrickBlockAssets[mVariant].modelFile->Release();
    gBigBrickBlockAssets[mVariant].clsnFile->Release();
    return 1;
}

int daObjBlockL_c::Render() {
    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        if (!(Event::GetBit(mEventID) != 0 && mBroken == 0)) {
            return 1;
        } else {
            if (mSwitch != 0) {
                unsigned short d = (unsigned short)(mSwitch->mTimeLimit - mSwitch->mTimer);
                if (d < OBJ_BLOCK_L_BLINK_FRAMES) {
                    if ((d & 1) != 0)
                        return 1;
                }
            }
        }
    }
    if (IsActorID(this, ACTOR_DP_BLOCK_L)) {
        /* The ROM copy-initializes the scale with one ldm/stm block move,
           which only a POD VecFx32 gives. A Vector3 built from the three
           fields grows Render 0xf8 -> 0x104. */
        VecFx32 v = sBlockLRenderScale;
        mModel.Render(&v);
    } else {
        mModel.Render(0);
    }
    return 1;
}

/* Clip bounds use the out-of-line dBgW property setters. */
int daObjBlockL_c::Behavior() {
    if (IsActorID(this, ACTOR_SW_BLOCK_L)) {
        if (mPrevEventBit != Event::GetBit(mEventID))
            mBroken = 0;

        if (mSwitch == 0) {
            do {
                mSwitch = (daObjSwitch_c *)FindWithActorID(ACTOR_HANSWITCH, mSwitch);
            } while (mSwitch == 0 || mEventID != mSwitch->mEventBit);
        }

        if (Event::GetBit(mEventID) == 0 || mBroken != 0) {
            if (mMeshCollider.IsEnabled() != 0)
                mMeshCollider.Disable();
        } else {
            mMeshCollider.SetClipRadius(FX32_CONST(350));
            mMeshCollider.SetClipOffsetY(FX32_CONST(100));
            IsClsnInRangeOnScreen(FX32_CONST(336), 0);
        }

        mPrevEventBit = Event::GetBit(mEventID);
    } else {
        int clipRadius = FX32_CONST(350);
        int clipOffsetY = FX32_CONST(100);
        if (IsActorID(this, ACTOR_DP_BLOCK_L) || IsActorID(this, ACTOR_BLOCK_LL) || IsActorID(this, ACTOR_BK_FUTA)) {
            clipRadius = FX32_CONST(450);
            clipOffsetY = FX32_CONST(150);
        }
        mMeshCollider.SetClipRadius(clipRadius);
        mMeshCollider.SetClipOffsetY(clipOffsetY);
        IsClsnInRangeOnScreen(FX32_CONST(1536), 0);
    }
    return 1;
}

/* daObjBlockL_c::InitResources -- one class, six actor IDs. mVariant selects the
 * row of the three 0xc-stride resource tables (model, collision, CLPS) that this
 * block loads; the collision scale then varies again by ID -- 0x1800 for 0x10,
 * 0x1000 for the other variant-0/1 blocks, 0x199 for variant 2.
 *
 * Actor 0x11 is the star block: the low byte of param1 is the star index (0xff
 * meaning none) and the second byte being 0xff registers a star marker.
 * Actor 0x13 takes the event bit from the low nibble of param1 instead.
 *
 * The two tail cases return 0 -- refuse to spawn: a 0x11 block whose star is
 * already taken when the player is entering level 1, and a 0x2e block above
 * y 0xdac000 in level 7 until star 1 is collected (or when gCurrentStarId is 1).
 *
 * Each actorID test after the switch re-reads actorID through IsActorID; the
 * switch's own copy is not reused, and folding them changes the compare shape.
 */
int daObjBlockL_c::InitResources() {
    u16 id = actorID;
    u8 idx;

    switch (id) {
    case ACTOR_BLOCK_L:
    case ACTOR_DP_BLOCK_L:
    case ACTOR_SW_BLOCK_L:
        mVariant = 0;
        break;
    case ACTOR_BLOCK_LL:
        mVariant = 1;
        break;
    case ACTOR_ICE_BLOCK_LL:
        break;
    case ACTOR_BK_FUTA:
        mVariant = OBJ_BLOCK_L_VARIANT_FUTA;
        break;
    }

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*gBigBrickBlockAssets[mVariant].modelFile), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    if (IsActorID(this, ACTOR_BLOCK_LL)) {
        int byte1;
        mStarID = param1;
        byte1 = (param1 >> OBJ_BLOCK_L_BYTE1_PARAM_SHIFT) & OBJ_BLOCK_L_BYTE1_PARAM_MASK;
        if (mStarID == STAR_ID_NONE)
            mStarID = 0;
        if (mStarID != 0 && byte1 == OBJ_BLOCK_L_BYTE1_TRACKED_STAR)
            mTrackStarID = TrackStar(mStarID, OBJ_BLOCK_L_STAR_MARKER_TYPE);
    }

    idx = mVariant;
    if (idx <= 1) {
        if (IsActorID(this, ACTOR_DP_BLOCK_L)) {
            KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
            mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.5), mAngle.y, *gBigBrickBlockAssets[idx].clps);
        } else {
            KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
            mMeshCollider.SetFile(kcl, mClsnMat, FX32_CONST(1.0), mAngle.y, *gBigBrickBlockAssets[idx].clps);
        }
    } else {
        KCL_File *kcl = dBgW_Kc::LoadFile(*gBigBrickBlockAssets[idx].clsnFile);
        mMeshCollider.SetFile(kcl, mClsnMat, OBJ_BLOCK_L_CLSN_SCALE, mAngle.y, *gBigBrickBlockAssets[idx].clps);
    }

    if (IsActorID(this, ACTOR_SW_BLOCK_L))
        mEventID = param1 & OBJ_BLOCK_L_EVENT_ID_PARAM_MASK;
    mPrevEventBit = Event::GetBit(mEventID);

    {
        daPly_c *pl = ClosestPlayer();
        if (pl != 0 && pl->IsEnteringLevel() != 0) {
            if (IsActorID(this, ACTOR_BLOCK_LL) && HasNonzeroAngleX()) {
                if (gCurrentSublevel == SUBLEVEL_MAIN_CASTLE)
                    return 0;
            }
        }
    }

    if (IsActorID(this, ACTOR_BK_FUTA) && gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP) {
        if (gCurrentStarId == 1 || IsStarCollectedInCurLevel(1) == 0) {
            if (mPos.y >= FX32_CONST(3500))
                return 0;
        }
    }
    return 1;
}

/* The five registry factories, one per spawn profile, in ROM order.
 * Reconstructed source-style names: SM64DS proves daObjBlockL_c through
 * RTTI, allocation size, vtable identity, and the BK_FUTA, BLOCK_LL,
 * SW_BLOCK_L, DP_BLOCK_L and BLOCK_L registry profiles; later EAD lineage
 * supplies classInit. Exact original spellings are not preserved.
 * Historical aliases: FortressTowerWall_Spawn, BlackBrickBlock_Spawn,
 * BrickBlockSwitchActivated_Spawn, BigBrickBlock_Spawn, BrickBlock_Spawn. */
daObjBlockL_c *daObjBlockL_c_classInit_BK_FUTA() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_BLOCK_LL() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_SW_BLOCK_L() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_DP_BLOCK_L() {
    return new daObjBlockL_c();
}

daObjBlockL_c *daObjBlockL_c_classInit_BLOCK_L() {
    return new daObjBlockL_c();
}

/* Retail initializer order. The handles themselves land in address order
 * because their names sort that way; these definitions are the call order. */
extern "C" ModelFile gBrokenBlockLModelFile(1108);
extern "C" ClsnFile gBrokenBlockLCollisionFile(1109);
extern "C" ModelFile gBrokenBlockLlModelFile(1110);
extern "C" ClsnFile gBrokenBlockLlCollisionFile(1111);
extern "C" ModelFile gBkFutaModelFile(1425);
extern "C" ClsnFile gBkFutaCollisionFile(1426);
