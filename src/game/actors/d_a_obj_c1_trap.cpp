//cpp
/* Production translation unit for ov010/daObjC1_Trap_c.
 *
 * Castle trap doors (profile C1_TRAP / TRAP(36)). ov010 also LIGHT_BEAM /
 * PEACH_PAINTING / ROTATING_COG_BIG. RTTI _ZTI14daObjC1_Trap_c names
 * daObjC1_Trap_c as a direct dBgActor_c subclass; ugly RTTI name is final.
 *
 * The seventeen functions are defined in reverse ROM order because mwccarm
 * emits ordinary function sections in reverse source order. InitResources is
 * the class's out-of-line key function; its vtable references the inline
 * destructor in daObjC1_Trap_c.h, which makes the compiler emit retail's D1
 * then D0 pair without a D2 or a forcing helper.
 *
 * What stays, and why:
 * - InitResources adds to mAngle.y through a pointer local (plain
 *   `mAngle.y += 0x8000` CSE/size-DIFFs)
 * - gC1TrapModelFile / gC1TrapCollisionFile are this file's resource handles;
 *   sC1TrapStates is the state record the compiler copies into .bss;
 *   sObjC1TrapClps is CLPS
 * - StoodOnCallback three-argument C ABI collider adapter
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_c1_trap_AssetId { ASSET_C1_TRAP_BMD = 0x05af, ASSET_C1_TRAP_KCL = 0x05b0 };

#include "daObjC1_Trap_c.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

#define C1_TRAP_KIND_PARAM_MASK 0xff /* param1 low byte: the kind of trap piece */
#define C1_TRAP_KIND_SPAWNER 0xff /* low byte of param1 of the spawner, which creates the two doors */
#define C1_TRAP_KIND_FLIPPED 1 /* low byte of param1 of the door that is turned half a turn */
#define C1_TRAP_DOOR_OFFSET 349 /* units from the spawner to each door, sideways */
#define C1_TRAP_HINGE_RADIUS 5 /* units: sin of the open angle times this shifts the model off its hinge */
#define C1_TRAP_OPEN_SPEED_START DEG(5.625) /* mOpenSpeed when it starts to open */
#define C1_TRAP_OPEN_DECEL DEG(1.40625) /* mOpenSpeed lost per frame while opening */
#define C1_TRAP_OPEN_LIMIT 0x3d00 /* mAngle.z stops at minus this when open, angle units (about 86 degrees) */
#define C1_TRAP_HELD_OPEN_ANGLE DEG(84.375) /* mAngle.z, negated, while it is held open */

/* Actor IDs, named after the ROM debug name of their profile. */
enum d_a_obj_c1_trap_ActorId {
    ACTOR_C1_TRAP = 36,
    ACTOR_PLAYER = 191,
};

typedef void (daObjC1_Trap_c::*TrapState)();

struct TrapStateRec {
    TrapState state0;
    TrapState state1;
    TrapState state2;
    TrapState state3;
    TrapState state4;
};

/* The block the door's mesh collider takes. CLPS.h keeps CLPS_Block opaque:
   an eight-byte header whose halfword at +4 is the entry stride, then one
   eight-byte CLPS per collider class. */

extern CLPS_Block sObjC1TrapClps;
extern ModelFile gC1TrapModelFile;
extern ClsnFile gC1TrapCollisionFile;
extern TrapStateRec sC1TrapStates;

/* mState: the handler of sC1TrapStates Behavior runs. */
enum daObjC1_Trap_c_State {
    C1_TRAP_STATE_CLOSED = 0,
    C1_TRAP_STATE_OPENING = 1,
    C1_TRAP_STATE_OPEN = 2,
    C1_TRAP_STATE_CLOSING = 3,
    C1_TRAP_STATE_HELD_OPEN = 4,
};

/* Reconstructed source-style name: SM64DS proves daObjC1_Trap_c through RTTI,
 * allocation size, vtable identity, and the C1_TRAP registry profile;
 * later EAD lineage supplies classInit. Exact original spelling is not
 * preserved. Historical alias: Trap_Spawn.
 *
 * Every instruction the cartridge has here falls out of the one `new`.
 * The header's inline operator new keeps the allocation on fBase_c::operator
 * new; without it the call relocates to the unavailable global `_Znwm`. */
daObjC1_Trap_c *daObjC1_Trap_c_classInit() {
    return new daObjC1_Trap_c();
}

extern "C" SpawnInfo<daObjC1_Trap_c> g_profile_C1_TRAP = {
    daObjC1_Trap_c_classInit, 0x0024, 0x0143, 0, 0, 0x001f4000, 0, 0};

