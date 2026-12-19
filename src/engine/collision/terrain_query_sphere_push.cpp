#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/surface_common.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/surface_params_ref.h"
#include "engine/collision/terrain_world.h"
#include "game/actor/game_actor.h"
#include "engine/collision/surface_attributes.h"
#include "engine/math/calc.h"

extern "C" {
extern CLPS gDefaultClps;
}
int dBgS_ChkPolySafe(dBgPi *hit);

#define ACTOR_FLAG_CLIP_RENDER 0x02
#define CLPS_ENTRY_SIZE_OFFSET 4
#define CLPS_ENTRY_SIZE        8
#define CLPS_HEADER_SIZE       8

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

int dBgCh_Gnd::DetectClsn()
{
    int ret = 0;
    ResetResult();
    dBgW *o = gActiveMeshColliders[0];
    if (o != 0 && !IsOwnedBy(o->GetActor()) && o->DetectClsn(*this) != 0) {
        dBgPi::SetCollider(0, o->GetActorUniqueID(), o->GetActor(), o);
        ret = 1;
    }
    Vector3 ownerPos;
    for (int i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW *obj = gActiveMeshColliders[i];
        if (obj == 0) continue;
        dActor_c *owner = obj->GetActor();
        if (IsOwnedBy(owner))
            continue;
        if (owner != 0 && IsFlagSet(owner, ACTOR_FLAG_CLIP_RENDER)) {
            const Vector3 *position = &owner->mPos;
            ownerPos.x = position->x;
            ownerPos.y = position->y;
            ownerPos.z = position->z;
            int clipDist = obj->GetClipRadius();
            if (clipDist == BGW_CLIP_RADIUS_FROM_OWNER) {
                int clipRadius = owner->mClipRadius;
                ownerPos.y = ownerPos.y + owner->mClipOffsetY;
                clipDist = clipRadius << 3;
            } else {
                ownerPos.y = ownerPos.y + obj->GetClipOffsetY();
            }
            Vector3 *selfpos = (Vector3 *)((int)&this->pos);
            if (selfpos->y < ownerPos.y - clipDist)
                continue;
            if (Vec3_HorzDist(selfpos, &ownerPos) > clipDist)
                continue;
        }
        if (obj->DetectClsn(*this) != 0) {
            dBgPi::SetCollider(i, obj->GetActorUniqueID(), obj->GetActor(), obj);
            ret = 1;
        }
    }
    return ret;
}

int dBgCh_Gnd::DetectClsnSlot0() {
    int r = 0;
    dBgW *o;
    ResetResult();
    o = gActiveMeshColliders[0];
    if (o != 0) {
        if (!IsOwnedBy(o->GetActor())) {
            if (o->DetectClsn(*this) != 0) {
                int a = o->GetActorUniqueID();
                dActor_c *owner = o->GetActor();
                dBgPi::SetCollider(0, a, owner, o);
                r = 1;
            }
        }
    }
    return r;
}

