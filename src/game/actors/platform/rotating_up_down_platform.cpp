enum DaObjRotateUpdownLiftCAssetId {
    ASSET_OBJ_UPDNLIFT_BMD = 0x0493,
    ASSET_OBJ_UPDNLIFT_KCL = 0x0494,
    ASSET_HS_UPDOWN_LIFT_BMD = 0x061f,
    ASSET_HS_UPDOWN_LIFT_KCL = 0x0620
};

#pragma defer_codegen off

#include "game/actors/platform/rotating_up_down_platform.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/platform_decls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK 15

#define OBJ_ROTATE_UPDOWN_LIFT_CLSN_SCALE 0x199

#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_ALPHA 15
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM 0xffff
#define OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS 10
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_AFTER 3
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_BEFORE 8
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_WAYPOINT 2
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_NODE 5
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_BATTAN 1
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_HS 2
#define OBJ_ROTATE_UPDOWN_LIFT_MEGA_KILL_ANGLE 0x2000
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_SHRINK FX32_CONST(0.0078125)
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_Z_BASE FX32_CONST(160)

#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8

enum DaObjRotateUpdownLiftCActorId {
    ACTOR_UPDOWN_LIFT = 29,
    ACTOR_HS_UPDOWN_LIFT = 30,
};

struct UpdownPath {
    VecFx32 node[10];
};

struct UpdownFileSlot {
    SharedFileRef* file;
    u32 pad4;
    u32 pad8;
};

struct UpdownClpsSlot {
    CLPSBlock* clps;
    u32 pad4;
    u32 pad8;
};

extern UpdownPath s_updown_paths[3];
extern const s32 s_rotate_updown_lift_step_lengths[3] = {
    0x5000,
    0x5000,
    0x5000,
};

PlatformVariant s_rotate_updown_lift_clip_heights = { { 0x200000, 0x200000, 0x500000 } };
PlatformVariant s_rotate_updown_lift_shadow_base_y = { { 0x3c000, 0x3c000, 0x78000 } };
PlatformVariant s_rotate_updown_lift_shadow_size_z = { { 0x32000, 0x32000, 0x78000 } };
extern PlatformVariant s_rotate_updown_lift_shadow_size_x;
extern UpdownFileSlot s_rotate_updown_lift_collision_column[];
extern UpdownClpsSlot s_rotate_updown_lift_clps_column[];

struct UpdownFileRow {
    SharedFileRef* file;
    SharedFileRef* collision;
    CLPSBlock* clps;
};

extern ModelFileRef g_obj_updnlift_model_file;
extern CollisionFileRef g_obj_updnlift_collision_file;
extern ModelFileRef g_hs_updown_lift_model_file;
extern CollisionFileRef g_hs_updown_lift_collision_file;
extern CLPSBlock g_rotate_updown_lift_clps;
extern CLPSBlock s_hs_updown_lift_clps_block;

UpdownFileRow s_rotate_updown_lift_files[3] = {
    { &g_obj_updnlift_model_file, &g_obj_updnlift_collision_file, &g_rotate_updown_lift_clps },
    { &g_obj_updnlift_model_file, &g_obj_updnlift_collision_file, &g_rotate_updown_lift_clps },
    { &g_hs_updown_lift_model_file, &g_hs_updown_lift_collision_file, &s_hs_updown_lift_clps_block },
};

UpdownPath s_updown_paths[3] = {
    { {
            { 0x0, 0x5a000, 0x0 },
            { 0x0, 0x86000, -0x6a000 },
            { 0x0, 0xf0000, -0x96000 },
            { 0x0, 0x294000, -0x96000 },
            { 0x0, 0x2f8000, -0x64000 },
            { 0x0, 0x32a000, 0x0 },
            { 0x0, 0x2f8000, 0x64000 },
            { 0x0, 0x294000, 0x96000 },
            { 0x0, 0xf0000, 0x96000 },
            { 0x0, 0x86000, 0x6a000 },
    } },
    { {
            { 0x0, 0x0, 0x0 },
            { 0x0, 0x2c000, -0x6a000 },
            { 0x0, 0x96000, -0x96000 },
            { 0x0, 0x352000, -0x96000 },
            { 0x0, 0x3b6000, -0x64000 },
            { 0x0, 0x3e8000, 0x0 },
            { 0x0, 0x3b6000, 0x64000 },
            { 0x0, 0x352000, 0x96000 },
            { 0x0, 0x96000, 0x96000 },
            { 0x0, 0x2c000, 0x6a000 },
    } },
    { {
            { 0x0, 0x0, 0x0 },
            { 0x0, 0x58000, -0xd4000 },
            { 0x0, 0x12c000, -0x12c000 },
            { 0x0, 0x514000, -0x12c000 },
            { 0x0, 0x5dc000, -0xc8000 },
            { 0x0, 0x640000, 0x0 },
            { 0x0, 0x5dc000, 0xc8000 },
            { 0x0, 0x514000, 0x12c000 },
            { 0x0, 0x12c000, 0x12c000 },
            { 0x0, 0x58000, 0xd4000 },
    } },
};
extern s8 g_current_sublevel;

