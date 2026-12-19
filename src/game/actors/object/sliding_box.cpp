enum DaSlideBoxCAssetId {
    ASSET_KI_SLIDE_BOX_BMD = 0x0645,
    ASSET_KI_SLIDE_BOX_KCL = 0x0646
};

#include "game/actors/object/sliding_box.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/terrain_query_actor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"

extern "C" ModelFileRef g_ki_slide_box_model_file;
extern "C" CollisionFileRef g_ki_slide_box_collision_file;

extern struct CLPSBlock s_slide_box_clps;

extern "C" {
extern void hold_d_a_slide_box(void* thiz, void* kcl, void* mtx, int scale, short angle_y, void* clps);
}

enum {
    CLSN_RADIUS = 0x14000
};

enum {
    MESH_SCALE = 0x199
};

enum {
    SLIDE_SCALE = 140,
    HORZ_POS_MAX = 0x4ff000,
    HORZ_POS_MIN = -0x32000,
    FIX_ROUND = 0x800
};

enum {
    SOUND_RANGE = 0x7d0000,
    SOUND_SPEED = 0x3000,
    ROLL_SOUND = 0x9f,
    SOUND_PLAYER = 3
};

enum {
    DECK_SINK = 0x8000
};

enum {
    kGravity = -0x2000,
    TERMINAL_VELOCITY = -0x14000
};

enum {
    SHIP_ACTOR_ID = 0x39
};

enum {
    STATE_SEEK_SHIP = 0,
    kStateFall = 1,
    STATE_RIDE = 2
};

#define fix_mul(a, b) ((int)(((long long)(a) * (b) + FIX_ROUND) >> 12))

#pragma defer_codegen off

daSlide_Box_c::~daSlide_Box_c()
{ }

void daSlide_Box_c::update_model()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daSlide_Box_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled()) {
        m_mesh_collider.disable();
    }
    g_ki_slide_box_model_file.release();
    g_ki_slide_box_collision_file.release();
    return 1;
}

int daSlide_Box_c::render()
{
    m_model.render(0);
    return 1;
}

int daSlide_Box_c::behavior()
{
    FxVec3 normal;

    switch (m_state) {
        case STATE_SEEK_SHIP:
            m_ship = dActor_c::find_with_actor_id(SHIP_ACTOR_ID, 0);
            if (m_ship == 0) {
                mark_for_destruction();
                break;
            }
            m_state++;
        case kStateFall:
            update_pos(0);
            d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
            if (m_with_mesh_clsn.is_on_ground()) {
                m_state++;
                m_base_pos.x = m_pos.x;
                m_base_pos.y = m_pos.y;
                m_base_pos.z = m_pos.z;
            }
            break;
        case STATE_RIDE: {
            s16* ship_angles = &m_ship->m_angle.x;
            int spd;
            m_angle.x = ship_angles[0];
            m_angle.y = ship_angles[1];
            m_angle.z = ship_angles[2];
            m_prev_angle.y = m_angle.y;
            m_horz_speed = FX_SinIdx((u16)m_angle.x >> 4) * SLIDE_SCALE;
            m_horz_pos += m_horz_speed;
            spd = m_horz_pos;
            if (spd >= HORZ_POS_MAX)
                m_horz_pos = HORZ_POS_MAX;
            else if (spd < HORZ_POS_MIN)
                m_horz_pos = HORZ_POS_MIN;
            m_pos.x = m_base_pos.x + fix_mul(m_horz_pos, FX_SinIdx((u16)m_angle.y >> 4));
            m_pos.z = m_base_pos.z + fix_mul(m_horz_pos, FX_CosIdx((u16)m_angle.y >> 4));
            m_horz_speed = 0;
            update_pos(0);
            d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);
            if (m_with_mesh_clsn.is_on_ground()) {
                dBgPi* floor = m_with_mesh_clsn.get_floor_result();
                floor->surface.copy_normal_to(normal);
                if (normal.y != 0) {
                    m_speed.y
                            = -(FX_Div(fix_mul(normal.x, m_speed.x) + fix_mul(normal.z, m_speed.z), normal.y)
                                + DECK_SINK);
                }
            }
            if (dist_to_c_player() < SOUND_RANGE) {
                int vel = m_horz_speed;
                if (vel < 0)
                    vel = -vel;
                if (vel > SOUND_SPEED) {
                    m_sound_id = Audio::play_long(m_sound_id, SOUND_PLAYER, ROLL_SOUND, m_cam_space_pos, 0);
                }
            }
            break;
        }
    }

    update_model();
    if (is_clsn_in_range(0, 0)) {
        update_clsn_pos_and_rot();
    }
    return 1;
}

int daSlide_Box_c::init_resources()
{
    BMDFile* model_file = dExtSimpleModel_c::load_file(g_ki_slide_box_model_file);
    m_model.set_file(model_file, 1, -1);
    update_model();
    update_clsn_pos_and_rot();
    KCLFile* clsn_file = dBgW_Kc::load_file(g_ki_slide_box_collision_file);
    m_mesh_collider.set_file((clsn_file), m_clsn_mat, MESH_SCALE, m_angle.y, s_slide_box_clps);
    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_with_mesh_clsn.init(this, CLSN_RADIUS, CLSN_RADIUS, 0, 0);
    m_vert_accel = kGravity;
    m_terminal_velocity = TERMINAL_VELOCITY;
    m_ship = 0;
    m_state = STATE_SEEK_SHIP;
    m_sound_id = 0;
    return 1;
}

daSlide_Box_c* da_slide_box_c_class_init()
{
    return new daSlide_Box_c();
}

ModelFileRef g_ki_slide_box_model_file(ASSET_KI_SLIDE_BOX_BMD);
CollisionFileRef g_ki_slide_box_collision_file(ASSET_KI_SLIDE_BOX_KCL);

extern "C" {
u32 s_slide_box_bss_tail[3];
}