int dBgCh_SphCrr::DetectClsn()
{
    int result = 0;
    int hits;

    char *e = (char *)gActiveMeshColliders[0];
    if (e != 0) {
        if (!IsOwnedBy(((dBgW *)e)->GetActor())) {
            hits = ((dBgW *)e)->DetectClsn(*this);
            if (hits != 0) {
                dBgPi::SetCollider(0, ((dBgW *)e)->GetActorUniqueID(), ((dBgW *)e)->GetActor(),
                                   (dBgW *)e);
                if (hits & BGW_HIT_FLOOR)
                    SetFloorCollider(0, ((dBgW *)e)->GetActorUniqueID(), ((dBgW *)e)->GetActor(),
                                     (dBgW *)e);
                if (hits & BGW_HIT_WALL)
                    SetWallCollider(0, ((dBgW *)e)->GetActorUniqueID(), ((dBgW *)e)->GetActor(),
                                    (dBgW *)e);
                if (hits & BGW_HIT_UNDER)
                    SetUnderCollider(0, ((dBgW *)e)->GetActorUniqueID(), ((dBgW *)e)->GetActor(),
                                     (dBgW *)e);
                result = 1;
            }
        }
    }

    e = (char *)&((dM3dGSph &)*this).centre;
    int reach = ((dM3dGSph &)*this).radius + FX32_ONE;
    for (int i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW *o = gActiveMeshColliders[i];
        if (o == 0) continue;
        dActor_c *owner = o->GetActor();
        if (IsOwnedBy(owner))
            continue;
        if (owner != 0) {
            if (IsFlagSet(owner, ACTOR_FLAG_CLIP_RENDER)) {
                Vector3 ownerPos;
                Vector3 *src = &owner->mPos;
                ownerPos.x = src->x;
                ownerPos.y = src->y;
                ownerPos.z = src->z;
                hits = o->GetClipRadius();
                if (hits == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clipOffsetY = owner->mClipOffsetY;
                    int clipRadius = owner->mClipRadius;
                    ownerPos.y += clipOffsetY;
                    hits = clipRadius << 3;
                } else {
                    ownerPos.y += o->GetClipOffsetY();
                }
                if (Vec3_Dist((const Vector3 *)e, &ownerPos) > hits + reach)
                    continue;
            }
        }
        {
            int t = o->DetectClsn(*this);
            hits = t;
        }
        if (hits != 0) {
            dBgPi::SetCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
            if (hits & BGW_HIT_FLOOR)
                SetFloorCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
            if (hits & BGW_HIT_WALL)
                SetWallCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
            if (hits & BGW_HIT_UNDER)
                SetUnderCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
            result = 1;
        }
    }
    this->UpdateDisplacement();
    return result;
}

int dBgCh_SphCrr::DetectClsnSlot0() {
    dBgW *o = gActiveMeshColliders[0];
    int result = 0;
    int hits;
    if (o != 0 && !IsOwnedBy(o->GetActor()) && (hits = o->DetectClsn(*this)) != 0) {
        dBgPi::SetCollider(0, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_FLOOR)
            SetFloorCollider(0, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_WALL)
            SetWallCollider(0, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_UNDER)
            SetUnderCollider(0, o->GetActorUniqueID(), o->GetActor(), o);
        result = 1;
    }
    this->UpdateDisplacement();
    return result;
}

int dBgCh_SphCrr::DetectClsnExceptSlot0() {
    int reach = ((dM3dGSph &)*this).radius + FX32_ONE;
    int result = 0;
    int i;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW *o = gActiveMeshColliders[i];
        if (o == 0)
            continue;
        dActor_c *owner = o->GetActor();
        if (IsOwnedBy(owner))
            continue;
        if (owner != 0 && IsFlagSet(owner, ACTOR_FLAG_CLIP_RENDER)) {
            int pos = (int)&((dM3dGSph &)*this).centre;
            Vector3 ownerPos;
            Vector3 *src = &owner->mPos;
            int clipDist;
            ownerPos.x = src->x;
            ownerPos.y = src->y;
            ownerPos.z = src->z;
            clipDist = o->GetClipRadius();
            if (clipDist == BGW_CLIP_RADIUS_FROM_OWNER) {
                int clipRadius = owner->mClipRadius;
                ownerPos.y = ownerPos.y + owner->mClipOffsetY;
                clipDist = clipRadius << 3;
            } else {
                ownerPos.y = ownerPos.y + o->GetClipOffsetY();
            }
            if (Vec3_Dist((const Vector3 *)pos, &ownerPos) > clipDist + reach)
                continue;
        }
        int hits = o->DetectClsn(*this);
        if (hits == 0)
            continue;
        dBgPi::SetCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_FLOOR)
            SetFloorCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_WALL)
            SetWallCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
        if (hits & BGW_HIT_UNDER)
            SetUnderCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
        result = 1;
    }
    this->UpdateDisplacement();
    return result;
}

