//cpp
/* Big Boo's Haunt animated-furniture traps -- ov063/daTrsTrap_c.
 *
 * One class, four registry profiles: the rising staircase (KAIDAN 0x41), the
 * tilting trapdoor (TERESAPIT 0xa0), the sliding bookshelf (BOOKSHELF 0x9e)
 * and the spinning merry-go-round (MERRYGOROUND 0x9f). InitResources reads the
 * profile's actor id back as mIndex, which selects the model/collision/CLPS
 * row and the per-frame state body. The staircase master spawns its two
 * fellow steps, the bookshelf its three book-switches (BOOK_SWITCH 0xd5); the
 * trapdoor and the merry-go-round react to the player standing on the mesh.
 *
 * The statics live here too: the eight file handles (four model, four
 * collision) and the dispatch table are defined at the bottom of this file,
 * so mwcc emits __sinit_d_a_trs_trap.cpp
 * and its .ctor entry. Defining the destructor out of line makes this TU
 * emit the vtable and the RTTI chain; the manifest licenses them as
 * deadstrip-data at their ROM homes.
 *
 * `#pragma defer_codegen off` makes source order the emission order, so the
 * file runs in ROM order, destructor first.
 *
 * deslop leftovers:
 * - The ROM re-reads the loaded KCL from filePtr rather than keeping
 *   dBgW_Kc::LoadFile's return.
 * - The dispatch table is a pointer-to-member of daTrsTrap_c itself. An
 *   earlier draft bound it to an opaque forward-declared class on the theory
 *   that a polymorphic receiver changes the {ptr, adj} record shape; that is
 *   false here -- under 2004/b56 the real class gives byte-identical bodies
 *   and relocation records.
 * - The four state bodies are members (the dispatch table's PMF records
 *   need member functions). Three take N64's names for the same objects
 *   (bhv_merry_go_round_loop, bhv_haunted_bookshelf_loop,
 *   bhv_bbh_tilting_trap_platform_loop); the staircase's is coined to
 *   match. So are the model
 *   matrix refresh and the merry-go-round occupancy test. The collision
 *   matrix refresh, the settle step and the book-switch callback keep the C
 *   linkage they matched with as separate files; they take the daTrsTrap_c
 *   and read its members.
 * - The trapdoor state adds mAngVelX to mAngle.x with a plain `+=`. An
 *   earlier draft spelled it through a `(long long)(int)&mAngle.x` launder on
 *   the claim that the member form changes codegen; re-measured, it
 *   reproduces, and retiring the launder renumbers this TU's @NNN locals
 *   (re-keyed in config/tu_manifest.d/ov063/daTrsTrap_c.json).
 * - Behavior names mStateTimer directly at both sites (TRAP-2709
 *   experiment: unified spelling matches).
 * - The trap stores its uniqueID in the spawned BOOK_SWITCH's
 *   daBook_c::mLinkedActorID. +0x154 here has no recovered reader. No
 *   g_profile_* rows live here.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_trs_trap_AssetId {
    ASSET_TH_HONDANA_BMD = 0x06bb,
    ASSET_TH_HONDANA_KCL = 0x06bc,
    ASSET_TH_KAIDAN_BMD = 0x06bd,
    ASSET_TH_KAIDAN_KCL = 0x06be,
    ASSET_TH_MERY_GO_BMD = 0x06c1,
    ASSET_TH_MERY_GO_KCL = 0x06c2,
    ASSET_TH_TRAP_BMD = 0x06c3,
    ASSET_TH_TRAP_KCL = 0x06c4
};

#include "CLPS.h"
#include "common.h"
#include "daTrsTrap_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Sound.h"
#include "daBook_c.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Actor id, from symbols/actor_debug_names.tsv. */
#define ACTOR_BOOK_SWITCH 0xd5

/* daTrsTrap_c::mState for a staircase step. */
#define STAIRS_STATE_START 0
#define STAIRS_STATE_RISE 1
#define STAIRS_STATE_SETTLE 2
#define STAIRS_STATE_CHIME 3
#define STAIRS_STATE_DONE 4

/* daTrsTrap_c::mIndex, the trap kind: its index into sTrsTrapStates. */
#define TRAP_STAIRCASE 0
#define TRAP_TILTING 1
#define TRAP_BOOKSHELF 2
#define TRAP_MERRY_GO_ROUND 3

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_KAIDAN 65

