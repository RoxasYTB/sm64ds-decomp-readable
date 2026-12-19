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
extern SurfaceParams g_default_clps;
}
int d_bg_s_chk_poly_safe(dBgPi* hit);

#define ACTOR_FLAG_CLIP_RENDER 0x02
#define CLPS_ENTRY_SIZE_OFFSET 4
#define CLPS_ENTRY_SIZE        8
#define CLPS_HEADER_SIZE       8

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

int dBgCh_Gnd::detect_clsn()
{
    int ret = 0;
    reset_result();
    dBgW* o = g_active_mesh_colliders[0];
    if (o != 0 && !is_owned_by(o->get_actor()) && o->detect_clsn(*this) != 0) {
        dBgPi::set_collider(0, o->get_actor_unique_id(), o->get_actor(), o);
        ret = 1;
    }
    FxVec3 owner_pos;
    for (int i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW* obj = g_active_mesh_colliders[i];
        if (obj == 0)
            continue;
        dActor_c* owner = obj->get_actor();
        if (is_owned_by(owner))
            continue;
        if (owner != 0 && is_flag_set(owner, ACTOR_FLAG_CLIP_RENDER)) {
            const FxVec3* position = &owner->m_pos;
            owner_pos.x = position->x;
            owner_pos.y = position->y;
            owner_pos.z = position->z;
            int clip_dist = obj->get_clip_radius();
            if (clip_dist == BGW_CLIP_RADIUS_FROM_OWNER) {
                int clip_radius = owner->m_clip_radius;
                owner_pos.y = owner_pos.y + owner->m_clip_offset_y;
                clip_dist = clip_radius << 3;
            } else {
                owner_pos.y = owner_pos.y + obj->get_clip_offset_y();
            }
            FxVec3* selfpos = (FxVec3*)((int)&this->pos);
            if (selfpos->y < owner_pos.y - clip_dist)
                continue;
            if (vec3_horz_dist(selfpos, &owner_pos) > clip_dist)
                continue;
        }
        if (obj->detect_clsn(*this) != 0) {
            dBgPi::set_collider(i, obj->get_actor_unique_id(), obj->get_actor(), obj);
            ret = 1;
        }
    }
    return ret;
}

int dBgCh_Gnd::detect_clsn_slot0()
{
    int r = 0;
    dBgW* o;
    reset_result();
    o = g_active_mesh_colliders[0];
    if (o != 0) {
        if (!is_owned_by(o->get_actor())) {
            if (o->detect_clsn(*this) != 0) {
                int a = o->get_actor_unique_id();
                dActor_c* owner = o->get_actor();
                dBgPi::set_collider(0, a, owner, o);
                r = 1;
            }
        }
    }
    return r;
}