bool dBgCh_Lin::DetectClsn()
{
    bool result = false;
    int i;
    dBgW *o;
    dActor_c *owner;
    int clipDist;
    dBgW *e;
    Vector3 *base;
    int reach;
    e = gActiveMeshColliders[0];
    if (e != 0) {
        if (!IsOwnedBy(e->GetActor())) {
            int mask = e->DetectClsn(*this);
            if (mask != 0) {
                dBgPi::SetCollider(0, e->GetActorUniqueID(), e->GetActor(), e);
                result = true;
            }
        }
    }

    dM3dGSph &sphere = mBoundSphere;
    base = &sphere.centre;
    reach = sphere.radius;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        o = gActiveMeshColliders[i];
        if (o == 0) continue;
        owner = o->GetActor();
        if (IsOwnedBy(owner))
            continue;
        if (owner != 0) {
            if (IsFlagSet(owner, ACTOR_FLAG_CLIP_RENDER)) {
                Vector3 ownerPos;
                const Vector3 *position = &owner->mPos;
                ownerPos.x = position->x;
                ownerPos.y = position->y;
                ownerPos.z = position->z;
                clipDist = o->GetClipRadius();
                if (clipDist == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clipOffsetY = owner->mClipOffsetY;
                    int clipRadius = owner->mClipRadius;
                    ownerPos.y += clipOffsetY;
                    clipDist = clipRadius << 3;
                } else {
                    ownerPos.y += o->GetClipOffsetY();
                }
                if (Vec3_Dist(base, &ownerPos) > clipDist + reach)
                    continue;
            }
        }
        {
            int mask = o->DetectClsn(*this);
            if (mask != 0) {
                dBgPi::SetCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
                result = true;
            }
        }
    }
    return result;
}

int dBgCh_Lin::DetectClsnSlot0() {
    dBgW *e = gActiveMeshColliders[0];
    int result = 0;
    if (e != 0) {
        if (!IsOwnedBy(e->GetActor())) {
            if (e->DetectClsn(*this) != 0) {
                int a = e->GetActorUniqueID();
                dActor_c *owner = e->GetActor();
                dBgPi::SetCollider(0, a, owner, e);
                result = 1;
            }
        }
    }
    return result;
}

int dBgCh_Lin::DetectClsnExceptSlot0() {
    int result = 0;
    int i;
    dBgW *o;
    dActor_c *owner;
    int clipDist;
    Vector3 *base;
    int reach;

    dM3dGSph &sphere = mBoundSphere;
    base = &sphere.centre;
    reach = sphere.radius;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        o = gActiveMeshColliders[i];
        if (o == 0)
            continue;
        owner = o->GetActor();
        if (IsOwnedBy(owner))
            continue;
        if (owner != 0) {
            if (IsFlagSet(owner, ACTOR_FLAG_CLIP_RENDER)) {
                Vector3 ownerPos;
                const Vector3 *position = &owner->mPos;
                ownerPos.x = position->x;
                ownerPos.y = position->y;
                ownerPos.z = position->z;
                clipDist = o->GetClipRadius();
                if (clipDist == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clipOffsetY = owner->mClipOffsetY;
                    int clipRadius = owner->mClipRadius;
                    ownerPos.y += clipOffsetY;
                    clipDist = clipRadius << 3;
                } else {
                    ownerPos.y += o->GetClipOffsetY();
                }
                if (Vec3_Dist(base, &ownerPos) > clipDist + reach)
                    continue;
            }
        }
        {
            int mask = o->DetectClsn(*this);
            if (mask != 0) {
                dBgPi::SetCollider(i, o->GetActorUniqueID(), o->GetActor(), o);
                result = 1;
            }
        }
    }
    return result;
}

extern "C" void dBgCh_Actr_UpdateDiscreteNoLava_veneer(dBgCh_Actr *self) {
    self->UpdateDiscreteNoLava();
}

void dBgCh_Actr::UpdateDiscreteNoLava2Veneer() {
    UpdateDiscreteNoLava_2();
}

void dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer(dBgCh_Actr *self) {
    self->UpdateContinuousExceptSlot0();
}

extern "C" void dBgCh_Actr_UpdateContinuous_Veneer(dBgCh_Actr *self) {
    self->UpdateContinuous();
}

