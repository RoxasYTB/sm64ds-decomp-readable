//cpp
/* Production translation unit for ov022/daObjFl_Ring_c, hand-curated.
 * 9 function(s).
 *
 * FL_RING, the fire ring of Lethal Lava Land (ov022): a dBgActor_c that turns
 * about Y at a rate kept in its own Z channel (mPrevAngle.z). It starts at
 * -0x100 per frame (or the placement's Z angle); a trigger
 * slows it to 0 and holds it there while a 0x96 frame cooldown runs, during which it spawns actor 0xf3 (OBJ_VOLCANO_CANNON,
 * daObj_volcanoCannon_c) whenever it is on screen and its spawn guard has run
 * down. Then the rate returns to -0x100.
 *
 * NAME: daObjFl_Ring_c is the cartridge's RTTI spelling -- _ZTS at ov022
 * _ZTS14daObjFl_Ring_c is the byte string "14daObjFl_Ring_c", and _ZTI
 * reads [__si_class_type_info+8, that string, _ZTI10dBgActor_c].
 *
 * The destructor is the key function, so this TU also emits _ZTV14daObjFl_Ring_c,
 * _ZTI14daObjFl_Ring_c and _ZTS14daObjFl_Ring_c as vague linkage, alongside the
 * inherited bases' RTTI records. Every one of them has a configured ROM home,
 * so all of them license as deadstrip-data and the object isolates cleanly. The destructor is declared and defined inline and empty in the class
 * header (see that file for why), so there is no destructor text here.
 *
 * Function order is the reverse of the ROM's: mwccarm 2004/b56 emits one .text
 * section per function in the reverse of source order, so the highest-address
 * ROM function is written first. Do not reorder. The compiler places the D1/D0
 * pair on its own.
 *
 * Notes:
 * - The three pointers this class's file table holds: gFlRingModelFile,
 *   gFlRingCollisionFile and sFlRingClpsBlock. The two handles
 *   are this TU's own .bss, defined at the bottom; the CLPS block is
 *   ov064's.
 * - The run ends with the trigger helper OnStoodOn, the collision callback
 *   StoodOnCallback that InitResources installs, and the registry factory
 *   daObjFl_Ring_c_classInit.
 * - g_profile_FL_RING, the registry row that names that factory, is ov022
 * data and lives outside this TU.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjFl_Ring_c_AssetId { ASSET_FL_RING_BMD = 0x060e, ASSET_FL_RING_KCL = 0x060f };

#include "SpawnInfo.h"
#include "daObjFl_Ring_c.h"
#include "SharedFilePtr.h"
#include "daObj_volcanoCannon_c.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES 150

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_FL_RING_CLSN_SCALE 0x199
#define OBJ_FL_RING_SPIN_DIV 0xf /* ApproachAngle divisor of the spin speed */
#define OBJ_FL_RING_SPIN_MAX_STEP 0x30 /* its largest step per frame, angle units */
#define OBJ_FL_RING_SPIN_MIN_STEP 2 /* its smallest step per frame */
#define OBJ_FL_RING_SPAWN_GUARD_FRAMES 2 /* mSpawnGuard after a spawn */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjFl_Ring_c_ActorId {
    ACTOR_OBJ_VOLCANO_CANNON = 243,
};

/* This class's own file table, ov022 .data: the model and
 * collision SharedFilePtrs (ov022, defined at
 * the bottom of this file) and the CLPS block SetFile is handed (ov064). */
struct daObjFl_Ring_c_Files {
    SharedFilePtr *mModelFile;
    SharedFilePtr *mClsnFile;
    CLPS_Block *mClps;
};

extern daObjFl_Ring_c_Files sFlRingFiles;
extern ModelFile gFlRingModelFile;
extern ClsnFile gFlRingCollisionFile;

extern "C" {
/* local extern: d_bg_w.cpp defines these and no header declares them. */
}

/* dActor_c::mFlags bit 0x08 is written by the framework while the actor is
 * off screen. This int-returning predicate is what makes the ROM
 * materialize 0/1 before testing it. */
static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

/* Reconstructed source-style name: SM64DS proves daObjFl_Ring_c through RTTI,
 * allocation size, vtable identity, and the FL_RING registry profile; later
 * EAD lineage supplies classInit. Exact original spelling is not preserved.
 * Historical alias: VolcanoRing_Spawn.
 *
 * `new daObjFl_Ring_c` is the whole sequence the loose factory spelled by
 * hand: fBase_c::operator new(0x328), dBgActor_c's base constructor, then the
 * vptr store. */
daObjFl_Ring_c *daObjFl_Ring_c_classInit(void) {
    return new daObjFl_Ring_c;
}

/* The collision callback InitResources installs in mMeshCollider's slot. The
 * slot passes three arguments; the trigger helper wants the last two.
 * long_calls keeps the pooled absolute tail call. */