/* CLPS.h forward-declares the block; these two tables are the plain 8-word
   layout every overlay uses. */

#pragma defer_codegen off

/* The per-trap resource rows, indexed by mIndex: the model handle, the
   collision-mesh handle, the CLPS block, and the bookshelf's six book-switch
   spawn offsets (x/y pairs). */
extern SharedFilePtr *const sTrapModelFiles[4];
extern SharedFilePtr *const sTrapCollisionFiles[4];
CLPS_Block sThTrapClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 5, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThMeryGoClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 11, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThKaidanClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThHondanaClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 4, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block sThUnusedClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 12, CLPS_NO_VIEW, 0, CLPS_CAMERA_PASS_THROUGH), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};
CLPS_Block *sTrapClpsBlocks[4] = {&sThKaidanClpsBlock, &sThTrapClpsBlock,
                                      &sThHondanaClpsBlock, &sThMeryGoClpsBlock};
s32 sBookSwitchSpawnOffsets[6] = {0x00002000, 0x000d4000, 0x00055000,
                              0x00043000, 0xfff83000, 0x0008e000};

/* The four dispatch records, bound to this trap's own class (see above).
   Defined at the bottom of this file. */
typedef void (daTrsTrap_c::*PMF)();
extern PMF sTrsTrapStates[];

/* --------------------------------------------------------------------------
 * The one file-scope extern "C" region.
 * ------------------------------------------------------------------------ */
extern "C" {
/* Staircase settle offsets, one signed byte per frame 0..3. */
extern const signed char sStaircaseSettleOffsets[4] = {-8, 8, -4, 4};
/* Staircase rise limits, indexed by mStepIndex. */
extern const int sStaircaseStepLimits[3] = {200, 400, 600};
}
u8 IsAreaShowing(int idx);

/* InitResources tests the profile's actor id as a 0/1 value. */
static inline int IsActorType(u16 actorType, int id) {
    return actorType == id;
}

daTrsTrap_c::~daTrsTrap_c() {}

/* The model matrix: position (>> 3) and the three angles, into
   mModel.mat4x3 at 0xf0. Called from Behavior. */
void daTrsTrap_c::UpdateModelTransform() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, 3);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
}

/* The collision matrix mClsnMat from position and angles, then the moving
   mesh follows it. Called from InitResources and Behavior. */
void daTrsTrap_c::UpdateClsnMatrix() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mClsnMat = gScratchMtx;
    mMovingMeshCollider.Transform(mClsnMat, mAngle.y);
}

/* Staircase settle: frames 0..3 nudge mPos.y by the signed table entry
   (<< 12); any later frame reports done. */
int daTrsTrap_c::SettleStaircase(int frame) {
    if ((unsigned int)frame > 3 || (short)frame < 0)
        return 1;
    mPos.y += sStaircaseSettleOffsets[frame] << 12;
    return 0;
}

/* Merry-go-round state: spins by mAngVelY while mState is 0, keeps the
   occupancy flag and the looping sound going. */
void daTrsTrap_c::UpdateMerryGoRound() {
    short *t;
    if (mState != 0) {
        mAngVelY = 0;
        return;
    }
    mAngVelY = 0x80;
    t = &mAngle.y;
    *t = (*t + mAngVelY);
    UpdateOccupiedFlag();
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_TURNTABLE, mCamSpacePos, 0);
}

/* Merry-go-round occupancy. The first call only latches mInitLatch; after
   that mOccupiedFlag is set while a rider stands on the mesh or the area is
   showing. */
void daTrsTrap_c::UpdateOccupiedFlag() {
    if (mInitLatch == 0) {
        mInitLatch += 1;
        return;
    }
    if (mStandingActor != 0 || IsAreaShowing(mAreaId)) {
        mOccupiedFlag = 1;
    } else {
        mOccupiedFlag = 0;
    }
}

/* Bookshelf state. Hidden (mVisible clear) once the player is past the
   wall; state 0 waits for all three book-switches, 1 plays the secret chime,
   2 slides the shelf, 3 finishes the chime and removes the shelf. */