extern "C" void dBgCh_Actr_UpdateContinuousNoLava_Veneer(dBgCh_Actr *self) {
    self->UpdateContinuousNoLava();
}

extern "C" void dBgCh_Actr_UpdateExtraContinous_Veneer(dBgCh_Actr *self) {
    self->UpdateExtraContinous();
}

void dBgS_MoveBgCrrPos(dBgPi *hit, Vector3 *pos, Vector3_16 *motionAng, Vector3_16 *ang) {
    int idx;
    dBgW *obj;
    if (hit->HasCollider() == 0)
        return;
    idx = hit->GetColliderIndex();
    obj = gActiveMeshColliders[idx];
    if (obj == 0)
        return;
    if (obj->GetBeforeClsnCallback() == 0)
        return;
    if (dBgS_ChkPolySafe(hit) == 0)
        return;
    obj->BeforeClsn(*hit, gActiveMeshColliders[idx]->GetActor(), *pos, motionAng, ang);
}

int dBgS_ChkPolySafe(dBgPi *hit) {
    int idx;
    dBgW *collider;
    int clsnID;
    dActor_c *owner;
    if (hit->IsValid() == 0)
        return 0;
    idx = hit->GetColliderIndex();
    if (idx < 0 || idx >= NUM_MESH_COLLIDERS)
        return 0;
    collider = gActiveMeshColliders[idx];
    if (collider == 0)
        return 0;
    clsnID = collider->GetActorUniqueID();
    owner = collider->GetActor();
    return hit->IsHitBy(clsnID, owner, collider);
}

void dBgS_RideCallBack(dBgPi *hit, dActor_c *rider) {
    int idx;
    dBgW *entry;
    StoodOnCallback fn;
    if (dBgS_ChkPolySafe(hit) == 0)
        return;
    idx = hit->GetColliderIndex();
    entry = gActiveMeshColliders[idx];
    fn = entry->GetStoodOnCallback();
    if (fn == 0) return;
    fn(entry, entry->GetActor(), rider);
}

CLPS_BlockRef::CLPS_BlockRef() : ptr(0) {}

CLPS_BlockRef::~CLPS_BlockRef() {}

CLPS_BlockRef &CLPS_BlockRef::operator=(CLPS_Block &block)
{
    ptr = &block;
    return *this;
}

void CLPS_GetEntry(void *block, int idx, void **out) {
    unsigned char *table = *(unsigned char **)block;
    if (table == 0 || *(unsigned short *)(table + CLPS_ENTRY_SIZE_OFFSET) != CLPS_ENTRY_SIZE) {
        gDefaultClps.SetDefault();
        *out = &gDefaultClps;
        return;
    }
    *out = table + CLPS_HEADER_SIZE + (idx << 3);
}

dBgPi::dBgPi()
{
    Reset();
}

dBgPi::~dBgPi()
{
}

void dBgPi::Reset()
{
    triangleID = BGPI_NO_TRIANGLE;
    colliderIdx = BGPI_NO_COLLIDER;
    clsnID = -1;
    owner = 0;
    collider = 0;
}

void dBgPi::CopyTo(dBgPi &dst) const
{
    *reinterpret_cast<u64 *>(&dst.surface.clps) =
        *reinterpret_cast<const u64 *>(&surface.clps);
    dst.surface.normal.x = surface.normal.x;
    dst.surface.normal.y = surface.normal.y;
    dst.surface.normal.z = surface.normal.z;
    dst.triangleID = triangleID;
    dst.colliderIdx = colliderIdx;
    dst.clsnID = clsnID;
    dst.owner = owner;
    dst.collider = collider;
}

dBgPi &dBgPi::operator=(const dBgPi &other)
{
    *reinterpret_cast<u64 *>(&surface.clps) =
        *reinterpret_cast<const u64 *>(&other.surface.clps);
    surface.normal.x = other.surface.normal.x;
    surface.normal.y = other.surface.normal.y;
    surface.normal.z = other.surface.normal.z;
    triangleID = other.triangleID;
    colliderIdx = other.colliderIdx;
    clsnID = other.clsnID;
    owner = other.owner;
    collider = other.collider;
    return *this;
}