int dBgCh_SphCrr::detect_clsn()
{
    int result = 0;
    int hits;

    char* e = (char*)g_active_mesh_colliders[0];
    if (e != 0) {
        if (!is_owned_by(((dBgW*)e)->get_actor())) {
            hits = ((dBgW*)e)->detect_clsn(*this);
            if (hits != 0) {
                dBgPi::set_collider(0, ((dBgW*)e)->get_actor_unique_id(), ((dBgW*)e)->get_actor(), (dBgW*)e);
                if (hits & BGW_HIT_FLOOR)
                    set_floor_collider(
                            0, ((dBgW*)e)->get_actor_unique_id(), ((dBgW*)e)->get_actor(), (dBgW*)e
                    );
                if (hits & BGW_HIT_WALL)
                    set_wall_collider(
                            0, ((dBgW*)e)->get_actor_unique_id(), ((dBgW*)e)->get_actor(), (dBgW*)e
                    );
                if (hits & BGW_HIT_UNDER)
                    set_under_collider(
                            0, ((dBgW*)e)->get_actor_unique_id(), ((dBgW*)e)->get_actor(), (dBgW*)e
                    );
                result = 1;
            }
        }
    }

    e = (char*)&((dM3dGSph&)*this).centre;
    int reach = ((dM3dGSph&)*this).radius + FX32_ONE;
    for (int i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW* o = g_active_mesh_colliders[i];
        if (o == 0)
            continue;
        dActor_c* owner = o->get_actor();
        if (is_owned_by(owner))
            continue;
        if (owner != 0) {
            if (is_flag_set(owner, ACTOR_FLAG_CLIP_RENDER)) {
                FxVec3 owner_pos;
                FxVec3* src = &owner->m_pos;
                owner_pos.x = src->x;
                owner_pos.y = src->y;
                owner_pos.z = src->z;
                hits = o->get_clip_radius();
                if (hits == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clip_offset_y = owner->m_clip_offset_y;
                    int clip_radius = owner->m_clip_radius;
                    owner_pos.y += clip_offset_y;
                    hits = clip_radius << 3;
                } else {
                    owner_pos.y += o->get_clip_offset_y();
                }
                if (vec3_dist((const FxVec3*)e, &owner_pos) > hits + reach)
                    continue;
            }
        }
        {
            int t = o->detect_clsn(*this);
            hits = t;
        }
        if (hits != 0) {
            dBgPi::set_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
            if (hits & BGW_HIT_FLOOR)
                set_floor_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
            if (hits & BGW_HIT_WALL)
                set_wall_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
            if (hits & BGW_HIT_UNDER)
                set_under_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
            result = 1;
        }
    }
    this->update_displacement();
    return result;
}

int dBgCh_SphCrr::detect_clsn_slot0()
{
    dBgW* o = g_active_mesh_colliders[0];
    int result = 0;
    int hits;
    if (o != 0 && !is_owned_by(o->get_actor()) && (hits = o->detect_clsn(*this)) != 0) {
        dBgPi::set_collider(0, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_FLOOR)
            set_floor_collider(0, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_WALL)
            set_wall_collider(0, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_UNDER)
            set_under_collider(0, o->get_actor_unique_id(), o->get_actor(), o);
        result = 1;
    }
    this->update_displacement();
    return result;
}

int dBgCh_SphCrr::detect_clsn_except_slot0()
{
    int reach = ((dM3dGSph&)*this).radius + FX32_ONE;
    int result = 0;
    int i;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        dBgW* o = g_active_mesh_colliders[i];
        if (o == 0)
            continue;
        dActor_c* owner = o->get_actor();
        if (is_owned_by(owner))
            continue;
        if (owner != 0 && is_flag_set(owner, ACTOR_FLAG_CLIP_RENDER)) {
            int pos = (int)&((dM3dGSph&)*this).centre;
            FxVec3 owner_pos;
            FxVec3* src = &owner->m_pos;
            int clip_dist;
            owner_pos.x = src->x;
            owner_pos.y = src->y;
            owner_pos.z = src->z;
            clip_dist = o->get_clip_radius();
            if (clip_dist == BGW_CLIP_RADIUS_FROM_OWNER) {
                int clip_radius = owner->m_clip_radius;
                owner_pos.y = owner_pos.y + owner->m_clip_offset_y;
                clip_dist = clip_radius << 3;
            } else {
                owner_pos.y = owner_pos.y + o->get_clip_offset_y();
            }
            if (vec3_dist((const FxVec3*)pos, &owner_pos) > clip_dist + reach)
                continue;
        }
        int hits = o->detect_clsn(*this);
        if (hits == 0)
            continue;
        dBgPi::set_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_FLOOR)
            set_floor_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_WALL)
            set_wall_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
        if (hits & BGW_HIT_UNDER)
            set_under_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
        result = 1;
    }
    this->update_displacement();
    return result;
}