extern "C" {
extern void hold_d_a_obj_rotate_updown_lift(
        dBgW_KcMbg* self, KCLFile* file, const Mat4x3* mat, int scale, s16 ang_y, CLPSBlock* clps
);
}
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

daObjRotateUpdownLift_c::~daObjRotateUpdownLift_c()
{ }

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

void daObjRotateUpdownLift_c::reset_to_home()
{
    FxVec3 offset;
    FxVec3 pos;

    m_is_dead = 0;
    m_angle.x = m_spawn_angle_x;
    m_angle.y = m_spawn_angle_y;
    m_angle.z = m_spawn_angle_z;
    m_pos.x = m_base_pos.x;
    m_pos.y = m_base_pos.y;
    m_pos.z = m_base_pos.z;
    m_waypoint_index = (create_param & OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&s_updown_paths[m_variant].node[m_waypoint_index], &g_scratch_mtx, &offset);
    vec3_add(&pos, &m_base_pos, &offset);
    m_pos.x = pos.x;
    m_pos.y = pos.y;
    m_pos.z = pos.z;
}

void daObjRotateUpdownLift_c::kill()
{
    ParticleFx::EffectSystem::new_simple(PTCL_UPDOWN_LIFT_BREAK, m_pos.x, m_pos.y, m_pos.z);
    FxVec3 v;
    v.x = m_pos.x;
    v.y = m_pos.y;
    v.z = m_pos.z;
    poof_dust_at(v);
    Audio::play_bank3(NCS_SE_SCT_WALLCRASH, m_cam_space_pos);
    m_is_dead = 1;
    m_mega_knockback = 0;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

void daObjRotateUpdownLift_c::on_hit_by_mega_char(daPly_c& player)
{
    if (is_actor_id(this, ACTOR_HS_UPDOWN_LIFT))
        return;
    player.inc_mega_kill_count();
    play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
    kill_by_mega_char(player);
    m_angle.y = m_prev_angle.y;
}

void daObjRotateUpdownLift_c::update_shadow_and_clip()
{
    PlatformVariant shadow_base_y = s_rotate_updown_lift_shadow_base_y;
    PlatformVariant shadow_size_x = s_rotate_updown_lift_shadow_size_x;
    PlatformVariant shadow_size_z = s_rotate_updown_lift_shadow_size_z;
    PlatformVariant clip_cap = s_rotate_updown_lift_clip_heights;

    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;

    int sine = FX_SinIdx((u16)m_angle.x >> 4);
    int sineAbs = sine < 0 ? -sine : sine;
    int scaled = FX_MUL(sineAbs, FX32_CONST(160));
    int variant_a = m_variant;
    int base = shadow_base_y.v[variant_a];
    int sum = base + scaled;
    int py = m_pos.y;
    m_shadow_mat.t.y = (py - sum) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;

    int variant_b = m_variant;
    int h = m_pos.y - m_ground_y;
    if (h <= FX32_CONST(1))
        h = FX32_CONST(1);
    int cap = clip_cap.v[variant_b];
    if (h + FX32_CONST(256) >= cap)
        cap = h + FX32_CONST(256);
    m_clip_offset_y = -((int)(h + ((unsigned)h >> 31)) >> 1);
    m_clip_radius = (int)(cap + ((unsigned)cap >> 31)) >> 4;

    int shr = FX_MUL(h, OBJ_ROTATE_UPDOWN_LIFT_SHADOW_SHRINK);
    int variant_c = m_variant;
    int sx = shadow_size_x.v[variant_c] - shr;
    int cosine = FX_CosIdx((u16)m_angle.x >> 4);
    int fac = OBJ_ROTATE_UPDOWN_LIFT_SHADOW_Z_BASE - shr;
    if (cosine < 0)
        cosine = -cosine;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            sx,
            h,
            shadow_size_z.v[variant_c] + FX_MUL(fac, cosine),
            OBJ_ROTATE_UPDOWN_LIFT_SHADOW_ALPHA
    );
}