/*
 * registered directly in InitResources. */
void daObjC1_Trap_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daObjC1_Trap_c *>(owner)->OnCollision(*other);
}

void daObjC1_Trap_c::OnCollision(dActor_c &other) {
    daObjC1_Trap_c *spawner;
    u32 spawnerID;
    Vector3 otherPos;
    Vector3 spawnerPos;
    const Vector3 *otherPosition;
    const Vector3 *spawnerPosition;
    s16 angle;
    s16 relativeAngle;
    s32 distance;
    s16 projection;
    s32 projectedDistance;
    s32 isPlayer;

    if (mState != C1_TRAP_STATE_CLOSED)
        return;
    if (mAngle.z < -DEG(67.5))
        return;
    spawnerID = mSpawnerID;
    if (spawnerID == 0)
        return;
    spawner = (daObjC1_Trap_c *)dActor_c::FindWithID(spawnerID);
    if (!spawner)
        return;
    isPlayer = (other.actorID == ACTOR_PLAYER);
    if (!isPlayer)
        return;

    otherPosition = &other.mPos;
    spawnerPosition = &spawner->mPos;
    otherPos.x = otherPosition->x;
    otherPos.y = otherPosition->y;
    otherPos.z = otherPosition->z;
    spawnerPos.x = spawnerPosition->x;
    spawnerPos.y = spawnerPosition->y;
    spawnerPos.z = spawnerPosition->z;
    angle = Vec3_HorzAngle(&spawnerPos, &otherPos);
    relativeAngle = (angle + spawner->mAngle.y);
    distance = Vec3_HorzDist(&spawnerPos, &otherPos);
    projection = FX_SinIdx((u16)relativeAngle >> 4);
    projectedDistance = FX_MUL(distance, projection);
    if (projectedDistance < FX32_CONST(270))
        spawner->mTrapActive = 1;
}

int daObjC1_Trap_c::InitResources() {
    mTrapActive = 0;
    mSpawnerID = 0;

    if ((param1 & C1_TRAP_KIND_PARAM_MASK) == C1_TRAP_KIND_SPAWNER) {
        Vector3 position;
        int sinAngle;
        int cosAngle;
        int x;
        int y;
        int z;
        daObjC1_Trap_c *spawned;

        mIsSpawner = 1;
        mPlayerDist = 0;

        cosAngle = FX_CosIdx((u16)mAngle.y >> 4);
        sinAngle = FX_SinIdx((u16)mAngle.y >> 4);
        z = mPos.z + sinAngle * C1_TRAP_DOOR_OFFSET;
        x = mPos.x - cosAngle * C1_TRAP_DOOR_OFFSET;
        y = mPos.y;
        position.x = x;
        position.y = y;
        position.z = z;
        spawned = (daObjC1_Trap_c *)dActor_c::Spawn(ACTOR_C1_TRAP, 0, position, &mAngle, mAreaId, -1);
        spawned->mSpawnerID = uniqueID;

        sinAngle = FX_SinIdx((u16)mAngle.y >> 4);
        cosAngle = FX_CosIdx((u16)mAngle.y >> 4);
        z = mPos.z - sinAngle * C1_TRAP_DOOR_OFFSET;
        x = cosAngle * C1_TRAP_DOOR_OFFSET + mPos.x;
        y = mPos.y;
        position.x = x;
        position.y = y;
        position.z = z;
        spawned = (daObjC1_Trap_c *)dActor_c::Spawn(ACTOR_C1_TRAP, 1, position, &mAngle, mAreaId, -1);
        spawned->mSpawnerID = uniqueID;
        return 1;
    }

    mIsSpawner = 0;
    mDoorModel.SetFile(dExtSimpleModel_c::LoadFile(gC1TrapModelFile), 1, -1);
    UpdateModelTransform();
    UpdateCollisionTransform();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gC1TrapCollisionFile), mDoorMat, FX32_CONST(1.0), mAngle.y,
                          sObjC1TrapClps);
    mMeshCollider.SetStoodOnCallback(daObjC1_Trap_c::StoodOnCallback);
    mMeshCollider.Enable(this);
    mOpenSpeed = 0;
    mState = C1_TRAP_STATE_CLOSED;

    if ((param1 & C1_TRAP_KIND_PARAM_MASK) == C1_TRAP_KIND_FLIPPED) {
        mAngle.y += DEG(180);
    }
    return 1;
}