bool dBgCh_Lin::detect_clsn()
{
    bool result = false;
    int i;
    dBgW* o;
    dActor_c* owner;
    int clip_dist;
    dBgW* e;
    FxVec3* base;
    int reach;
    e = g_active_mesh_colliders[0];
    if (e != 0) {
        if (!is_owned_by(e->get_actor())) {
            int mask = e->detect_clsn(*this);
            if (mask != 0) {
                dBgPi::set_collider(0, e->get_actor_unique_id(), e->get_actor(), e);
                result = true;
            }
        }
    }

    dM3dGSph& sphere = m_bound_sphere;
    base = &sphere.centre;
    reach = sphere.radius;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        o = g_active_mesh_colliders[i];
        if (o == 0)
            continue;
        owner = o->get_actor();
        if (is_owned_by(owner))
            continue;
        if (owner != 0) {
            if (is_flag_set(owner, ACTOR_FLAG_CLIP_RENDER)) {
                FxVec3 owner_pos;
                const FxVec3* position = &owner->m_pos;
                owner_pos.x = position->x;
                owner_pos.y = position->y;
                owner_pos.z = position->z;
                clip_dist = o->get_clip_radius();
                if (clip_dist == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clip_offset_y = owner->m_clip_offset_y;
                    int clip_radius = owner->m_clip_radius;
                    owner_pos.y += clip_offset_y;
                    clip_dist = clip_radius << 3;
                } else {
                    owner_pos.y += o->get_clip_offset_y();
                }
                if (vec3_dist(base, &owner_pos) > clip_dist + reach)
                    continue;
            }
        }
        {
            int mask = o->detect_clsn(*this);
            if (mask != 0) {
                dBgPi::set_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
                result = true;
            }
        }
    }
    return result;
}

int dBgCh_Lin::detect_clsn_slot0()
{
    dBgW* e = g_active_mesh_colliders[0];
    int result = 0;
    if (e != 0) {
        if (!is_owned_by(e->get_actor())) {
            if (e->detect_clsn(*this) != 0) {
                int a = e->get_actor_unique_id();
                dActor_c* owner = e->get_actor();
                dBgPi::set_collider(0, a, owner, e);
                result = 1;
            }
        }
    }
    return result;
}

int dBgCh_Lin::detect_clsn_except_slot0()
{
    int result = 0;
    int i;
    dBgW* o;
    dActor_c* owner;
    int clip_dist;
    FxVec3* base;
    int reach;

    dM3dGSph& sphere = m_bound_sphere;
    base = &sphere.centre;
    reach = sphere.radius;
    for (i = 1; i < NUM_MESH_COLLIDERS; i++) {
        o = g_active_mesh_colliders[i];
        if (o == 0)
            continue;
        owner = o->get_actor();
        if (is_owned_by(owner))
            continue;
        if (owner != 0) {
            if (is_flag_set(owner, ACTOR_FLAG_CLIP_RENDER)) {
                FxVec3 owner_pos;
                const FxVec3* position = &owner->m_pos;
                owner_pos.x = position->x;
                owner_pos.y = position->y;
                owner_pos.z = position->z;
                clip_dist = o->get_clip_radius();
                if (clip_dist == BGW_CLIP_RADIUS_FROM_OWNER) {
                    int clip_offset_y = owner->m_clip_offset_y;
                    int clip_radius = owner->m_clip_radius;
                    owner_pos.y += clip_offset_y;
                    clip_dist = clip_radius << 3;
                } else {
                    owner_pos.y += o->get_clip_offset_y();
                }
                if (vec3_dist(base, &owner_pos) > clip_dist + reach)
                    continue;
            }
        }
        {
            int mask = o->detect_clsn(*this);
            if (mask != 0) {
                dBgPi::set_collider(i, o->get_actor_unique_id(), o->get_actor(), o);
                result = 1;
            }
        }
    }
    return result;
}

extern "C" void d_bg_ch_actr_update_discrete_no_lava_veneer(dBgCh_Actr* self)
{
    self->update_discrete_no_lava();
}

void dBgCh_Actr::update_discrete_no_lava2_veneer()
{
    update_discrete_no_lava_2();
}