void daObjRotateUpdownLift_c::write_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjRotateUpdownLift_c::cleanup_resources()
{
    if (create_param == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM)
        return 1;
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_rotate_updown_lift_files[m_variant].file->release();
    s_rotate_updown_lift_collision_column[m_variant].file->release();
    return 1;
}

int daObjRotateUpdownLift_c::render()
{
    if (m_is_dead)
        return 1;
    if (create_param == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM)
        return 1;
    m_model.render(0);
    return 1;
}

int daObjRotateUpdownLift_c::behavior()
{
    FxVec3 pos;
    FxVec3 cur;
    FxVec3 prev;
    FxVec3 remain;
    FxVec3 target;
    FxVec3 edge;
    FxVec3 snapped;
    FxVec3 step_vec;
    int keep_sound;
    int arrived;
    int prev_index;
    int step_len;
    int dist;
    int span;
    int along;

    if (m_is_dead != 0)
        return 1;

    if (create_param == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM) {
        int is_parent;
        keep_sound = 1;
        is_parent = actor_id_value;
        is_parent = (is_parent == ACTOR_UPDOWN_LIFT);
        if (is_parent != 0) {
            daObjRotateUpdownLift_c* platform0;
            daObjRotateUpdownLift_c* platform1;
            if (m_platform0 == 0 || m_platform1 == 0) {
                daObjRotateUpdownLift_c* nearby;
                nearby = (daObjRotateUpdownLift_c*)find_with_actor_id(ACTOR_UPDOWN_LIFT, 0);
                if (nearby != 0) {
                    do {
                        if (nearby != this && vec3_horz_dist(&m_pos, &nearby->m_pos) < FX32_CONST(160)) {
                            if (m_platform0 == 0)
                                m_platform0 = nearby;
                            else if (m_platform1 == 0)
                                m_platform1 = nearby;
                        }
                        nearby = (daObjRotateUpdownLift_c*)find_with_actor_id(ACTOR_UPDOWN_LIFT, nearby);
                    } while (nearby != 0);
                }
            }
            platform0 = m_platform0;
            if (platform0 != 0) {
                platform1 = m_platform1;
                if (platform1 != 0) {
                    if (platform0->m_is_dead != 0 && platform1->m_is_dead != 0)
                        keep_sound = 0;
                    if (is_off_screen(this)) {
                        if (dist_to_c_player() > FX32_CONST(2000)) {
                            platform0 = m_platform0;
                            if (platform0->m_is_dead != 0)
                                platform0->reset_to_home();
                            platform1 = m_platform1;
                            if (platform1->m_is_dead != 0)
                                platform1->reset_to_home();
                        }
                    }
                }
            }
        }
        if (keep_sound != 0) {
            m_sound_handle = Audio::play_long(
                    m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, m_cam_space_pos, 0
            );
        }
        return 1;
    }

    if (update_kill_by_mega_char(OBJ_ROTATE_UPDOWN_LIFT_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;

    {
        int py;
        pos.x = m_pos.x;
        py = m_pos.y;
        pos.y = py;
        pos.z = m_pos.z;
        pos.y = py - FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    m_ground_y = pos.y;
    if (ground.detect_clsn() != 0)
        m_ground_y = ground.clsn_y;

    arrived = 0;
    step_len = s_rotate_updown_lift_step_lengths[m_variant];
    prev_index = m_waypoint_index - 1;
    if (prev_index < 0)
        prev_index = OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS - 1;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&s_updown_paths[m_variant].node[m_waypoint_index], &g_scratch_mtx, &cur);
    MTX_MultVec43(&s_updown_paths[m_variant].node[prev_index], &g_scratch_mtx, &prev);
    vec3_add(&target, &m_base_pos, &cur);
    vec3_sub(&remain, &m_pos, &target);
    vec3_sub(&edge, &cur, &prev);
    span = VEC_Mag(&edge);
    dist = VEC_Mag(&remain);
    along = FX_Div(span - dist, span);
    m_angle.x = (m_pitch_base + (s16)FX_MUL(m_pitch_step, along));

    if (dist == 0 || dist <= step_len) {
        vec3_add(&snapped, &m_base_pos, &cur);
        m_pos.x = snapped.x;
        m_pos.y = snapped.y;
        m_pos.z = snapped.z;
        arrived = 1;
        m_pitch_base += m_pitch_step;
    } else {
        vec3_mul_scalar(&step_vec, &remain, FX_Div(step_len, dist));
        VEC_Subtract(&m_pos, &step_vec, &m_pos);
    }

    if (arrived != 0) {
        m_waypoint_index++;
        if (m_waypoint_index >= OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS)
            m_waypoint_index = 0;
        if (m_waypoint_index > OBJ_ROTATE_UPDOWN_LIFT_PITCH_AFTER
            && m_waypoint_index < OBJ_ROTATE_UPDOWN_LIFT_PITCH_BEFORE)
            m_pitch_step = DEG(45);
        else
            m_pitch_step = 0;
    }

    write_model_matrix();

    {
        int is_hs = actor_id_value;
        is_hs = (is_hs == ACTOR_HS_UPDOWN_LIFT);
        if (is_hs == 0) {
            update_shadow_and_clip();
            m_mesh_collider.set_clip_radius(FX32_CONST(336));
            m_mesh_collider.set_clip_offset_y(FX32_ONE);
            if (is_clsn_in_range(FX32_CONST(336), FX32_ONE) != 0)
                update_clsn_pos_and_rot();
        } else {
            if (is_clsn_in_range(0, 0) != 0)
                update_clsn_pos_and_rot();
        }
    }

    return 1;
}

int daObjRotateUpdownLift_c::init_resources()
{
    FxVec3 spawn_at;
    FxVec3 rotated;
    FxVec3 probe;
    FxVec3 placed;
    unsigned char variant;
    void* bmd;
    void* kcl;

    if (create_param == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM) {
        m_flags &= ~MFLAG_CLIP_RENDER;
        set_ranges(0, FX32_ONE, 0, 0);
        return 1;
    }

    m_base_pos.x = m_pos.x;
    m_base_pos.y = m_pos.y;
    m_base_pos.z = m_pos.z;
    m_shadow_model.init_cuboid();

    m_variant = 0;
    {
        if (is_actor_id(this, ACTOR_HS_UPDOWN_LIFT))
            m_variant = OBJ_ROTATE_UPDOWN_LIFT_VARIANT_HS;
        else if (g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP)
            m_variant = OBJ_ROTATE_UPDOWN_LIFT_VARIANT_BATTAN;
    }

    m_waypoint_index = (create_param & OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK);

    if (m_waypoint_index == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_WAYPOINT) {
        vec3_add(&spawn_at, &m_base_pos, &s_updown_paths[m_variant].node[0]);
        spawn_at.y += s_updown_paths[m_variant].node[OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_NODE].y;
        spawn(ACTOR_UPDOWN_LIFT, OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM, spawn_at, 0, m_area_id, -1);
    }

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&s_updown_paths[m_variant].node[m_waypoint_index], &g_scratch_mtx, &rotated);
    vec3_add(&placed, &m_base_pos, &rotated);
    m_pos.x = placed.x;
    m_pos.y = placed.y;
    m_pos.z = placed.z;

    variant = m_variant;
    bmd = dExtSimpleModel_c::load_file(*s_rotate_updown_lift_files[variant].file);
    m_model.set_file((BMDFile*)bmd, 1, -1);

    write_model_matrix();
    update_clsn_pos_and_rot();

    variant = m_variant;
    kcl = dBgW_Kc::load_file(*s_rotate_updown_lift_collision_column[variant].file);
    m_mesh_collider.set_file(
            (KCLFile*)kcl,
            m_clsn_mat,
            OBJ_ROTATE_UPDOWN_LIFT_CLSN_SCALE,
            m_angle.y,
            *(s_rotate_updown_lift_clps_column[variant].clps)
    );
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_and_angs);

    {
        int py;
        probe.x = m_pos.x;
        py = m_pos.y;
        probe.y = py;
        probe.z = m_pos.z;
        probe.y = py - FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(probe, 0);
    m_ground_y = probe.y;
    if (ground.detect_clsn())
        m_ground_y = ground.clsn_y;

    m_spawn_angle_x = m_angle.x;
    m_spawn_angle_y = m_angle.y;
    m_spawn_angle_z = m_angle.z;
    return 1;
}

daObjRotateUpdownLift_c* da_obj_rotate_updown_lift_c_class_init_hs_updown_lift()
{
    return new daObjRotateUpdownLift_c();
}

daObjRotateUpdownLift_c* da_obj_rotate_updown_lift_c_class_init_updown_lift()
{
    return new daObjRotateUpdownLift_c();
}

ModelFileRef g_obj_updnlift_model_file(ASSET_OBJ_UPDNLIFT_BMD);
CollisionFileRef g_obj_updnlift_collision_file(ASSET_OBJ_UPDNLIFT_KCL);
ModelFileRef g_hs_updown_lift_model_file(ASSET_HS_UPDOWN_LIFT_BMD);
CollisionFileRef g_hs_updown_lift_collision_file(ASSET_HS_UPDOWN_LIFT_KCL);
