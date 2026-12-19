//cpp
/* The rotating fire bar (registry profile FL_KOMA_U),
 * The out-of-line destructor is the key
 * function, so this TU emits _ZTV/_ZTI/_ZTS15daObjFl_KomaU_c: _ZTS is
 * "15daObjFl_KomaU_c" and _ZTI reads
 * [__si_class_type_info, that string, _ZTI10dBgActor_c]. The tree
 * previously called the class RotatingFirebar (coined). #pragma
 * defer_codegen off lays .text down in source order. The last function is
 * the registry factory daObjFl_KomaU_c_classInit,
 * `new daObjFl_KomaU_c()`; the dCcPos_c array's user-declared constructor
 * and destructor are what make the implicit constructor emit the ROM's
 * __cxa_vec_ctor over mColliders.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjFl_KomaU_c_AssetId { ASSET_FL_KOMA_U_BMD = 0x05f7, ASSET_FL_KOMA_U_KCL = 0x05f8 };

#include "CLPS.h"
#include "daObjFl_KomaU_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "daPly_c.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define OBJ_FL_KOMA_U_NUM_COLLIDERS 8

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_FL_KOMA_U_CLSN_SCALE 0x199
#define OBJ_FL_KOMA_U_FLAMES_PER_SIDE 4 /* collider positions on each side of the hub */
#define OBJ_FL_KOMA_U_FLAME_SPACING 0x96000L /* 150 units between flames (long: see the note in the loop) */
#define OBJ_FL_KOMA_U_FLAME_INNER 0x64000L /* the innermost flame is this far from the hub, 100 units */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8


/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjFl_KomaU_c_ActorId {
    ACTOR_PLAYER = 191,
};

#pragma defer_codegen off

struct FileTable {
    SharedFilePtr *model;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern const FileTable sFlKomaUFiles;

daObjFl_KomaU_c::~daObjFl_KomaU_c() {}

s32 daObjFl_KomaU_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sFlKomaUFiles.model->Release();
    sFlKomaUFiles.collision->Release();
    return 1;
}

s32 daObjFl_KomaU_c::Render() {
    mModel.Render(0);
    return 1;
}

/* dActor_c::mFlags bit 0x08 is set by the framework while the actor is off
   screen; actor 0xbf is PLAYER. Int-returning, as the ROM materializes each
   0/1 before testing it. */
static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

s32 daObjFl_KomaU_c::Behavior() {
    mAngle.y -= DEG(1.40625);

    if (IsOffScreen(this)) {
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        return 1;
    }

    UpdateModelPosAndRotY();
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);

    for (int i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++) {
        Vector3 in;
        Vector3 out;
        /* The early in.z store is dead but load-bearing: without it the
           zeroing stores schedule differently. */
        in.z = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        in.x = 0;
        in.y = 0;
        /* Four flames on each side of the hub, 150 units apart, the
           innermost 250 units out. The long spacing is NitroSDK's fx32
           (signed long; the tree's fx.h says int): with an int, the
           multiply is strength-reduced away. */
        in.z = i < OBJ_FL_KOMA_U_FLAMES_PER_SIDE ? (i - OBJ_FL_KOMA_U_FLAMES_PER_SIDE) * OBJ_FL_KOMA_U_FLAME_SPACING - OBJ_FL_KOMA_U_FLAME_INNER : (i - (OBJ_FL_KOMA_U_FLAMES_PER_SIDE - 1)) * OBJ_FL_KOMA_U_FLAME_SPACING + OBJ_FL_KOMA_U_FLAME_INNER;

        MTX_MultVec43(&in, &gScratchMtx, &out);
        VEC_Add(&out, &mPos, &out);

        mColliders[i].pos = out;

        u32 id = mColliders[i].otherOwner;
        if (id != 0) {
            dActor_c *actor = dActor_c::FindWithID(id);
            if (actor != 0 && IsPlayerActor(actor))
                ((daPly_c *)actor)->Burn();
        }

        out.y += FX32_CONST(100);
        mParticleID[0][i] =
            Particle::System::New(mParticleID[0][i], kPtclFireBarA, out.x, out.y, out.z, 0, 0);
        mParticleID[1][i] =
            Particle::System::New(mParticleID[1][i], kPtclFireBarB, out.x, out.y, out.z, 0, 0);

        mColliders[i].Clear();
        mColliders[i].Update();
    }

    if (IsClsnInRange(0, 0) != 0)
        UpdateClsnPosAndRot();
    return 1;
}

s32 daObjFl_KomaU_c::InitResources() {
    int i;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sFlKomaUFiles.model), 1, -1);
    for (i = 0; i < OBJ_FL_KOMA_U_NUM_COLLIDERS; i++)
        mColliders[i].Init(mPos, FX32_CONST(75), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sFlKomaUFiles.collision), mClsnMat, OBJ_FL_KOMA_U_CLSN_SCALE,
                          mAngle.y, *sFlKomaUFiles.clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    return 1;
}

/* Reconstructed source-style name: SM64DS proves daObjFl_KomaU_c through
 * RTTI, allocation size, vtable identity, and the FL_KOMA_U registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: RotatingFirebar_Spawn. */
daObjFl_KomaU_c *daObjFl_KomaU_c_classInit() {
    return new daObjFl_KomaU_c();
}

/* Retail construction order: model 1527, then collision 1528. */
ModelFile gFlKomaUModelFile(ASSET_FL_KOMA_U_BMD);
ClsnFile gFlKomaUCollisionFile(ASSET_FL_KOMA_U_KCL);

CLPS_Block sFlKomaUClpsBlock = {
    CLPS_TAG,
    CLPS_ENTRY_STRIDE,
    0x0001,
    {{CLPS_W0(0, 0, 0, CLPS_NO_VIEW, 0, 0), CLPS_NO_PATH}, CLPS_UNUSED_ENTRY, CLPS_UNUSED_ENTRY},
};

extern const FileTable sFlKomaUFiles = {&gFlKomaUModelFile, &gFlKomaUCollisionFile,
                                              &sFlKomaUClpsBlock};
