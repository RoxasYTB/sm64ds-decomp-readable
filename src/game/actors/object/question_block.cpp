enum DaObjHatenaBlockCAssetId {
    ASSET_HATENA_BOX_BMD = 0x0463,
    ASSET_HATENA_KARABOX_BCA = 0x0464,
    ASSET_HATENA_KARABOX_BMD = 0x0465,
    ASSET_OBJ_CAP_BOX_L_BMD = 0x0466,
    ASSET_OBJ_CAP_BOX_M_BMD = 0x0467,
    ASSET_OBJ_CAP_BOX_W_BMD = 0x0468,
    ASSET_HATENA_BOX_KCL = 0x800d,
    ASSET_OBJ_HATENA_Y_BOX_BMD = 0x800e
};

#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "game/actors/object/question_block.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "game/actors/trigger/secret_spot.h"
#include "game/camera/camera.h"
#include "game/actors/item/koopa_shell.h"
#include "game/actors/enemy/bob_omb.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS 4

#define OBJ_HATENA_BLOCK_STAR_MARKER_TYPE 2

#define OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID 0x19

#define OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES 7
#define OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES 300
#define OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES 180

#define OBJ_HATENA_BLOCK_COUNT_PARAM_SHIFT 8
#define OBJ_HATENA_BLOCK_COUNT_PARAM_MASK 0xff
#define OBJ_HATENA_BLOCK_CONTENT_UNSET 0xff
#define OBJ_HATENA_BLOCK_COUNT_UNSET 0xff
#define OBJ_HATENA_BLOCK_SQUASH_Y 0x999
#define OBJ_HATENA_BLOCK_SQUASH_Y_BASE 0x666
#define OBJ_HATENA_BLOCK_BOUNCE_UP 13
#define OBJ_HATENA_BLOCK_CAP_PARAM 0x12
#define OBJ_HATENA_BLOCK_SHELL_SPEED 0x3320
#define OBJ_HATENA_BLOCK_SPRAY_SPREAD 0x1800
#define OBJ_HATENA_BLOCK_STAR_PARAM_FLAG 0x40
#define OBJ_HATENA_BLOCK_BOMB_PARAM 4
#define OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES 60
#define OBJ_HATENA_BLOCK_COIN_PARAM 2
#define OBJ_HATENA_BLOCK_NO_DIRECTION 0xff
#define OBJ_HATENA_BLOCK_COIN_SPEED_BASE 100
#define OBJ_HATENA_BLOCK_COIN_SPEED_RANGE 50
#define OBJ_HATENA_BLOCK_PERCENT 100

#define OBJ_HATENA_BLOCK_CLSN_SCALE 0x199

#define OBJ_HATENA_BLOCK_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

#define BLOCK_KIND_HATENA 0
#define BLOCK_KIND_ITEM 1
#define BLOCK_KIND_VS_ITEM 2
#define BLOCK_KIND_CAP_M 3
#define BLOCK_KIND_CAP_W 4
#define BLOCK_KIND_CAP_L 5

struct CLPSBlock;
struct KCLFile;
struct BCAFile;

typedef void (daObjHatenaBlock_c::*PMF)();
struct Entry {
    PMF pmf[2];
};

enum {
    ACTOR_HATENA_BLOCK = 20,
    ACTOR_ITEM_BLOCK = 21,
    ACTOR_VS_ITEM_BLOCK = 22,
    ACTOR_CAP_BLOCK_M = 23,
    ACTOR_CAP_BLOCK_W = 24,
    ACTOR_CAP_BLOCK_L = 25,
    ACTOR_STAR = 178,
    ACTOR_BOMBHEI = 206,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_ONEUPKINOKO = 276,
    ACTOR_SCALEUP_KINOKO = 277,
    ACTOR_SHELL = 285,
    ACTOR_COIN = 288,
    ACTOR_POWER_UP_ITEM = 306,
    ACTOR_SECRET_COIN = 329,
    ACTOR_FEATHER = 345
};

enum {
    HATENA_SWITCH_PRESSED_FLAG = 0x80000000
};

