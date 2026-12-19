enum DaObjSeesawCAssetId {
    ASSET_OBJ_SEESAW_BMD = 0x048a,
    ASSET_OBJ_SEESAW_KCL = 0x048b,
    ASSET_B_SI_SO_BMD = 0x05a5,
    ASSET_B_SI_SO_KCL = 0x05a6,
    ASSET_KM1_SHISO_BMD = 0x0657,
    ASSET_KM1_SHISO_KCL = 0x0658,
    ASSET_KM2_YOKOSHISO_BMD = 0x066d,
    ASSET_KM2_YOKOSHISO_KCL = 0x066e,
    ASSET_KM3_SHISO_BMD = 0x0685,
    ASSET_KM3_SHISO_KCL = 0x0686,
    ASSET_KM3_YOKOSHISO_BMD = 0x0687,
    ASSET_KM3_YOKOSHISO_KCL = 0x0688,
    ASSET_RC_SHISO_BMD = 0x06ad,
    ASSET_RC_SHISO_KCL = 0x06ae
};

#pragma defer_codegen off

#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "game/actors/platform/seesaw.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_SEESAW = 0x1c,
    ACTOR_BOMB_SEESAW = 0x27,
    ACTOR_RC_SEESAW = 0x80,
    ACTOR_KM1_SEESAW = 0x85,
    ACTOR_KM2_YOKOSEESAW = 0x8f,
    ACTOR_KM3_SEESAW = 0x95,
    ACTOR_KM3_YOKOSEESAW = 0x96,
    ACTOR_PLAYER = 0xbf
};

enum {
    FLAG_OFF_SCREEN = 8
};

enum {
    MAX_PITCH = 0x2000
};

enum {
    MEGA_POUND_SCALE = 0x2000
};

enum {
    TILT_SOUND = NCS_SE_SCL_BRIDGESLOPE
};
#define SEESAW_WEIGHT_PARAM_MASK 3
#define SEESAW_SPRING_RATE 6
#define SEESAW_SPRING_DAMPING 3
#define SEESAW_SPRING_LIMIT 3
#define SEESAW_TILT_SOUND_SPEED 0xa
#define SEESAW_RISE_RATE 0xa3
#define SEESAW_FALL_RATE 0x51
#define SEESAW_VARIANT_KM1 2
#define SEESAW_VARIANT_KM2_YOKO 3
#define SEESAW_VARIANT_KM3 4
#define SEESAW_VARIANT_KM3_YOKO 5
#define SEESAW_VARIANT_RC 6

extern const int s_seesaw_weight_scales[4] = { 0x1000, 0x800, 0x1800, 0x1000 };

struct SeesawAssets {
    SharedFileRef* model_file;
    SharedFileRef* clsn_file;
    CLPSBlock* clps;
};

extern SeesawAssets s_seesaw_assets[7];

daObjSeesaw_c::~daObjSeesaw_c()
{ }

int daObjSeesaw_c::get_actor_weight(dActor_c* other)
{
    int scale = s_seesaw_weight_scales[other->param1 & SEESAW_WEIGHT_PARAM_MASK];
    unsigned isPlayer = (other->actor_id_value == ACTOR_PLAYER);
    if (isPlayer == 0)
        return scale;
    if (((daPly_c*)other)->m_is_mega != 0)
        scale = MEGA_POUND_SCALE;
    return scale;
}

void daObjSeesaw_c::on_ground_pounded(dActor_c& other)
{
    dActor_c* b = &other;
    FxVec3* b_pos = &b->m_pos;
    int dist = vec3_dist(&m_pos, b_pos);
    s16 angle = vec3_horz_angle(&m_pos, b_pos);
    int weight;
    s16 diff;

    m_pounded_this_frame = 1;
    weight = get_actor_weight(b);
    diff = angle_delta(angle, m_angle.y);

    m_angle.x += (s16)(FX_MUL(FX_MUL(dist, weight), FX_CosIdx((u16)diff >> 4)) / 0x1000);
    if (m_angle.x > MAX_PITCH)
        m_angle.x = MAX_PITCH;
    if (m_angle.x < -MAX_PITCH)
        m_angle.x = -MAX_PITCH;
}

int daObjSeesaw_c::spring_angle(short* angle, short* speed, int target, short thresh, short accel, short mult)
{
    short old = *angle;
    *angle += *speed;
    if (*angle == target || ((*angle - target) * (old - target) < 0 && *speed > -thresh && *speed < thresh)) {
        *angle = target;
        *speed = 0;
        return 1;
    }
    if (*angle >= target)
        accel = -accel;
    if (*speed * accel < 0)
        accel *= mult;
    *speed += accel;
    return 0;
}

void daObjSeesaw_c::update_model_matrix()
{
    matrix4_x3_from_rotation_xyz_ext(&m_model.mat4x3, m_angle.x, m_angle.y, m_angle.z);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
}

int daObjSeesaw_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();
    s_seesaw_assets[m_variant].model_file->release();
    s_seesaw_assets[m_variant].clsn_file->release();
    return 1;
}

