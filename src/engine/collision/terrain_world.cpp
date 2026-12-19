#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/collision/terrain_query.h"
#include "engine/collision/surface_params.h"
#include "game/stage/stage_scene.h"
#include "game/actor/game_actor.h"
#include "game/game_decls.h"

extern "C" {
u8 gDefaultClps[0x68];
}
extern int SurfaceInfo_TestFlag0x20(int *clpsWords);

void dBgW_Kc::SetDepthDirMinDot(fx32 value) {
    depthDirMinDot = value;
}

void dBgW_Kc::SetEdgeToleranceShift(int value) {
    if (value < 0)
        value = 0;
    edgeToleranceShift = value;
}

dBgW::dBgW() {
    Reset();
}

dBgW::~dBgW() {}

void dBgW::Reset() {
    owner = 0;
    ownerUniqueID = -1;
    slotIdx = NUM_MESH_COLLIDERS;
    beforeClsnCallback = 0;
    stoodOnCallback = 0;
    clipRadius = -FX32_ONE;
    clipOffsetY = 0;
}

void dBgW::Virtual08() {}

void dBgW::SetActor(dActor_c *actor) {
    if (actor == 0) {
        owner = 0;
        ownerUniqueID = -1;
    } else {
        owner = actor;
        ownerUniqueID = actor->uniqueID;
    }
}

bool dBgCh::ShouldPassThroughImpl(void *unused, const CLPS &surfaceProperties, const dBgCh &query,
                                  bool checkType14) {
    int *clpsWords = (int *)&surfaceProperties;
    bool ruleApplies = false;

    if (SurfaceInfo_TestFlag0x20(clpsWords)) {
        ruleApplies = true;
        if (query.IsDetectingWater() == 0)
            return true;
    }
    if (CLPS_IsToxic(clpsWords)) {
        ruleApplies = true;
        if (query.IsDetectingToxic() == 0)
            return true;
    }
    if (surfaceProperties.IsCameraPassThrough()) {
        ruleApplies = true;
        if (query.IsCameraMode() != 0)
            return true;
    }
    if (surfaceProperties.IsCameraOnly()) {
        ruleApplies = true;
        if (query.IsCameraMode() == 0)
            return true;
    }
    if (surfaceProperties.GetSurfaceType() == SURFACE_TYPE_VANISH_WALL) {
        ruleApplies = true;
        if (query.IsIgnoringVanishSurfaces())
            return true;
    }
    if (checkType14 && surfaceProperties.GetSurfaceType() == 0x14) {
        ruleApplies = true;
        if (query.IsIgnoringType14Walls())
            return true;
    }
    if (!ruleApplies && query.IsDetectingOrdinary() == 0)
        return true;
    return false;
}

int dBgW::DetectClsn(dBgCh_Gnd &ray) {
    return 0;
}

int dBgW::DetectClsn(dBgCh_Lin &ray) {
    return 0;
}

int dBgW::DetectClsn(dBgCh_SphCrr &sphere) {
    return 0;
}

void dBgW::BeforeClsn(dBgPi &res, dActor_c *actor, Vector3 &pos, Vector3_16 *motionAng,
                      Vector3_16 *ang) {
    beforeClsnCallback(*this, actor, res, pos, motionAng, ang);
}

int dBgW::TransformPos(const Vector3 &pos, Vector3 &res) {
    return 0;
}

s16 dBgW::GetAngularVelY() {
    return 0;
}

void dBgW::GetVelocity(Vector3 &res) {
    res.z = 0;
    res.y = res.z;
    res.x = res.y;
}

int dBgW::GetSlotIndex() const {
    return slotIdx;
}

void dBgW::SetSlotIndex(int slot) {
    slotIdx = slot;
}

void dBgW::ClearSlotIndex() {
    slotIdx = NUM_MESH_COLLIDERS;
}

int dBgW::IsEnabled() {
    return slotIdx != NUM_MESH_COLLIDERS;
}

void dBgW::SetBeforeClsnCallback(BeforeClsnCallback callback) {
    beforeClsnCallback = callback;
}

BeforeClsnCallback dBgW::GetBeforeClsnCallback() const {
    return beforeClsnCallback;
}

void dBgW::SetStoodOnCallback(StoodOnCallback callback) {
    stoodOnCallback = callback;
}

StoodOnCallback dBgW::GetStoodOnCallback() const {
    return stoodOnCallback;
}

dActor_c *dBgW::GetActor() const {
    return owner;
}

s32 dBgW::GetActorUniqueID() const {
    return ownerUniqueID;
}

void dBgW::SetClipRadius(fx32 radius) {
    clipRadius = radius;
}

fx32 dBgW::GetClipRadius() const {
    return clipRadius;
}

void dBgW::SetClipOffsetY(fx32 offsetY) {
    clipOffsetY = offsetY;
}

fx32 dBgW::GetClipOffsetY() const {
    return clipOffsetY;
}

void dBgW::UpdatePosWithTransform(dBgW &clsn, dActor_c *clsnActor, dBgPi &res, Vector3 &pos,
                                  Vector3_16 *motionAng, Vector3_16 *ang) {
    Vector3 prevPos;
    prevPos.x = pos.x;
    prevPos.y = pos.y;
    prevPos.z = pos.z;
    if (!clsn.TransformPos(prevPos, pos))
        return;
}

void dBgW::UpdateAngsWithAngularVelY(dBgW &clsn, dActor_c *clsnActor, dBgPi &res, Vector3 &pos,
                                     Vector3_16 *motionAng, Vector3_16 *ang) {
    int angularVelocityY = clsn.GetAngularVelY();
    if (ang)
        ang->y += angularVelocityY;
    if (motionAng)
        motionAng->y += angularVelocityY;
}

void dBgW::UpdatePosAndAngs(dBgW &clsn, dActor_c *clsnActor, dBgPi &res, Vector3 &pos,
                            Vector3_16 *motionAng, Vector3_16 *ang) {
    UpdatePosWithTransform(clsn, clsnActor, res, pos, motionAng, ang);
    UpdateAngsWithAngularVelY(clsn, clsnActor, res, pos, motionAng, ang);
}

void dBgW::UpdatePosWithVelocity(dBgW &clsn, dActor_c *clsnActor, dBgPi &res, Vector3 &pos,
                                 Vector3_16 *motionAng, Vector3_16 *ang) {
    Vector3 velocity;
    clsn.GetVelocity(velocity);
    pos.x += velocity.x;
    pos.y += velocity.y;
    pos.z += velocity.z;
}

void ClearActiveMeshColliders(void) {
    int slot;
    for (slot = 0; slot < NUM_MESH_COLLIDERS; slot++)
        gActiveMeshColliders[slot] = 0;
}

void dScStage_c::ResetMeshColliders() {
    int slot;
    for (slot = 0; slot < NUM_MESH_COLLIDERS; slot++)
        gActiveMeshColliders[slot] = 0;
}

void StageRenderHookStub(void) {}

int dBgW::Enable(dActor_c *actor) {
    for (s32 slot = 0; slot < NUM_MESH_COLLIDERS; slot++) {
        if (gActiveMeshColliders[slot] == 0) {
            SetActor(actor);
            SetSlotIndex(slot);
            gActiveMeshColliders[slot] = this;
            return 1;
        }
    }
    return 0;
}

int dBgW::Disable() {
    int slot = GetSlotIndex();
    if (slot != NUM_MESH_COLLIDERS) {
        ClearSlotIndex();
        gActiveMeshColliders[slot] = 0;
    }
    return 1;
}