void d_bg_ch_actr_update_continuous_except_slot0_veneer(dBgCh_Actr* self)
{
    self->update_continuous_except_slot0();
}

extern "C" void d_bg_ch_actr_update_continuous_veneer(dBgCh_Actr* self)
{
    self->update_continuous();
}

extern "C" void d_bg_ch_actr_update_continuous_no_lava_veneer(dBgCh_Actr* self)
{
    self->update_continuous_no_lava();
}

extern "C" void d_bg_ch_actr_update_extra_continous_veneer(dBgCh_Actr* self)
{
    self->update_extra_continous();
}

void d_bg_s_move_bg_crr_pos(dBgPi* hit, FxVec3* pos, Vector316* motion_ang, Vector316* ang)
{
    int idx;
    dBgW* obj;
    if (hit->has_collider() == 0)
        return;
    idx = hit->get_collider_index();
    obj = g_active_mesh_colliders[idx];
    if (obj == 0)
        return;
    if (obj->get_before_clsn_callback() == 0)
        return;
    if (d_bg_s_chk_poly_safe(hit) == 0)
        return;
    obj->before_clsn(*hit, g_active_mesh_colliders[idx]->get_actor(), *pos, motion_ang, ang);
}

int d_bg_s_chk_poly_safe(dBgPi* hit)
{
    int idx;
    dBgW* collider;
    int clsn_id;
    dActor_c* owner;
    if (hit->is_valid() == 0)
        return 0;
    idx = hit->get_collider_index();
    if (idx < 0 || idx >= NUM_MESH_COLLIDERS)
        return 0;
    collider = g_active_mesh_colliders[idx];
    if (collider == 0)
        return 0;
    clsn_id = collider->get_actor_unique_id();
    owner = collider->get_actor();
    return hit->is_hit_by(clsn_id, owner, collider);
}

void d_bg_s_ride_call_back(dBgPi* hit, dActor_c* rider)
{
    int idx;
    dBgW* entry;
    on_stood_upon fn;
    if (d_bg_s_chk_poly_safe(hit) == 0)
        return;
    idx = hit->get_collider_index();
    entry = g_active_mesh_colliders[idx];
    fn = entry->get_stood_on_callback();
    if (fn == 0)
        return;
    fn(entry, entry->get_actor(), rider);
}

CLPSBlockRef::CLPSBlockRef()
    : ptr(0)
{ }

CLPSBlockRef::~CLPSBlockRef()
{ }

CLPSBlockRef& CLPSBlockRef::operator=(CLPSBlock& block)
{
    ptr = &block;
    return *this;
}

void clps_get_entry(void* block, int idx, void** out)
{
    unsigned char* table = *(unsigned char**)block;
    if (table == 0 || *(unsigned short*)(table + CLPS_ENTRY_SIZE_OFFSET) != CLPS_ENTRY_SIZE) {
        g_default_clps.set_default();
        *out = &g_default_clps;
        return;
    }
    *out = table + CLPS_HEADER_SIZE + (idx << 3);
}

dBgPi::dBgPi()
{
    reset();
}

dBgPi::~dBgPi()
{ }

void dBgPi::reset()
{
    triangle_id = BGPI_NO_TRIANGLE;
    collider_idx = BGPI_NO_COLLIDER;
    clsn_id = -1;
    owner = 0;
    collider = 0;
}

void dBgPi::copy_to(dBgPi& dst) const
{
    *reinterpret_cast<u64*>(&dst.surface.clps) = *reinterpret_cast<const u64*>(&surface.clps);
    dst.surface.normal.x = surface.normal.x;
    dst.surface.normal.y = surface.normal.y;
    dst.surface.normal.z = surface.normal.z;
    dst.triangle_id = triangle_id;
    dst.collider_idx = collider_idx;
    dst.clsn_id = clsn_id;
    dst.owner = owner;
    dst.collider = collider;
}