#pragma push
#pragma long_calls on
void daObjFl_Ring_c::StoodOnCallback(dBgW *collider, daObjFl_Ring_c *self, dActor_c *other) {
    self->OnStoodOn(other);
}
#pragma pop

/* Something touched the ring: raise mTriggered, which the next Behavior
 * reads once and clears. */
void daObjFl_Ring_c::OnStoodOn(dActor_c *other) {
    mTriggered = 1;
}

s32 daObjFl_Ring_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(*sFlRingFiles.mModelFile);
    mModel.SetFile(f, 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();

    KCL_File *k = dBgW_Kc::LoadFile(*sFlRingFiles.mClsnFile);
    mMeshCollider.SetFile(k, mClsnMat, OBJ_FL_RING_CLSN_SCALE, mAngle.y, *sFlRingFiles.mClps);

    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.SetStoodOnCallback((::StoodOnCallback)StoodOnCallback);

    /* The ring's own Z channel carries its spin rate, not an angle: it rests
       at -0x100 per frame unless the map row gave it one. */
    mPrevAngle.z = -DEG(1.40625);
    if (mAngle.z != 0)
        mPrevAngle.z = mAngle.z;
    return 1;
}

s32 daObjFl_Ring_c::Behavior() {
    switch (mState) {
    case 0:
        /* Turning: once the cooldown is spent and mTriggered is set, slow
           the spin to 0. */
        if (DecIfAbove0_Short(&mCooldown) != 0)
            break;
        if (mTriggered == 0)
            break;
        if (ApproachAngle(&mPrevAngle.z, 0, OBJ_FL_RING_SPIN_DIV, OBJ_FL_RING_SPIN_MAX_STEP, OBJ_FL_RING_SPIN_MIN_STEP) != 0)
            break;
        mCooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
        mState = 1;
        Sound::PlayBank3(NCS_SE_SCT_VOLCANO, mCamSpacePos);
        break;

    case 1:
        /* Stopped: spawn while the cooldown runs, then spin back up. */
        if (DecIfAbove0_Short(&mCooldown) == 0) {
            if (ApproachAngle(&mPrevAngle.z, -DEG(1.40625), OBJ_FL_RING_SPIN_DIV, OBJ_FL_RING_SPIN_MAX_STEP, OBJ_FL_RING_SPIN_MIN_STEP) != 0)
                break;
            mCooldown = OBJ_FL_RING_BEHAVIOR_COOLDOWN_FRAMES;
            mState = 0;
            break;
        }
        if (IsOffScreen(this))
            break;
        if (DecIfAbove0_Byte(&mSpawnGuard) != 0)
            break;
        {
            /* A Vector3 v emits ~Vector3, which drags dBgActor_c's D2 and this class's RTTI into the TU (measured). */
            int v[3];
            daObj_volcanoCannon_c *s;
            v[0] = mPos.x;
            v[1] = mPos.y;
            v[2] = mPos.z;
            v[1] = mPos.y + FX32_CONST(500);
            s = (daObj_volcanoCannon_c *)dActor_c::Spawn(ACTOR_OBJ_VOLCANO_CANNON, 0, *(Vector3 *)v, 0, mAreaId, -1);
            s->mSpawner = this;
            s->mKillPosY = mPos.y;
            mSpawnCount++;
            mSpawnGuard = OBJ_FL_RING_SPAWN_GUARD_FRAMES;
        }
        break;
    }

    mPrevAngle.y += mPrevAngle.z;
    mAngle.y = mPrevAngle.y;

    mMeshCollider.SetClipRadius(FX32_CONST(1920));
    mMeshCollider.SetClipOffsetY(FX32_ONE);
    UpdateModelPosAndRotY();
    if (IsClsnInRange(FX32_CONST(1920), FX32_ONE) != 0)
        UpdateClsnPosAndRot();

    mTriggered = 0;
    return 1;
}

s32 daObjFl_Ring_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjFl_Ring_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    sFlRingFiles.mModelFile->Release();
    sFlRingFiles.mClsnFile->Release();
    return 1;
}

/* Source order is construction order: model file 1550, collision file 1551.
 * __sinit_d_a_obj_fl_ring.cpp emits both constructions and registers the
 * destructors; the registration nodes are compiler temporaries. */
ModelFile gFlRingModelFile(ASSET_FL_RING_BMD);
ClsnFile gFlRingCollisionFile(ASSET_FL_RING_KCL);

extern "C" SpawnInfo<daObjFl_Ring_c> g_profile_FL_RING = {
    daObjFl_Ring_c_classInit, 71, 279, 0x00000002, 0x00000000, 0x00780000, 0x02000000, 0x00000000};

/* This class's own file table: the two SharedFilePtrs constructed below and
 * the ov064 collision-property block the mesh collider is handed. */
extern "C" u32 sFlRingClpsBlock[];

daObjFl_Ring_c_Files sFlRingFiles = {
    &gFlRingModelFile,
    &gFlRingCollisionFile,
    (CLPS_Block *)sFlRingClpsBlock,
};