extern "C" {
extern signed char g_current_sublevel;
extern int g_water_height;
extern unsigned char g_game_mode;
extern dCamera_c* g_camera;
extern char gZeroRotation[];

extern ModelFileRef g_luigi_cap_model_file;
extern ModelFileRef g_wario_cap_model_file;
extern ModelFileRef g_one_up_mushroom_model_file;
extern ModelFileRef g_bombhei_model_file;
extern ModelFileRef g_shell_green_model_file;
extern ModelFileRef g_scale_up_kinoko_model_file;
extern ModelFileRef g_mario_cap_model_file;
extern ModelFileRef g_feather_model_file;
extern ModelFileRef g_p_flower_open_model_file;
extern ModelFileRef g_p_flower_close_model_file;

extern CLPSBlock g_hatena_block_clps;

extern void hold_d_a_obj_hatena_block(void* thiz, void* kcl, void* mtx, int fix, short s, void* clps);
}
void get_prize_spawn_pos(FxVec3* dst, daObjHatenaBlock_c* src);

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_actor_id(dActor_c* actor, int id)
{
    return actor->actor_id_value == id;
}

ModelFileRef g_obj_hatena_y_box_model_file(ASSET_OBJ_HATENA_Y_BOX_BMD);
ModelFileRef g_hatena_box_model_file(ASSET_HATENA_BOX_BMD);
ModelFileRef g_hatena_karabox_model_file(ASSET_HATENA_KARABOX_BMD);
ModelFileRef g_obj_cap_box_m_model_file(ASSET_OBJ_CAP_BOX_M_BMD);
ModelFileRef g_obj_cap_box_l_model_file(ASSET_OBJ_CAP_BOX_L_BMD);
ModelFileRef g_obj_cap_box_w_model_file(ASSET_OBJ_CAP_BOX_W_BMD);
AnimationFileRef g_hatena_karabox_animation_file(ASSET_HATENA_KARABOX_BCA);
CollisionFileRef g_hatena_box_collision_file(ASSET_HATENA_BOX_KCL);