void daTrsTrap_c::UpdateBookshelf() {
    Vector3 pp;
    dActor_c *p;

    mAreaId = ~0;
    if (IsAreaShowing(mSavedAreaId) == 0) {
        mBookFlags = 0;
        mAreaId = mSavedAreaId;
        return;
    }
    p = (dActor_c *)ClosestPlayer();
    {
        int *q = &p->mPos.x;
        pp.x = q[0];
        pp.y = q[1];
        pp.z = q[2];
    }
    if (pp.x >= -FX32_CONST(1500))
        mVisible = 0;
    else
        mVisible = 1;

    switch (mState) {
    case BOOKSHELF_STATE_WAIT_BOOKS:
        if ((mBookFlags & BOOKSHELF_FLAG_PLAYER_NEAR) == 0 && Vec3_Dist(&mPos, &pp) < FX32_CONST(800)) {
            short a = Vec3_HorzAngle(&mPos, &pp);
            if (a <= -DEG(157.5) || a >= DEG(157.5))
                mBookFlags |= BOOKSHELF_FLAG_PLAYER_NEAR;
        }
        {
            u8 m = mBookFlags & BOOKSHELF_BOOKS_MASK;
            if (m == BOOKSHELF_BOOKS_ALL) {
                mState = BOOKSHELF_STATE_OPEN_CHIME;
                return;
            }
            if (m == 1)
                return;
            if (m == 3)
                return;
            mBookFlags &= BOOKSHELF_FLAG_PLAYER_NEAR;
        }
        return;
    case BOOKSHELF_STATE_OPEN_CHIME: {
        u16 t = mStateTimer;
        if (t > 0x64) {
            mState = BOOKSHELF_STATE_SLIDE;
            return;
        }
        if (t < 0x1e)
            return;
        Sound::PlaySecretSound(this, &mSoundTimer);
    }
        return;
    case BOOKSHELF_STATE_SLIDE:
        mPos.x += FX32_CONST(5);
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
        Sound::PlaySecretSound(this, &mSoundTimer);
        if (mStateTimer > 101)
            mState = BOOKSHELF_STATE_WAIT_CHIME_END;
        return;
    case BOOKSHELF_STATE_WAIT_CHIME_END:
        if (Sound::PlaySecretSound(this, &mSoundTimer) == 0)
            return;
        MarkForDestruction();
        return;
    }
}

/* Book-switch callback: ORs switch bit m into mBookFlags, then the right or
   wrong chime -- the order is 1, then 1|2, then all three. */
void daTrsTrap_c::OnBookSwitch(int m) {
    mBookFlags |= m;
    unsigned char v = mBookFlags & BOOKSHELF_BOOKS_MASK;
    if (v != 1 && v != 3 && v != BOOKSHELF_BOOKS_ALL) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        return;
    }
    Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
}

/* Trapdoor state. While an actor stands on it, mAngVelX tilts toward the
   rider's z offset; with nobody on it the door swings back and stops at
   level. The tilt is applied twice in the standing case, as in the ROM. */
void daTrsTrap_c::UpdateTiltingTrap() {
    if (mStandingActor != 0) {
        mAngVelX = (s16)((mStandingActor->mPos.z - mPos.z) >> 0xc);
        mAngle.x += mAngVelX;
    } else {
        int a = mAngle.x;
        if (a < 0)
            a = -a;
        if (a < 0xbb8 || mStateTimer > 15) {
            int v;
            mAngVelX = 0;
            v = mAngle.x;
            if (v > 0) {
                if (v < 0xc8)
                    mAngle.x = 0;
                else
                    mAngVelX = -0xc8;
            } else {
                if (v > -0xc8)
                    mAngle.x = 0;
                else
                    mAngVelX = 0xc8;
            }
        }
    }
    mAngle.x += mAngVelX;
}

/* Staircase rise state. Waits until the master step (or this one, for the
   master) is released; then rises 8 per frame to this step's limit, settles
   through SettleStaircase, and the last step plays the secret chime. */
void daTrsTrap_c::UpdateStaircase() {
    int limit;
    daTrsTrap_c *other;

    limit = sStaircaseStepLimits[mStepIndex];
    other = (daTrsTrap_c *)dActor_c::FindWithID(mParentUniqueID);
    if (other != 0) {
        if (other->mTriggered == 0)
            return;
        mVisible = 1;
    } else {
        if (mTriggered == 0)
            return;
        mVisible = 1;
    }

    switch (mState) {
    case STAIRS_STATE_START:
        mPos.y = mHomePos.y;
        mRiseProgress = 0;
        mState++;
        /* fallthrough */
    case STAIRS_STATE_RISE:
        mPos.y += FX32_CONST(8);
        mRiseProgress += 8;
        mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_MOVE, mCamSpacePos, 0);
        if (mRiseProgress <= limit)
            return;
        mRiseProgress = limit;
        mPos.y = mHomePos.y + (limit << 12);
        mState++;
        return;
    case STAIRS_STATE_SETTLE:
        if (mStateTimer == 0)
            Sound::PlayBank3(NCS_SE_SCT_WOODHIT, mCamSpacePos);
        if (SettleStaircase(mStateTimer) != 0)
            mState++;
        return;
    case STAIRS_STATE_CHIME:
        if (mStepIndex == 2) {
            if (Sound::PlaySecretSound(this, &mSoundTimer) != 0)
                mState++;
        } else {
            mState++;
        }
        return;
    case STAIRS_STATE_DONE:
    default:
        return;
    }
}