int daObjC1_Trap_c::Behavior() {
    if (mIsSpawner) {
        mPlayerDist = DistToCPlayer();
        return 1;
    }

    TrapState *states = &sC1TrapStates.state0;
    (this->*states[mState])();
    UpdateModelTransform();
    UpdateCollisionTransform();
    return 1;
}

int daObjC1_Trap_c::Render() {
    if (!mIsSpawner)
        mDoorModel.Render(0);
    return 1;
}

int daObjC1_Trap_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    if ((param1 & C1_TRAP_KIND_PARAM_MASK) != C1_TRAP_KIND_SPAWNER) {
        gC1TrapModelFile.Release();
        gC1TrapCollisionFile.Release();
    }
    return 1;
}

void daObjC1_Trap_c::UpdateModelTransform() {
    int sinZ = FX_SinIdx((u16)mAngle.z >> 4);
    int cosY = FX_CosIdx((u16)mAngle.y >> 4);
    int sinY = FX_SinIdx((u16)mAngle.y >> 4);
    int radius = sinZ * C1_TRAP_HINGE_RADIUS;
    int offsetX = FX_MUL(radius, cosY);
    int offsetZ = FX_MUL(radius, sinY);
    int x = (mPos.x - offsetX) >> 3;
    int y = mPos.y >> 3;
    int z = (mPos.z + offsetZ) >> 3;

    Matrix4x3_FromTranslation(&gScratchMtx, x, y, z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    mDoorModel.mat4x3 = gScratchMtx;
}

void daObjC1_Trap_c::UpdateCollisionTransform() {
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    mDoorMat = gScratchMtx;
    mMeshCollider.Transform(mDoorMat, mAngle.y);
}

daObjC1_Trap_c *daObjC1_Trap_c::GetSpawner() {
    if (mSpawnerID == 0) {
        MarkForDestruction();
        return 0;
    }

    daObjC1_Trap_c *spawner = (daObjC1_Trap_c *)dActor_c::FindWithID(mSpawnerID);
    if (!spawner)
        MarkForDestruction();
    return spawner;
}

void daObjC1_Trap_c::StateClosed() {
    daPly_c *player = ClosestPlayer();
    if (!player)
        return;
    if (player->IsEnteringLevel()) {
        mState = C1_TRAP_STATE_HELD_OPEN;
        return;
    }

    mOpenSpeed = C1_TRAP_OPEN_SPEED_START;
    daObjC1_Trap_c *spawner = GetSpawner();
    if (!spawner || !spawner->mTrapActive)
        return;
    mState = C1_TRAP_STATE_OPENING;
    Sound::PlayBank3(NCS_SE_SCT_OTOSHIANA, mCamSpacePos);
}

void daObjC1_Trap_c::StateOpening() {
    daObjC1_Trap_c *spawner = GetSpawner();
    if (!spawner)
        return;

    spawner->mTrapActive = 0;
    mOpenSpeed -= C1_TRAP_OPEN_DECEL;
    mAngle.z += mOpenSpeed;
    if (mAngle.z < -C1_TRAP_OPEN_LIMIT) {
        mAngle.z = -C1_TRAP_OPEN_LIMIT;
        mState = C1_TRAP_STATE_OPEN;
    }
}

void daObjC1_Trap_c::StateOpen() {
    daObjC1_Trap_c *spawner = GetSpawner();
    if (spawner && !spawner->mTrapActive)
        mState = C1_TRAP_STATE_CLOSING;
}

void daObjC1_Trap_c::StateClosing() {
    mAngle.z += DEG(5.625);
    if (mAngle.z > 0) {
        mAngle.z = 0;
        mState = C1_TRAP_STATE_CLOSED;
    }
}

void daObjC1_Trap_c::StateHeldOpen() {
    mAngle.z = -C1_TRAP_HELD_OPEN_ANGLE;
}

/* ROM ordinals 1 and 0 are emitted from the inline destructor and the
 * InitResources-owned vtable: D1, D0. */

/* mwcc copies these descriptors in __sinit_d_a_obj_c1_trap.cpp. */
ModelFile gC1TrapModelFile(ASSET_C1_TRAP_BMD);
ClsnFile gC1TrapCollisionFile(ASSET_C1_TRAP_KCL);
TrapStateRec sC1TrapStates = {
    &daObjC1_Trap_c::StateClosed,  &daObjC1_Trap_c::StateOpening,  &daObjC1_Trap_c::StateOpen,
    &daObjC1_Trap_c::StateClosing, &daObjC1_Trap_c::StateHeldOpen,
};