dBgPi& dBgPi::operator=(const dBgPi& other)
{
    *reinterpret_cast<u64*>(&surface.clps) = *reinterpret_cast<const u64*>(&other.surface.clps);
    surface.normal.x = other.surface.normal.x;
    surface.normal.y = other.surface.normal.y;
    surface.normal.z = other.surface.normal.z;
    triangle_id = other.triangle_id;
    collider_idx = other.collider_idx;
    clsn_id = other.clsn_id;
    owner = other.owner;
    collider = other.collider;
    return *this;
}

void dBgPi::set_collider(int idx, int uid, dActor_c* actor, dBgW* clsn)
{
    set_collider_index(idx);
    clsn_id = uid;
    owner = actor;
    collider = clsn;
}

void dBgPi::record_hit(int tri_id, SurfaceProps* src)
{
    triangle_id = tri_id;
    surface.copy_from(*src);
}

int dBgPi::has_collider() const
{
    return collider_idx != BGPI_NO_COLLIDER;
}

int dBgPi::is_valid() const
{
    return collider_idx != BGPI_NO_COLLIDER && triangle_id != BGPI_NO_TRIANGLE;
}

int dBgPi::is_hit_by(int uid, dActor_c* actor, dBgW* clsn) const
{
    return clsn_id == uid && owner == actor && collider == clsn;
}

void dBgPi::set_collider_index(int idx)
{
    collider_idx = idx;
}

int dBgPi::get_collider_index() const
{
    return collider_idx;
}

u32 dBgPi::get_clsn_id() const
{
    return clsn_id;
}

dActor_c* dBgPi::get_owner() const
{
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
{ }

void surface_info_set(SurfaceProps* info, SurfaceParams clps, FxVec3* normal)
{
    info->clps.w0 = clps.w0;
    info->clps.w1 = clps.w1;
    info->normal.x = normal->x;
    info->normal.y = normal->y;
    info->normal.z = normal->z;
}

void SurfaceParams::set_default()
{
    w0 = CLPS_DEFAULT_W0;
    w1 = CLPS_DEFAULT_W1;
}

int SurfaceParams::get_path_id() const
{
    return w1 & CLPS_PATH_MASK;
}

int SurfaceParams::get_sound_type() const
{
    return w0 & CLPS_SOUND_TYPE_MASK;
}

int surface_info_test_flag0_x20(int* p)
{
    return p[0] & CLPS_WATER;
}

int SurfaceParams::get_view_id() const
{
    return (w0 >> CLPS_VIEW_SHIFT) & CLPS_VIEW_MASK;
}

int SurfaceParams::get_floor_class() const
{
    return (w0 >> CLPS_FLOOR_CLASS_SHIFT) & CLPS_FLOOR_CLASS_MASK;
}

int SurfaceParams::get_camera_behavior() const
{
    return (w0 >> CLPS_CAMERA_BEHAVIOR_SHIFT) & CLPS_CAMERA_BEHAVIOR_MASK;
}

int SurfaceParams::get_surface_type() const
{
    return (w0 >> CLPS_SURFACE_TYPE_SHIFT) & CLPS_SURFACE_TYPE_MASK;
}

int SurfaceParams::is_camera_pass_through() const
{
    return w0 & CLPS_CAMERA_PASS_THROUGH;
}

extern "C" int clps_is_toxic(int* p)
{
    return p[0] & CLPS_TOXIC;
}

int SurfaceParams::is_camera_only() const
{
    return w0 & CLPS_CAMERA_ONLY;
}

void SurfaceProps::copy_from(const SurfaceProps& src)
{
    *reinterpret_cast<u64*>(&clps) = *reinterpret_cast<const u64*>(&src.clps);
    normal.x = src.normal.x;
    normal.y = src.normal.y;
    normal.z = src.normal.z;
}

void SurfaceProps::copy_normal_to(FxVec3& out) const
{
    out.x = normal.x;
    out.y = normal.y;
    out.z = normal.z;
}

int surface_info_get_normal(int p)
{
    return p + 8;
}