/* Vtable slot 3. Unhooks the moving mesh and releases this trap's model and
 * collision rows. */
int daTrsTrap_c::CleanupResources() {
    mMovingMeshCollider.Disable();
    sTrapModelFiles[mIndex]->Release();
    sTrapCollisionFiles[mIndex]->Release();
    return 1;
}

void daTrsTrap_c::OnPendingDestroy() {}

/* Vtable slot 9. Draws the model unless this trap is parked invisible (an
 * untriggered step, or the bookshelf while the player is past the wall). */
int daTrsTrap_c::Render() {
    if (mVisible == 0)
        return 1;
    mModel.Render(0);
    return 1;
}

/* Vtable slot 6. One call through this trap's state body every frame, then
 * the model/collision refresh and the standing-actor clear. mStateTimer
 * counts frames in the state and restarts whenever the body moves on. */
int daTrsTrap_c::Behavior() {
    unsigned char before = mState;
    int idx = mIndex;
    (this->*sTrsTrapStates[idx])();
    /* Count frames in state; restart on transition. */
    mStateTimer++;
    if (before != mState) {
        mStateTimer = 0;
    }
    UpdateModelTransform();
    UpdateClsnMatrix();
    mStandingActor = 0;
    return 1;
}

/* Vtable slot 0. KAIDAN's master step (step index 0) drops into place and
 * spawns fellow steps 1 and 2; every trap then snapshots its home position,
 * loads its model/collision row, seats the moving-mesh collider with the
 * UpdatePosAndAngs callback, and -- for the bookshelf -- spawns its three
 * book-switches along the offset table.
 *
 * Two shapes in the spawn loop's preheader are load-bearing for the byte
 * match, not style (notes/mwccarm-codegen.md 6v):
 *   - the offset table is referenced by SYMBOL at the use site, never through
 *     a named local. Naming it fixes its colour but makes LICM hoist it to the
 *     front of the preheader; unnamed, LICM hoists it in first-use order and
 *     lands it where the ROM has it.
 *   - v16's three fields are written x, y, z in that order; any other order
 *     swaps the two strh at +0x2a0/+0x2a4. */