Entry s_hatena_block_states[3] = {
    { &daObjHatenaBlock_c::enter_idle, &daObjHatenaBlock_c::update_idle },
    { &daObjHatenaBlock_c::enter_bouncing, &daObjHatenaBlock_c::update_bouncing },
    { &daObjHatenaBlock_c::enter_popped, &daObjHatenaBlock_c::update_popped },
};
PMF s_hatena_block_prize_spawners[8][4] = {
    { &daObjHatenaBlock_c::spawn_prize_coins,
      &daObjHatenaBlock_c::spawn_prize_coins,
      &daObjHatenaBlock_c::spawn_prize_coins,
      &daObjHatenaBlock_c::spawn_prize_coins },
    { &daObjHatenaBlock_c::spawn_prize_star,
      &daObjHatenaBlock_c::spawn_prize_star,
      &daObjHatenaBlock_c::spawn_prize_star,
      &daObjHatenaBlock_c::spawn_prize_star },
    { &daObjHatenaBlock_c::spawn_prize1_up,
      &daObjHatenaBlock_c::spawn_prize1_up,
      &daObjHatenaBlock_c::spawn_prize1_up,
      &daObjHatenaBlock_c::spawn_prize1_up },
    { &daObjHatenaBlock_c::spawn_prize_shell,
      &daObjHatenaBlock_c::spawn_prize_shell,
      &daObjHatenaBlock_c::spawn_prize_shell,
      &daObjHatenaBlock_c::spawn_prize_shell },
    { &daObjHatenaBlock_c::spawn_prize_scale_up_kinoko,
      &daObjHatenaBlock_c::spawn_prize_scale_up_kinoko,
      &daObjHatenaBlock_c::spawn_prize_scale_up_kinoko,
      &daObjHatenaBlock_c::spawn_prize_scale_up_kinoko },
    { &daObjHatenaBlock_c::spawn_prize_feather,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item },
    { &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item },
    { &daObjHatenaBlock_c::spawn_prize_bob_omb,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item,
      &daObjHatenaBlock_c::spawn_prize_power_up_item },
};
PMF s_hatena_block_vs_prize_spawners[1][4] = {
    { &daObjHatenaBlock_c::spawn_prize_feather,
      &daObjHatenaBlock_c::spawn_prize_feather,
      &daObjHatenaBlock_c::spawn_prize_feather,
      &daObjHatenaBlock_c::spawn_prize_feather },
};

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_vs_item_block()
{
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_hatena_block()
{
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_item_block()
{
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_cap_block_m()
{
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_cap_block_l()
{
    return new daObjHatenaBlock_c();
}

daObjHatenaBlock_c* da_obj_hatena_block_c_class_init_cap_block_w()
{
    return new daObjHatenaBlock_c();
}

int daObjHatenaBlock_c::init_resources()
{
    void* model_file = 0;
    switch (actor_id_value - ACTOR_HATENA_BLOCK) {
        case BLOCK_KIND_HATENA:
            model_file = dExtSimpleModel_c::load_file(g_hatena_box_model_file);
            m_anm_model.set_file(
                    dExtSimpleModel_c::load_file(g_hatena_karabox_model_file),
                    1,
                    OBJ_HATENA_BLOCK_HATENA_KARABOX_POLYGON_ID
            );
            m_anm_model.set_anim(
                    dExtFrameCtrl_c::load_file(g_hatena_karabox_animation_file), ANIM_LOOP, FX32_ONE, 0
            );
            dExtSimpleModel_c::load_file(g_bombhei_model_file);
            break;
        case BLOCK_KIND_ITEM:
        case BLOCK_KIND_VS_ITEM:
            model_file = dExtSimpleModel_c::load_file(g_obj_hatena_y_box_model_file);
            break;
        case BLOCK_KIND_CAP_M:
            model_file = dExtSimpleModel_c::load_file(g_obj_cap_box_m_model_file);
            dExtSimpleModel_c::load_file(g_mario_cap_model_file);
            dExtSimpleModel_c::load_file(g_bombhei_model_file);
            break;
        case BLOCK_KIND_CAP_L:
            model_file = dExtSimpleModel_c::load_file(g_obj_cap_box_l_model_file);
            dExtSimpleModel_c::load_file(g_luigi_cap_model_file);
            dExtSimpleModel_c::load_file(g_bombhei_model_file);
            break;
        case BLOCK_KIND_CAP_W:
            model_file = dExtSimpleModel_c::load_file(g_obj_cap_box_w_model_file);
            dExtSimpleModel_c::load_file(g_wario_cap_model_file);
            dExtSimpleModel_c::load_file(g_bombhei_model_file);
            break;
    }

    m_model.set_file((BMDFile*)model_file, 1, -1);
    m_shadow_model.init_cuboid();
    change_state(STATE_IDLE);
    m_terminal_velocity = -FX32_CONST(60);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    update_model_matrix();
    update_mesh_collider();
    m_shadow_mat = m_model.mat4x3;
    {
        KCLFile* kcl = dBgW_Kc::load_file(g_hatena_box_collision_file);
        m_mesh_collider.set_file(
                kcl, m_clsn_mat, OBJ_HATENA_BLOCK_CLSN_SCALE, m_angle.y, g_hatena_block_clps
        );
    }
    m_home_pos_y = m_pos.y;
    m_content_type = (unsigned char)create_param;
    if (m_content_type == OBJ_HATENA_BLOCK_CONTENT_UNSET)
        m_content_type = 0;
    if (m_content_type == CONTENT_STAR) {
        mStarId = (unsigned char)(create_param >> 8);
        if (mStarId == STAR_ID_NONE)
            mStarId = 0;
        m_star_tracked = track_star(mStarId, OBJ_HATENA_BLOCK_STAR_MARKER_TYPE);
    }

    if (is_actor_id(this, ACTOR_VS_ITEM_BLOCK)) {
        m_content_type = 0;
        dExtSimpleModel_c::load_file(g_feather_model_file);
    }

    if (is_actor_id(this, ACTOR_HATENA_BLOCK) || is_actor_id(this, ACTOR_ITEM_BLOCK)) {
        switch (m_content_type) {
            case CONTENT_COINS:
            case CONTENT_STAR:
                break;
            case CONTENT_SHELL:
                dExtSimpleModel_c::load_file(g_shell_green_model_file);
                break;
            case CONTENT_ONEUP:
                dExtSimpleModel_c::load_file(g_one_up_mushroom_model_file);
                break;
            case CONTENT_SCALEUP_KINOKO:
                dExtSimpleModel_c::load_file(g_scale_up_kinoko_model_file);
                break;
            case CONTENT_POWER_UP_7:
                dExtSimpleModel_c::load_file(g_p_flower_open_model_file);
                dExtSimpleModel_c::load_file(g_p_flower_close_model_file);
                dExtSimpleModel_c::load_file(g_bombhei_model_file);
                break;
            case CONTENT_POWER_UP_5:
                dExtSimpleModel_c::load_file(g_feather_model_file);
                dExtSimpleModel_c::load_file(g_p_flower_open_model_file);
                dExtSimpleModel_c::load_file(g_p_flower_close_model_file);
                break;
            case CONTENT_POWER_UP_6:
                dExtSimpleModel_c::load_file(g_p_flower_open_model_file);
                dExtSimpleModel_c::load_file(g_p_flower_close_model_file);
                break;
        }
    }
    return 1;
}

int daObjHatenaBlock_c::behavior()
{
    call_state_update();
    if (m_state != STATE_POPPED) {
        update_pos(0);
        if (m_pos.y <= m_home_pos_y)
            m_pos.y = m_home_pos_y;
        update_model_matrix();
        update_drop_shadow();
    }
    m_mesh_collider.set_clip_radius(FX32_CONST(140));
    m_mesh_collider.set_clip_offset_y(FX32_CONST(70));
    if (m_state != STATE_IDLE) {
        if (m_mesh_collider.is_enabled() != 0) {
            m_mesh_collider.disable();
        }
    } else if ((g_save_block.file.file_flags & HATENA_SWITCH_PRESSED_FLAG) == 0
               && is_actor_id(this, ACTOR_HATENA_BLOCK)) {
        m_anm_model.advance();
        if (m_mesh_collider.is_enabled() != 0) {
            m_mesh_collider.disable();
        }
    } else if (IsVsMode()) {
        if (m_mesh_collider.is_enabled() == 0) {
            m_mesh_collider.enable_for(this);
        }
    } else if (g_current_sublevel == SUBLEVEL_RAINBOW_CRUISE) {
        if (is_clsn_in_range(FX32_CONST(1120), FX32_CONST(70)) != 0) {
            update_mesh_collider();
        }
    } else if (is_clsn_in_range(FX32_CONST(280), FX32_CONST(70)) != 0) {
        update_mesh_collider();
    }
    return 1;
}

int daObjHatenaBlock_c::render()
{
    if (m_state != STATE_POPPED) {
        if ((g_save_block.file.file_flags & HATENA_SWITCH_PRESSED_FLAG) == 0
            && is_actor_id(this, ACTOR_HATENA_BLOCK))
            m_anm_model.render(0);
        else
            m_model.render(&m_scale);
    }
    return 1;
}

int daObjHatenaBlock_c::cleanup_resources()
{
    if (m_mesh_collider.is_enabled())
        m_mesh_collider.disable();

    if (is_actor_id(this, ACTOR_VS_ITEM_BLOCK))
        g_feather_model_file.release();

    if (is_actor_id(this, ACTOR_HATENA_BLOCK) || is_actor_id(this, ACTOR_ITEM_BLOCK)) {
        switch (m_content_type) {
            case CONTENT_STAR:
                untrack_star(m_star_tracked);
                break;
            case CONTENT_SHELL:
                g_shell_green_model_file.release();
                break;
            case CONTENT_ONEUP:
                g_one_up_mushroom_model_file.release();
                break;
            case CONTENT_SCALEUP_KINOKO:
                g_scale_up_kinoko_model_file.release();
                break;
            case CONTENT_POWER_UP_7:
                g_p_flower_open_model_file.release();
                g_p_flower_close_model_file.release();
                g_bombhei_model_file.release();
                break;
            case CONTENT_POWER_UP_5:
                g_feather_model_file.release();
                g_p_flower_open_model_file.release();
                g_p_flower_close_model_file.release();
                break;
            case CONTENT_POWER_UP_6:
                g_p_flower_open_model_file.release();
                g_p_flower_close_model_file.release();
                break;
        }
    }

    switch (actor_id_value - ACTOR_HATENA_BLOCK) {
        case BLOCK_KIND_HATENA:
            g_hatena_box_model_file.release();
            g_hatena_karabox_model_file.release();
            g_hatena_karabox_animation_file.release();
            g_bombhei_model_file.release();
            break;
        case BLOCK_KIND_ITEM:
        case BLOCK_KIND_VS_ITEM:
            g_obj_hatena_y_box_model_file.release();
            break;
        case BLOCK_KIND_CAP_M:
            g_obj_cap_box_m_model_file.release();
            g_mario_cap_model_file.release();
            g_bombhei_model_file.release();
            break;
        case BLOCK_KIND_CAP_L:
            g_obj_cap_box_l_model_file.release();
            g_luigi_cap_model_file.release();
            g_bombhei_model_file.release();
            break;
        case BLOCK_KIND_CAP_W:
            g_obj_cap_box_w_model_file.release();
            g_wario_cap_model_file.release();
            g_bombhei_model_file.release();
    }
    g_hatena_box_collision_file.release();
    return 1;
}

void daObjHatenaBlock_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = (m_pos.y + m_bounce_y_offs) >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    if (g_save_block.file.file_flags & HATENA_SWITCH_PRESSED_FLAG)
        return;
    if (!is_actor_id(this, ACTOR_HATENA_BLOCK))
        return;
    m_anm_model.mat4x3 = m_model.mat4x3;
}

void daObjHatenaBlock_c::update_drop_shadow()
{
    int shadow_scale, height, padded_height;

    if (!is_off_screen(this) || IsVsMode())
        m_floor_y = get_floor_y();
    height = m_pos.y - m_floor_y;
    if (height <= FX32_CONST(1.0))
        height = FX32_CONST(1.0);
    shadow_scale = FX_MUL(height, FX32_CONST(0.09375));
    shadow_scale = FX32_CONST(180.0) - shadow_scale;
    padded_height = height + FX32_CONST(532);
    if (shadow_scale < FX32_CONST(10.0))
        shadow_scale = FX32_CONST(10.0);
    if (padded_height < FX32_CONST(512))
        padded_height = FX32_CONST(512);
    m_clip_offset_y = -((int)((height + FX32_CONST(20)) + ((unsigned)(height + FX32_CONST(20)) >> 31)) >> 1);
    m_clip_radius = (int)(padded_height + ((unsigned)padded_height >> 31)) >> 4;
    shadow_scale = FX_MUL(shadow_scale, m_scale.x);
    matrix4_x3_from_rotation_y(&m_shadow_mat, m_angle.y);
    m_shadow_mat.t.x = m_pos.x >> 3;
    m_shadow_mat.t.y = (m_pos.y - FX32_CONST(32)) >> 3;
    m_shadow_mat.t.z = m_pos.z >> 3;
    drop_shadow_scale_xyz(
            m_shadow_model,
            m_shadow_mat,
            shadow_scale,
            height + FX32_CONST(20),
            shadow_scale,
            OBJ_HATENA_BLOCK_SHADOW_ALPHA
    );
}

void daObjHatenaBlock_c::update_mesh_collider()
{
    m_clsn_mat = m_model.mat4x3;
    m_clsn_mat.t.x = m_pos.x;
    m_clsn_mat.t.y = m_pos.y + m_bounce_y_offs;
    m_clsn_mat.t.z = m_pos.z;
    m_mesh_collider.transform(m_clsn_mat, m_angle.y);
}

void daObjHatenaBlock_c::call_state_update()
{
    int j = m_state;
    (this->*s_hatena_block_states[j].pmf[1])();
}

void daObjHatenaBlock_c::change_state(int i)
{
    m_state = i;
    int j = m_state;
    (this->*s_hatena_block_states[j].pmf[0])();
}

void daObjHatenaBlock_c::enter_idle()
{
    m_bounce_y_offs = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_vert_accel = -FX32_CONST(8);
}

void daObjHatenaBlock_c::update_idle()
{
    daPly_c* player;
    if (!(g_save_block.file.file_flags & HATENA_SWITCH_PRESSED_FLAG)) {
        if (is_actor_id(this, ACTOR_HATENA_BLOCK))
            return;
    }
    player = closest_player();
    if (player->m_is_mega == 0)
        return;
    if (vec3_horz_dist(&m_pos, &player->m_pos) >= FX32_CONST(200))
        return;
    if (m_pos.y <= player->m_pos.y)
        return;
    on_hit_by_mega_char(*player);
}

void daObjHatenaBlock_c::enter_bouncing()
{
    FxVec3 pos = m_pos;
    earthquake(pos, FX32_CONST(1500));
    m_bounce_ang = DEG(90);
    m_bounce_timer = OBJ_HATENA_BLOCK_ENTER_BOUNCING_BOUNCE_TIMER_FRAMES;
}

void daObjHatenaBlock_c::update_bouncing()
{
    FxVec3 pos;
    int ch;
    u16 typ;
    dActor_c* held;
    get_prize_spawn_pos(&pos, this);
    if (dec_if_above0_short(&m_bounce_timer) != 0) {
        m_scale.y = FX_MUL(FX_SinIdx((u16)m_bounce_ang >> 4) + FX32_ONE, OBJ_HATENA_BLOCK_SQUASH_Y)
                + OBJ_HATENA_BLOCK_SQUASH_Y_BASE;
        m_scale.x = FX_MUL(FX32_ONE - FX_SinIdx((u16)m_bounce_ang >> 4), FX32_ONE) + FX32_CONST(1.0);
        m_scale.z = m_scale.x;
        m_bounce_y_offs = (FX32_ONE - FX_SinIdx((u16)m_bounce_ang >> 4)) * OBJ_HATENA_BLOCK_BOUNCE_UP;
        m_bounce_ang += DEG(22.5);

        return;
    }
    held = m_held_actor;
    if (held != 0) {
        if (held->actor_id_value == ACTOR_SECRET_COIN)
            ((daSCoin_c*)held)->collect();
        m_held_actor = 0;
    }
    Audio::play_bank3(NCS_SE_SCT_BIGSWITCH, m_cam_space_pos);
    ParticleFx::EffectSystem::new_simple(PTCL_BLOCK_BREAK_A, pos.x, pos.y, pos.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BLOCK_BREAK_B, pos.x, pos.y, pos.z);
    typ = actor_id_value;
    switch (typ - ACTOR_HATENA_BLOCK) {
        case BLOCK_KIND_ITEM:
        case BLOCK_KIND_VS_ITEM:
            ParticleFx::EffectSystem::new_simple(PTCL_ITEM_BLOCK_BREAK, pos.x, pos.y, pos.z);
            break;
        case BLOCK_KIND_HATENA:
            ParticleFx::EffectSystem::new_simple(PTCL_HATENA_BLOCK_BREAK, pos.x, pos.y, pos.z);
            break;
        case BLOCK_KIND_CAP_M:
        case BLOCK_KIND_CAP_W:
        case BLOCK_KIND_CAP_L:
            ParticleFx::EffectSystem::new_simple(PTCL_CAP_BLOCK_BREAK, pos.x, pos.y, pos.z);
            break;
    }
    ch = m_hitter_param;
    if (ch < 0)
        ch = 0;
    else if (ch > OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1)
        ch = OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS - 1;
    typ = actor_id_value;
    switch (typ - ACTOR_HATENA_BLOCK) {
        case BLOCK_KIND_ITEM: {
            PMF(*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = s_hatena_block_prize_spawners;
            u8 content = m_content_type;
            (this->*tbl[content][0])();
            break;
        }
        case BLOCK_KIND_VS_ITEM: {
            PMF(*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = s_hatena_block_vs_prize_spawners;
            u8 content = m_content_type;
            if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS)
                ch = 0;
            (this->*tbl[content][ch])();
            break;
        }
        case BLOCK_KIND_HATENA:
            if (SaveImage::has_player_lost_cap() == 0 || g_current_sublevel == SUBLEVEL_HABATAKE) {
                PMF(*tbl)[OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS] = s_hatena_block_prize_spawners;
                u8 content = m_content_type;
                if (ch >= OBJ_HATENA_BLOCK_NUM_PRIZE_KINDS)
                    ch = 0;
                (this->*tbl[content][ch])();
            } else {
                spawn_prize_bob_omb();
            }
            break;
        case BLOCK_KIND_CAP_M:
            if (SaveImage::has_player_lost_cap() == 0)
                spawn_prize_mario_cap(0, OBJ_HATENA_BLOCK_CAP_PARAM);
            else
                spawn_prize_bob_omb();
            break;
        case BLOCK_KIND_CAP_L:
            if (SaveImage::has_player_lost_cap() == 0)
                spawn_prize_mario_cap(1, OBJ_HATENA_BLOCK_CAP_PARAM);
            else
                spawn_prize_bob_omb();
            break;
        case BLOCK_KIND_CAP_W:
            if (SaveImage::has_player_lost_cap() == 0)
                spawn_prize_mario_cap(2, OBJ_HATENA_BLOCK_CAP_PARAM);
            else
                spawn_prize_bob_omb();
            break;
    }
    change_state(STATE_POPPED);
}

void daObjHatenaBlock_c::enter_popped()
{
    m_bounce_timer = OBJ_HATENA_BLOCK_ENTER_POPPED_BOUNCE_TIMER_FRAMES;
    m_vert_accel = -FX32_CONST(8);
}

void daObjHatenaBlock_c::update_popped()
{
    int r = dec_if_above0_short(&m_bounce_timer);
    if (r != 0)
        return;
    r = dist_to_c_player();
    if (r <= FX32_CONST(100))
        return;
    change_state(STATE_IDLE);
}

void daObjHatenaBlock_c::on_ground_pounded(dActor_c& other)
{
    if (m_state == STATE_BOUNCING)
        return;
    int r = is_hit_blocked();
    if (r != 0)
        return;
    m_hitter_param = other.create_param;
    change_state(STATE_BOUNCING);
}

void daObjHatenaBlock_c::on_attacked1(dActor_c& other)
{
    int v = m_state;
    if (v != STATE_BOUNCING) {
        if (!is_hit_blocked()) {
            int val = other.create_param;
            m_hitter_param = val;
            change_state(STATE_BOUNCING);
        }
    }
}

void daObjHatenaBlock_c::on_kicked(dActor_c& other)
{
    if (m_state == STATE_BOUNCING)
        return;
    int r = is_hit_blocked();
    if (r != 0)
        return;
    m_hitter_param = other.create_param;
    change_state(STATE_BOUNCING);
}

void daObjHatenaBlock_c::on_hit_by_mega_char(daPly_c& player)
{
    if (m_state == STATE_BOUNCING)
        return;
    if (is_hit_blocked() != 0)
        return;
    player.inc_mega_kill_count();
    m_hitter_param = player.create_param;
    change_state(STATE_BOUNCING);
}

void daObjHatenaBlock_c::on_hit_from_underneath(dActor_c& other)
{
    if (m_state != STATE_BOUNCING) {
        m_vert_accel = -FX32_CONST(8);
        m_speed.y = FX32_CONST(30);
        if (!is_hit_blocked()) {
            m_hitter_param = other.create_param;
            change_state(STATE_BOUNCING);
        }
    }
}

void get_prize_spawn_pos(FxVec3* dst, daObjHatenaBlock_c* src)
{
    int z = src->m_pos.z;
    int lifted_y = src->m_pos.y + FX32_CONST(50);
    dst->x = src->m_pos.x;
    dst->y = lifted_y;
    dst->z = z;
}

int daObjHatenaBlock_c::get_floor_y()
{
    FxVec3 pos(m_pos.x, m_pos.y + FX32_CONST(40), m_pos.z);
    dBgCh_Gnd rg;
    rg.set_obj_and_pos(pos, 0);
    rg.m_probe_height = FX32_CONST(1000);
    int r = m_pos.y;
    if (rg.detect_clsn())
        r = rg.clsn_y;
    return r;
}

void daObjHatenaBlock_c::spawn_prize_mario_cap(int character, int cap_param)
{
    FxVec3 pos;
    int rnd;
    dActor_c* o;
    dCamera_c* g;
    get_prize_spawn_pos(&pos, this);
    o = dActor_c::spawn(ACTOR_OBJ_MARIO_CAP, cap_param | (character << 8), pos, 0, m_area_id, -1);
    if (o == 0)
        return;
    g = g_camera;
    FxVec3 vel(0, FX32_CONST(17), 0);
    rnd = random_int_internal(&g_actor_rng.value);
    {
        int vsum = rnd + (g->m_angle_y + DEG(180));
        o->m_prev_angle.x = 0;
        o->m_prev_angle.y = (short)vsum;
        o->m_prev_angle.z = 0;
        o->m_horz_speed = OBJ_HATENA_BLOCK_SHELL_SPEED;
        o->m_speed.x = vel.x;
        o->m_speed.y = vel.y;
        o->m_speed.z = vel.z;
    }
}

void daObjHatenaBlock_c::spawn_prize_coins()
{
    FxVec3 pos;
    get_prize_spawn_pos(&pos, this);
    int count = (create_param >> OBJ_HATENA_BLOCK_COUNT_PARAM_SHIFT) & OBJ_HATENA_BLOCK_COUNT_PARAM_MASK;
    if (count == OBJ_HATENA_BLOCK_COUNT_UNSET)
        count = 1;
    FxVec3 from = pos;
    spawn_coin_spray(&from, count, OBJ_HATENA_BLOCK_SPRAY_SPREAD, 0);
    kill_and_track_in_death_table();
}

void daObjHatenaBlock_c::spawn_prize_star()
{
    FxVec3 pos;
    get_prize_spawn_pos(&pos, this);
    dActor_c::spawn(ACTOR_STAR, mStarId | OBJ_HATENA_BLOCK_STAR_PARAM_FLAG, pos, 0, m_area_id, -1);
    mark_for_destruction();
}

void daObjHatenaBlock_c::spawn_prize1_up()
{
    struct FxVec3 pos;
    get_prize_spawn_pos(&pos, this);
    dActor_c::spawn(ACTOR_ONEUPKINOKO, 0, pos, 0, m_area_id, -1);
    kill_and_track_in_death_table();
}

void daObjHatenaBlock_c::spawn_prize_scale_up_kinoko()
{
    FxVec3 v;
    get_prize_spawn_pos(&v, this);
    signed char cc = m_area_id;
    dActor_c::spawn(ACTOR_SCALEUP_KINOKO, 0, v, (const Vector316*)0, cc, -1);
}

void daObjHatenaBlock_c::spawn_prize_shell()
{
    FxVec3 v;
    get_prize_spawn_pos(&v, this);
    void* a = dActor_c::spawn(ACTOR_SHELL, 0, v, 0, m_area_id, -1);
    if (a)
        ((daShl_c*)a)->m_despawn_timer = OBJ_HATENA_BLOCK_SPAWN_PRIZE_SHELL_DESPAWN_TIMER_FRAMES;
}

void daObjHatenaBlock_c::spawn_prize_feather()
{
    struct FxVec3 pos;
    struct Vector316 rot;
    get_prize_spawn_pos(&pos, this);

    rot.x = *(u16*)(gZeroRotation);
    rot.y = *(u16*)(gZeroRotation + 2);
    rot.z = *(u16*)(gZeroRotation + 4);
    if (IsVsMode()) {
        rot.y = m_angle.y;
    } else {
        rot.y = g_camera->m_angle_y + DEG(90);
    }
    dActor_c::spawn(ACTOR_FEATHER, 0, pos, &rot, m_area_id, -1);
}

void daObjHatenaBlock_c::spawn_prize_power_up_item()
{
    FxVec3 v;
    get_prize_spawn_pos(&v, this);
    dActor_c::spawn(ACTOR_POWER_UP_ITEM, 0u, v, 0, m_area_id, -1);
}

void daObjHatenaBlock_c::spawn_prize_bob_omb()
{
    FxVec3 v;
    get_prize_spawn_pos(&v, this);
    daBmb_c* a = (daBmb_c*)dActor_c::spawn(ACTOR_BOMBHEI, OBJ_HATENA_BLOCK_BOMB_PARAM, v, 0, m_area_id, -1);
    if (a == 0)
        return;
    a->chase_closest_player();
    a->light_fuse(OBJ_HATENA_BLOCK_BOMB_FUSE_FRAMES);
}

void daObjHatenaBlock_c::spawn_coin_spray(FxVec3* pos, int n, unsigned int speed, short base_angle)
{
    dActor_c* a;
    int dir;
    unsigned int rnd;
    unsigned int q;
    int prev_dir = OBJ_HATENA_BLOCK_NO_DIRECTION;
    int i = 0;

    if (n <= 0)
        return;

    do {
        a = dActor_c::spawn(ACTOR_COIN, OBJ_HATENA_BLOCK_COIN_PARAM, *pos, 0, m_area_id, -1);
        if (a != 0) {
            do {
                rnd = random_int_internal(&g_actor_rng.value);
                dir = (int)((rnd >> 0x10) << 0x1b) >> 0x10;
            } while (dir == prev_dir);
            rnd = random_int_internal(&g_actor_rng.value);
            a->m_prev_angle.x = 0;
            q = rnd >> 0x10;
            speed = (speed * (q % OBJ_HATENA_BLOCK_COIN_SPEED_RANGE + OBJ_HATENA_BLOCK_COIN_SPEED_BASE))
                    / OBJ_HATENA_BLOCK_PERCENT;
            prev_dir = dir;
            a->m_prev_angle.y = base_angle + dir;
            a->m_prev_angle.z = 0;
            a->m_horz_speed = speed;
        }
        i++;
    } while (i < n);
}

int daObjHatenaBlock_c::is_hit_blocked()
{
    if (g_current_sublevel == SUBLEVEL_WATER_CITY) {
        if ((m_home_pos_y - FX32_CONST(50)) <= g_water_height)
            return 1;
    } else {
        if (g_current_sublevel == SUBLEVEL_METAL_SWITCH)
            return 0;
        if (closest_player()->m_is_underwater)
            return 1;
    }
    return 0;
}

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_vs_item_block = {
    da_obj_hatena_block_c_class_init_vs_item_block, 0x16, 0x28, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_hatena_block = {
    da_obj_hatena_block_c_class_init_hatena_block, 0x14, 0x26, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_item_block = {
    da_obj_hatena_block_c_class_init_item_block, 0x15, 0x27, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_cap_block_m = {
    da_obj_hatena_block_c_class_init_cap_block_m, 0x17, 0x29, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_cap_block_l = {
    da_obj_hatena_block_c_class_init_cap_block_l, 0x19, 0x2b, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};

extern "C" SpawnInfo<daObjHatenaBlock_c> g_profile_cap_block_w = {
    da_obj_hatena_block_c_class_init_cap_block_w, 0x18, 0x2a, 0x2, 0x60000, 0x100000, 0x1000000, 0x1000000
};
