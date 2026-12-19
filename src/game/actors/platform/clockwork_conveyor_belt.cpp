enum DaObjCtMecha04CAssetId {
    ASSET_CT_MECHA_OBJ04L_BMD = 0x05be,
    ASSET_CT_MECHA_OBJ04L_KCL = 0x05bf,
    ASSET_CT_MECHA_OBJ04S_BMD = 0x05c0,
    ASSET_CT_MECHA_OBJ04S_KCL = 0x05c1
};

#include "game/game_common.h"
#include "game/actors/platform/clockwork_conveyor_belt.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "audio/sound_ids.h"

#define OBJ_CT_MECHA04_CLSN_SCALE 0x199

#define OBJ_CT_MECHA04_SHADOW_ALPHA 15
#define OBJ_CT_MECHA04_BELT_ACCEL 0xcc
#define OBJ_CT_MECHA04_DIR_STEPS 7
#define OBJ_CT_MECHA04_DIR_STEP_FRAMES 20
#define OBJ_CT_MECHA04_DIR_MIN_FRAMES 10
#define OBJ_CT_MECHA04_RAND_HALF 0x7fff
#define OBJ_CT_MECHA04_SHADOW_Y FX32_CONST(1)

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_CT_MECHA04L = 0x6f,
    ACTOR_CT_MECHA04S = 0x70,
    CLOCK_SETTING_RANDOM = 2,
    CLOCK_SETTING_STOPPED = 3
};

extern BTAFile s_ct_mecha04_l_texture_animation;
extern BTAFile s_ct_mecha04_s_texture_animation;
BTAFile* s_ct_mecha04_texture_animation_files[2] = {
    &s_ct_mecha04_l_texture_animation,
    &s_ct_mecha04_s_texture_animation,
};
extern SharedFileRef* s_ct_mecha04_model_column[][3];
extern SharedFileRef* s_ct_mecha04_collision_column[][3];
extern CLPSBlock* s_ct_mecha04_clps_column[][3];
extern u8 g_level_entry_band;
extern const int s_ct_mecha04_belt_speeds[4] = {
    0x1000,
    0x2000,
    0x0,
    0x0,
};

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_large_belt(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_CT_MECHA04L;
}

daObjCtMecha04_c* da_obj_ct_mecha04_c_class_init_ct_mecha04_s()
{
    return new daObjCtMecha04_c();
}

daObjCtMecha04_c* da_obj_ct_mecha04_c_class_init_ct_mecha04_l()
{
    return new daObjCtMecha04_c();
}

void daObjCtMecha04_c::after_clsn_callback(dBgW* collider, dActor_c* owner, dActor_c* other)
{
    ((daObjCtMecha04_c*)owner)->move_actor_on_belt(*other);
}

void daObjCtMecha04_c::move_actor_on_belt(dActor_c& actor)
{
    u16 angle_for_x = m_angle.y;
    int belt_step_for_x = m_belt_speed << 2;
    int sinY = FX_SinIdx(angle_for_x >> 4);
    int delta_x = FX_MUL(belt_step_for_x, sinY);
    s32* actor_pos_x = &actor.m_pos.x;
    int old_x = *actor_pos_x;
    *actor_pos_x = old_x + delta_x;

    u16 angle_for_z = m_angle.y;
    int belt_step_for_z = m_belt_speed << 2;
    s32* actor_pos_z = actor_pos_x + 2;
    int cosY = FX_CosIdx(angle_for_z >> 4);
    int old_z = *actor_pos_z;
    int delta_z = FX_MUL(belt_step_for_z, cosY);
    *actor_pos_z = old_z + delta_z;
}

int daObjCtMecha04_c::init_resources()
{
    BTAFile* animation_files[2];
    FxVec3 position;
    unsigned char variant;
    void* model_file;
    void* collision_file;

    animation_files[0] = s_ct_mecha04_texture_animation_files[0];
    animation_files[1] = s_ct_mecha04_texture_animation_files[1];

    if (actor_id_value != ACTOR_CT_MECHA04L) {
        if (actor_id_value == ACTOR_CT_MECHA04S)
            m_variant = 1;
    } else {
        m_variant = 0;
    }

    variant = m_variant;
    model_file = dExtSimpleModel_c::load_file(*s_ct_mecha04_model_column[variant][0]);
    m_model.set_file((BMDFile*)model_file, 1, -1);

    m_shadow_model.init_cuboid();

    variant = m_variant;
    dExtAnmTexSRT_c::prepare(
            *(BMDFile*)s_ct_mecha04_model_column[variant][0]->file_ptr, *animation_files[variant]
    );

    m_texture_transformer.set_file(*animation_files[m_variant], ANIM_LOOP, FX32_ONE, 0);

    update_model_pos_and_rot_y();
    update_clsn_pos_and_rot();

    variant = m_variant;
    collision_file = dBgW_Kc::load_file(*s_ct_mecha04_collision_column[variant][0]);
    m_mesh_collider.set_file(
            (KCLFile*)collision_file,
            m_clsn_mat,
            OBJ_CT_MECHA04_CLSN_SCALE,
            m_angle.y,
            *s_ct_mecha04_clps_column[variant][0]
    );

    m_mesh_collider.set_stood_on_callback(&daObjCtMecha04_c::after_clsn_callback);

    m_target_belt_speed = s_ct_mecha04_belt_speeds[g_level_entry_band];
    m_belt_speed = m_target_belt_speed;
    m_texture_transformer.speed = m_belt_speed;

    position.x = m_pos.x;
    position.y = m_pos.y;
    position.z = m_pos.z;
    position.y -= FX32_CONST(10);

    {
        dBgCh_Gnd ground;

        ground.set_obj_and_pos(position, 0);
        m_ground_y = position.y;

        if (ground.detect_clsn())
            m_ground_y = ground.clsn_y;
    }

    return 1;
}

