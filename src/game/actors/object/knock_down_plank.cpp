enum DaObjBkBotaosiCAssetId {
    ASSET_BK_BOTAOSI_BMD = 0x0589,
    ASSET_BK_BOTAOSI_KCL = 0x058a
};

#pragma defer_codegen off

#include "game/actors/object/knock_down_plank.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES 1600
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT 800
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES 1600

#define OBJ_BK_BOTAOSI_SHADOW_ALPHA 15

#define STATE_STAND 0
#define STATE_WOBBLE 1
#define STATE_FALL 2
#define STATE_FALLEN 3

extern CollisionFileRef g_bk_botaosi_collision_file;
extern ModelFileRef g_bk_botaosi_model_file;
extern struct CLPSBlock s_obj_bk_botaosi_clps;

extern s8 g_current_sublevel;
extern u8 g_current_star_id;

extern "C" {
int angle_delta(int a, int b);
}
int is_star_collected_in_cur_level(int star_id);

daObjBk_Botaosi_c::~daObjBk_Botaosi_c()
{ }

void daObjBk_Botaosi_c::on_hit_by_mega_char(daPly_c& player)
{
    if (m_state >= STATE_FALL)
        return;
    player.inc_mega_kill_count();
    m_state = STATE_FALL;
    m_wobble_timer = OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES;
}

#pragma long_calls on
void daObjBk_Botaosi_c::on_kicked(dActor_c& other)
{
    handle_hit(&other);
}
#pragma long_calls off

#pragma long_calls on
void daObjBk_Botaosi_c::on_attacked2(dActor_c& other)
{
    handle_hit(&other);
}
#pragma long_calls off

void daObjBk_Botaosi_c::handle_hit(dActor_c* other)
{
    int diff;
    s16 angle;

    if (m_state >= STATE_FALL)
        return;
    if (m_state == STATE_STAND)
        m_state++;

    angle = vec3_horz_angle(&m_pos, &other->m_pos);
    diff = angle_delta(angle, m_angle.y);
    if (diff < DEG(45)) {
        m_knock_dir = -1;
    } else {
        if (diff < DEG(45)) {
        } else if (diff < DEG(135)) {
            return;
        }
        m_knock_dir = 1;
    }

    if (m_state == STATE_WOBBLE) {
        if (m_wobble_timer >= OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT) {
            if (other->m_pos.y > m_pos.y + FX32_CONST(100))
                m_state++;
        }
    }
    m_wobble_timer = OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES;
}

void daObjBk_Botaosi_c::update_shadow()
{
    u16 yaw;
    int lean = 0;
    int sine = FX_SinIdx((u16)m_angle.x >> 4);
    int tilt = FX_MUL(sine, FX32_CONST(2000));
    yaw = DEG(180);
    if (tilt <= 0) {
        yaw += DEG(180);
        tilt = -tilt;
    }
    lean = lean + tilt;
    matrix4_x3_from_rotation_y(&m_shadow_mat, (s16)(m_angle.y + yaw));
    {
        int front = m_front_pos.x;
        int cosine = FX_CosIdx((u16)(s16)(m_angle.y + yaw) >> 4);
        m_shadow_mat.t.x = (front + FX_MUL(cosine, (lean >> 1))) >> 3;
    }
    m_shadow_mat.t.y = m_front_pos.y >> 3;
    {
        int front = m_front_pos.z;
        int sine2 = FX_SinIdx((u16)(s16)(m_angle.y + yaw) >> 4);
        m_shadow_mat.t.z = (front + FX_MUL(sine2, (lean >> 1))) >> 3;
    }
    if (m_state >= STATE_FALL)
        m_shadow_mat.t.y = m_front_floor_y >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model, m_shadow_mat, FX32_CONST(200), FX32_CONST(300), lean, OBJ_BK_BOTAOSI_SHADOW_ALPHA
    );
}

void daObjBk_Botaosi_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjBk_Botaosi_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    g_bk_botaosi_model_file.release();
    g_bk_botaosi_collision_file.release();
    return 1;
}

int daObjBk_Botaosi_c::render()
{
    m_model.render(0);
    return 1;
}