int daTrsTrap_c::InitResources() {
    u16 actorType;
    u32 param;
    s32 dx;
    int i;
    int bit;
    Vector3 pos;
    void *sp;

    param = param1;
    mStepIndex = (param >> 8) & 3;
    mParentUniqueID = 0;
    mVisible = 1;
    actorType = actorID;
    if (IsActorType(actorType, 0x41)) {
        mIndex = TRAP_STAIRCASE;
        if (mStepIndex == 0) {
            bit = param1 & 1;
            dx = (bit ^ 1) * FX32_CONST(200);
            if (bit)
                mVisible = 0;
            mPos.y = mPos.y - FX32_CONST(600) + dx;
            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            for (i = 1; i <= 2; i++) {
                pos.z -= FX32_CONST(200);
                pos.y += dx;
                sp = dActor_c::Spawn(ACTOR_KAIDAN, 0x100 * i, pos, 0, mAreaId, -1);
                ((daTrsTrap_c *)sp)->mParentUniqueID = uniqueID;
                ((daTrsTrap_c *)sp)->mVisible = mVisible;
            }
        }
    } else if (IsActorType(actorType, 0xa0)) {
        mIndex = TRAP_TILTING;
    } else if (IsActorType(actorType, 0x9e)) {
        mIndex = TRAP_BOOKSHELF;
    } else {
        mIndex = TRAP_MERRY_GO_ROUND;
    }

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mState = 0;
    mStandingActor = 0;
    mInitLatch = 0;
    mOccupiedFlag = 0;
    mUnusedFlag = 0;
    mTriggered = 0;
    mSoundHandle = 0;
    mSoundTimer = 0;

    dBgW_Kc::LoadFile(*sTrapCollisionFiles[mIndex]);
    if (mModel.SetFile(dExtSimpleModel_c::LoadFile(*sTrapModelFiles[mIndex]), 1, -1) == 0)
        return 0;

    UpdateClsnMatrix();

    {
        int m = mIndex;
        if (m == 3) {
            mMovingMeshCollider.SetFile((KCL_File *)(sTrapCollisionFiles[m]->filePtr), mClsnMat,
                                        FX32_CONST(1.0), mAngle.y, *(sTrapClpsBlocks[m]));
        } else {
            mMovingMeshCollider.SetFile((KCL_File *)(sTrapCollisionFiles[m]->filePtr), mClsnMat,
                                        0x199, mAngle.y, *(sTrapClpsBlocks[m]));
        }
    }

    mMovingMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMovingMeshCollider.SetStoodOnCallback(&daTrsTrap_c::OnMeshClsnTouch);
    mMovingMeshCollider.Enable(this);

    if (mIndex == TRAP_BOOKSHELF) {
        Vector3 base;
        Vector3_16 v16;
        int j, even, odd, actorId, neg1;
        base.x = mHomePos.x;
        base.y = mHomePos.y;
        j = 0;
        base.z = mHomePos.z;
        v16.x = 0;
        even = j;
        v16.y = -0x8000;
        v16.z = 0;
        odd = 1;
        actorId = ACTOR_BOOK_SWITCH;
        neg1 = -1;
        for (; j < 3; j++) {
            base.x = mHomePos.x - sBookSwitchSpawnOffsets[even];
            base.y = mHomePos.y + sBookSwitchSpawnOffsets[odd];
            base.z = mHomePos.z - FX32_CONST(180);
            sp = dActor_c::Spawn(actorId, j, base, &v16, mAreaId, neg1);
            ((daBook_c *)sp)->mLinkedActorID = uniqueID;
            even += 2;
            odd += 2;
        }
        mSavedAreaId = mAreaId;
    }
    mBookFlags = 0;
    mAngVelX = 0;
    mAngVelY = 0;
    mAngVelZ = 0;
    return 1;
}

/* Source order is construction order: the eight file handles first (the two
 * resource tables sTrapModelFiles/sTrapCollisionFiles index them per variant), then the
 * dispatch records. __sinit_d_a_trs_trap.cpp emits the constructions, the
 * destructor registrations and the record copies; the registration nodes are
 * compiler temporaries. */
extern ModelFile gThKaidanModelFile;
extern ModelFile gThTrapModelFile;
extern ModelFile gThHondanaModelFile;
extern ModelFile gThMeryGoModelFile;
extern ClsnFile gThKaidanCollisionFile;
extern ClsnFile gThTrapCollisionFile;
extern ClsnFile gThHondanaCollisionFile;
extern ClsnFile gThMeryGoCollisionFile;
extern SharedFilePtr *const sTrapModelFiles[4] = {
    &gThKaidanModelFile,
    &gThTrapModelFile,
    &gThHondanaModelFile,
    &gThMeryGoModelFile,
};
extern SharedFilePtr *const sTrapCollisionFiles[4] = {
    &gThKaidanCollisionFile,
    &gThTrapCollisionFile,
    &gThHondanaCollisionFile,
    &gThMeryGoCollisionFile,
};
ModelFile gThHondanaModelFile(ASSET_TH_HONDANA_BMD);
ModelFile gThKaidanModelFile(ASSET_TH_KAIDAN_BMD);
ModelFile gThMeryGoModelFile(ASSET_TH_MERY_GO_BMD);
ModelFile gThTrapModelFile(ASSET_TH_TRAP_BMD);
ClsnFile gThHondanaCollisionFile(ASSET_TH_HONDANA_KCL);
ClsnFile gThKaidanCollisionFile(ASSET_TH_KAIDAN_KCL);
ClsnFile gThMeryGoCollisionFile(ASSET_TH_MERY_GO_KCL);
ClsnFile gThTrapCollisionFile(ASSET_TH_TRAP_KCL);

PMF sTrsTrapStates[] = {
    &daTrsTrap_c::UpdateStaircase,
    &daTrsTrap_c::UpdateTiltingTrap,
    &daTrsTrap_c::UpdateBookshelf,
    &daTrsTrap_c::UpdateMerryGoRound,
};