int daObjCtMecha04_c::behavior()
{
    if (g_level_entry_band == CLOCK_SETTING_STOPPED) {
        m_mesh_collider.set_stood_on_callback(0);
        is_clsn_in_range(0, 0);
    } else {
        if (!is_off_screen(this)) {
            if (!m_mesh_collider.get_stood_on_callback()) {
                m_mesh_collider.set_stood_on_callback(&daObjCtMecha04_c::after_clsn_callback);
            }

            if (g_level_entry_band == CLOCK_SETTING_RANDOM) {
                if (approach_linear(m_belt_speed, m_target_belt_speed, OBJ_CT_MECHA04_BELT_ACCEL) != 0
                    && dec_if_above0_short(&m_direction_timer) == 0) {
                    unsigned int randomValue
                            = (u16)((unsigned int)random_int_internal(&g_actor_rng.value) >> 16);
                    m_direction_timer = (s16)(((int)randomValue % OBJ_CT_MECHA04_DIR_STEPS)
                                                      * OBJ_CT_MECHA04_DIR_STEP_FRAMES
                                              + OBJ_CT_MECHA04_DIR_MIN_FRAMES);
                    if (randomValue >= OBJ_CT_MECHA04_RAND_HALF) {
                        m_target_belt_speed = FX32_CONST(1.0);
                    } else {
                        m_target_belt_speed = -FX32_CONST(1.0);
                    }
                }
            } else {
                m_belt_speed = s_ct_mecha04_belt_speeds[g_level_entry_band];
            }

            m_texture_transformer.speed = m_belt_speed;
            m_texture_transformer.advance();
            if (m_belt_speed != 0) {
                m_sound_handle = Audio::play_long(
                        m_sound_handle, NCS_SEQARC_SCENE, NCS_SE_SCL_CONVEYOR, m_cam_space_pos, 0
                );
            }
        }

        is_clsn_in_range(0, 0);
    }

    update_shadow();
    return 1;
}

int daObjCtMecha04_c::render()
{
    m_texture_transformer.refresh_frame(m_model.data);
    m_model.render(0);
    return 1;
}

int daObjCtMecha04_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_ct_mecha04_model_column[m_variant][0]->release();
    s_ct_mecha04_collision_column[m_variant][0]->release();
    return 1;
}

void daObjCtMecha04_c::update_shadow()
{
    int height_diff = m_pos.y - m_ground_y;
    int absHeightDiff = height_diff < 0 ? -height_diff : height_diff;
    if (absHeightDiff > FX32_CONST(2000))
        return;

    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_ground_y + OBJ_CT_MECHA04_SHADOW_Y) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;

    if (is_large_belt(this)) {
        drop_shadow_scale_xyz(
                m_shadow_model,
                m_shadow_mat,
                FX32_CONST(500),
                FX32_CONST(50),
                FX32_CONST(1000),
                OBJ_CT_MECHA04_SHADOW_ALPHA
        );
        return;
    }

    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            FX32_CONST(500),
            FX32_CONST(50),
            FX32_CONST(800),
            OBJ_CT_MECHA04_SHADOW_ALPHA
    );
}

ModelFileRef g_ct_mecha_obj04_s_model_file(ASSET_CT_MECHA_OBJ04S_BMD);
ModelFileRef g_ct_mecha_obj04_l_model_file(ASSET_CT_MECHA_OBJ04L_BMD);
CollisionFileRef g_ct_mecha_obj04_s_collision_file(ASSET_CT_MECHA_OBJ04S_KCL);
CollisionFileRef g_ct_mecha_obj04_l_collision_file(ASSET_CT_MECHA_OBJ04L_KCL);