int daObjBk_Botaosi_c::behavior()
{
    switch (m_state) {
        case STATE_STAND:
            break;
        case STATE_WOBBLE: {
            unsigned short ang = m_wobble_ang;
            int s = FX_SinIdx(ang >> 4);
            int amp = m_knock_dir;
            int prod = amp * s;
            int d = FX_MUL(prod, m_wobble_timer);
            m_angle.x = d;
            if (m_wobble_timer <= 0) {
                m_angle.x = 0;
                m_wobble_ang = 0;
                m_state = STATE_STAND;
            } else {
                m_wobble_timer -= 8;
            }
            m_wobble_ang += DEG(5.625);
            break;
        }
        case STATE_FALL: {
            int amt = m_knock_dir << 0x17;
            m_fall_ang_vel += amt >> 16;
            m_angle.x += m_fall_ang_vel;
            if (m_knock_dir == -1) {
                if (m_angle.x < -DEG(90)) {
                    m_angle.x = -DEG(90);
                    m_fall_ang_vel = 0;
                    m_state++;

                    FxVec3 pos;
                    pos.x = m_pos.x;
                    pos.y = m_pos.y;
                    pos.z = m_pos.z;
                    earthquake(pos, FX32_CONST(8192));
                    Audio::play_bank3(NCS_SE_SCT_WALL_HIT, m_cam_space_pos);
                }
            } else {
                m_jump_speed += FX32_CONST(2);
                m_pos.y += m_jump_speed;
                int limit = m_original_pos_y + FX32_CONST(70);
                if (m_pos.y > limit) {
                    m_pos.y = limit;
                }
                if (m_angle.x > DEG(90)) {
                    m_angle.x = DEG(90);
                    m_fall_ang_vel = 0;
                    m_state++;

                    FxVec3 pos;
                    pos.x = m_pos.x;
                    pos.y = m_pos.y;
                    pos.z = m_pos.z;
                    earthquake(pos, FX32_CONST(8192));
                    Audio::play_bank3(NCS_SE_SCT_WALL_HIT, m_cam_space_pos);
                }
            }
            break;
        }
        case STATE_FALLEN:
            break;
        default:
            break;
    }

    update_model_matrix();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    update_shadow();
    return 1;
}

int daObjBk_Botaosi_c::init_resources()
{
    FxVec3 a, b, c, d;
    int one;

    m_model.set_file(dExtSimpleModel_c::load_file(g_bk_botaosi_model_file), 1, -1);
    m_shadow_model.init_cuboid();
    update_model_matrix();
    update_clsn_pos_and_rot();
    m_mesh_collider.set_file(
            dBgW_Kc::load_file(g_bk_botaosi_collision_file),
            m_clsn_mat,
            FX32_CONST(1.0),
            m_angle.y,
            s_obj_bk_botaosi_clps
    );

    m_angle.y += DEG(180);
    a.x = 0;
    a.y = 0;
    a.z = -FX32_CONST(250);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&a, &g_scratch_mtx, &b);
    vec3_add(&c, &b, &m_pos);
    c.y += FX32_CONST(20);

    dBgCh_Gnd gnd;
    gnd.set_obj_and_pos(c, 0);
    m_front_floor_y = c.y;
    if (gnd.detect_clsn() != 0)
        m_front_floor_y = gnd.clsn_y;

    a.x = 0;
    a.y = 0;
    a.z = FX32_CONST(50);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    MTX_MultVec43(&a, &g_scratch_mtx, &b);
    vec3_add(&d, &b, &m_pos);

    one = 1;
    m_front_pos.x = d.x;
    m_front_pos.y = d.y;
    m_front_pos.z = d.z;
    m_original_pos_y = m_pos.y;
    m_knock_dir = one;

    if (g_current_sublevel == SUBLEVEL_BATTAN_KING_MAP
        && (g_current_star_id == 1 || is_star_collected_in_cur_level(one) == 0)
        && m_pos.y >= FX32_CONST(3500)) {
        return 0;
    }
    return 1;
}

daObjBk_Botaosi_c* da_obj_bk_botaosi_c_class_init()
{
    return new daObjBk_Botaosi_c();
}

ModelFileRef g_bk_botaosi_model_file(ASSET_BK_BOTAOSI_BMD);
CollisionFileRef g_bk_botaosi_collision_file(ASSET_BK_BOTAOSI_KCL);
