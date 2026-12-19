enum d_a_obj_c1_trap_AssetId { ASSET_C1_TRAP_BMD = 0x05af, ASSET_C1_TRAP_KCL = 0x05b0 };

#include "game/actors/object/castle_trap.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define C1_TRAP_KIND_PARAM_MASK 0xff
#define C1_TRAP_KIND_SPAWNER 0xff
#define C1_TRAP_KIND_FLIPPED 1
#define C1_TRAP_DOOR_OFFSET 349
#define C1_TRAP_HINGE_RADIUS 5
#define C1_TRAP_OPEN_SPEED_START DEG(5.625)
#define C1_TRAP_OPEN_DECEL DEG(1.40625)
#define C1_TRAP_OPEN_LIMIT 0x3d00
#define C1_TRAP_HELD_OPEN_ANGLE DEG(84.375)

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

extern CLPS_Block sObjC1TrapClps;
extern ModelFile gC1TrapModelFile;
extern ClsnFile gC1TrapCollisionFile;
extern TrapStateRec sC1TrapStates;

enum daObjC1_Trap_c_State {
    C1_TRAP_STATE_CLOSED = 0,
    C1_TRAP_STATE_OPENING = 1,
    C1_TRAP_STATE_OPEN = 2,
    C1_TRAP_STATE_CLOSING = 3,
    C1_TRAP_STATE_HELD_OPEN = 4,
};

daObjC1_Trap_c *daObjC1_Trap_c_classInit() {
    return new daObjC1_Trap_c();
}

extern "C" SpawnInfo<daObjC1_Trap_c> g_profile_C1_TRAP = {
    daObjC1_Trap_c_classInit, 0x0024, 0x0143, 0, 0, 0x001f4000, 0, 0};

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

ModelFile gC1TrapModelFile(ASSET_C1_TRAP_BMD);
ClsnFile gC1TrapCollisionFile(ASSET_C1_TRAP_KCL);
TrapStateRec sC1TrapStates = {
    &daObjC1_Trap_c::StateClosed,  &daObjC1_Trap_c::StateOpening,  &daObjC1_Trap_c::StateOpen,
    &daObjC1_Trap_c::StateClosing, &daObjC1_Trap_c::StateHeldOpen,
};