int daObjSeesaw_c::render()
{
    m_model.render(0);
    return 1;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

int daObjSeesaw_c::behavior()
{
    if (is_off_screen(this)) {
        if (m_mesh_collider.is_enabled())
            m_mesh_collider.disable();
        return 1;
    }
    if (m_pounded_this_frame == 0) {
        spring_angle(
                &m_angle.x,
                &m_angle_x_speed,
                0,
                SEESAW_SPRING_RATE,
                SEESAW_SPRING_DAMPING,
                SEESAW_SPRING_LIMIT
        );
    }
    {
        int s = m_angle_x_speed;
        if (s < 0)
            s = (short)-s;
        if (s > SEESAW_TILT_SOUND_SPEED) {
            m_tilt_sound = Audio::play_long(m_tilt_sound, NCS_SEQARC_SCENE, TILT_SOUND, m_cam_space_pos, 0);
        }
    }
    if (m_angle.x > MAX_PITCH)
        m_angle.x = MAX_PITCH;
    if (m_angle.x < -MAX_PITCH)
        m_angle.x = -MAX_PITCH;
    update_model_matrix();
    if (is_clsn_in_range(0, 0))
        update_clsn_pos_and_rot();
    m_pounded_this_frame = 0;
    return 1;
}

int daObjSeesaw_c::init_resources()
{
    void* f;
    switch (actor_id_value) {
        case ACTOR_SEESAW:
            m_variant = 0;
            break;
        case ACTOR_BOMB_SEESAW:
            m_variant = 1;
            break;
        case ACTOR_KM1_SEESAW:
            m_variant = SEESAW_VARIANT_KM1;
            break;
        case ACTOR_KM2_YOKOSEESAW:
            m_variant = SEESAW_VARIANT_KM2_YOKO;
            break;
        case ACTOR_KM3_SEESAW:
            m_variant = SEESAW_VARIANT_KM3;
            break;
        case ACTOR_KM3_YOKOSEESAW:
            m_variant = SEESAW_VARIANT_KM3_YOKO;
            break;
        case ACTOR_RC_SEESAW:
            m_variant = SEESAW_VARIANT_RC;
            break;
    }
    f = dExtSimpleModel_c::load_file(*s_seesaw_assets[m_variant].model_file);
    m_model.set_file((BMDFile*)f, 1, -1);
    update_model_matrix();
    update_clsn_pos_and_rot();
    {
        int i = m_variant;
        f = dBgW_Kc::load_file(*s_seesaw_assets[i].clsn_file);
        m_mesh_collider.set_file(
                (KCLFile*)f, m_clsn_mat, FX32_CONST(1.0), m_angle.y, *s_seesaw_assets[i].clps
        );
    }

    m_mesh_collider.set_before_clsn_callback(&dBgW::update_pos_with_transform);
    m_mesh_collider.set_stood_on_callback((::on_stood_upon)&on_stood_upon);
    return 1;
}

void daObjSeesaw_c::on_stood_on(dActor_c* other)
{
    FxVec3* op = &other->m_pos;
    int dist = vec3_dist(&m_pos, op);
    int ang = vec3_horz_angle(&m_pos, op);
    m_pounded_this_frame = 1;
    int r = get_actor_weight(other);

    m_angle.x += m_angle_x_speed;
    int x = FX_MUL(dist, r);
    s16 d = (s16)angle_delta(ang, m_angle.y);
    int y = FX_MUL(x, FX_CosIdx((u16)d >> 4));

    int acc;
    if (m_angle_x_speed * x < 0)
        acc = FX_MUL(y, SEESAW_RISE_RATE);
    else
        acc = FX_MUL(y, SEESAW_FALL_RATE);

    s16 dv = acc / 0x1000;
    m_angle_x_speed += dv;
    s16 lim = FX_MUL(r, FX32_CONST(50)) / FX32_CONST(1);
    if (m_angle_x_speed > lim)
        m_angle_x_speed = lim;
    if (m_angle_x_speed < -lim)
        m_angle_x_speed = -lim;
}

#pragma push
#pragma long_calls on
void daObjSeesaw_c::on_stood_upon(void* collider, daObjSeesaw_c* self, dActor_c* other)
{
    self->on_stood_on(other);
}
#pragma pop

daObjSeesaw_c* da_obj_seesaw_c_class_init_rc_seesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_km3_yokoseesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_km3_seesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_km2_yokoseesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_km1_seesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_bomb_seesaw()
{
    return new daObjSeesaw_c();
}

daObjSeesaw_c* da_obj_seesaw_c_class_init_seesaw()
{
    return new daObjSeesaw_c();
}

ModelFileRef g_obj_seesaw_model_file(ASSET_OBJ_SEESAW_BMD);
ModelFileRef g_b_si_so_model_file(ASSET_B_SI_SO_BMD);
ModelFileRef g_km1_shiso_model_file(ASSET_KM1_SHISO_BMD);
ModelFileRef g_km2_yokoshiso_model_file(ASSET_KM2_YOKOSHISO_BMD);
ModelFileRef g_km3_shiso_model_file(ASSET_KM3_SHISO_BMD);
ModelFileRef g_km3_yokoshiso_model_file(ASSET_KM3_YOKOSHISO_BMD);
ModelFileRef g_rc_shiso_model_file(ASSET_RC_SHISO_BMD);
CollisionFileRef g_obj_seesaw_collision_file(ASSET_OBJ_SEESAW_KCL);
CollisionFileRef g_b_si_so_collision_file(ASSET_B_SI_SO_KCL);
CollisionFileRef g_km1_shiso_collision_file(ASSET_KM1_SHISO_KCL);
CollisionFileRef g_km2_yokoshiso_collision_file(ASSET_KM2_YOKOSHISO_KCL);
CollisionFileRef g_km3_shiso_collision_file(ASSET_KM3_SHISO_KCL);
CollisionFileRef g_km3_yokoshiso_collision_file(ASSET_KM3_YOKOSHISO_KCL);
CollisionFileRef g_rc_shiso_collision_file(ASSET_RC_SHISO_KCL);