void dBgPi::SetCollider(int idx, int uid, dActor_c *actor, dBgW *clsn)
{
    SetColliderIndex(idx);
    clsnID = uid;
    owner = actor;
    collider = clsn;
}

void dBgPi::RecordHit(int triID, SurfaceInfo *src) {
    triangleID = triID;
    surface.CopyFrom(*src);
}

int dBgPi::HasCollider() const
{
    return colliderIdx != BGPI_NO_COLLIDER;
}

int dBgPi::IsValid() const
{
    return colliderIdx != BGPI_NO_COLLIDER && triangleID != BGPI_NO_TRIANGLE;
}

int dBgPi::IsHitBy(int uid, dActor_c *actor, dBgW *clsn) const
{
    return clsnID == uid && owner == actor && collider == clsn;
}

void dBgPi::SetColliderIndex(int idx)
{
    colliderIdx = idx;
}

int dBgPi::GetColliderIndex() const
{
    return colliderIdx;
}

u32 dBgPi::GetClsnID() const
{
    return clsnID;
}

dActor_c *dBgPi::GetOwner() const {
    return owner;
}

dBgPc::dBgPc()
{
    surface.clps.w0 = CLPS_DEFAULT_W0;
    surface.clps.w1 = CLPS_DEFAULT_W1;
    surface.normal.z = 0;
    surface.normal.y = surface.normal.z;
    surface.normal.x = surface.normal.y;
}

dBgPc::~dBgPc()
{
}

void SurfaceInfo_Set(SurfaceInfo *info, CLPS clps, Vector3 *normal) {
    info->clps.w0 = clps.w0;
    info->clps.w1 = clps.w1;
    info->normal.x = normal->x;
    info->normal.y = normal->y;
    info->normal.z = normal->z;
}

void CLPS::SetDefault() {
    w0 = CLPS_DEFAULT_W0;
    w1 = CLPS_DEFAULT_W1;
}

int CLPS::GetPathID() const {
    return w1 & CLPS_PATH_MASK;
}

int CLPS::GetSoundType() const {
    return w0 & CLPS_SOUND_TYPE_MASK;
}

int SurfaceInfo_TestFlag0x20(int *p) {
    return p[0] & CLPS_WATER;
}

int CLPS::GetViewID() const {
    return (w0 >> CLPS_VIEW_SHIFT) & CLPS_VIEW_MASK;
}

int CLPS::GetFloorClass() const {
    return (w0 >> CLPS_FLOOR_CLASS_SHIFT) & CLPS_FLOOR_CLASS_MASK;
}

int CLPS::GetCameraBehavior() const {
    return (w0 >> CLPS_CAMERA_BEHAVIOR_SHIFT) & CLPS_CAMERA_BEHAVIOR_MASK;
}

int CLPS::GetSurfaceType() const {
    return (w0 >> CLPS_SURFACE_TYPE_SHIFT) & CLPS_SURFACE_TYPE_MASK;
}

int CLPS::IsCameraPassThrough() const {
    return w0 & CLPS_CAMERA_PASS_THROUGH;
}

extern "C" int CLPS_IsToxic(int *p) {
    return p[0] & CLPS_TOXIC;
}

int CLPS::IsCameraOnly() const {
    return w0 & CLPS_CAMERA_ONLY;
}

void SurfaceInfo::CopyFrom(const SurfaceInfo &src) {
    *reinterpret_cast<u64 *>(&clps) = *reinterpret_cast<const u64 *>(&src.clps);
    normal.x = src.normal.x;
    normal.y = src.normal.y;
    normal.z = src.normal.z;
}

void SurfaceInfo::CopyNormalTo(Vector3 &out) const
{
    out.x = normal.x;
    out.y = normal.y;
    out.z = normal.z;
}

int SurfaceInfo_GetNormal(int p) {
    return p + 8;
}
