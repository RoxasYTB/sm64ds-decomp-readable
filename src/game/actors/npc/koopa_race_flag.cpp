enum DaRFlagCAssetId {
    ASSET_OBJ_RACE_FLAG_BMD = 0x0488,
    ASSET_OBJ_RACE_FLAG_WAIT_BCA = 0x0489
};

#include "game/actors/npc/koopa_race_flag.h"
#include "game/game_decls.h"
#include "game/stage/course_timer.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define R_FLAG_BEHAVIOR_VICTORY_TIMER_FRAMES_LIMIT 90
#define R_FLAG_ACTOR_PLAYER 191
#define R_FLAG_GOAL_BGM_RATE 0x8777
#define R_FLAG_CLSN_RADIUS 0x35555
#define R_FLAG_TOUCH_CHECK_OFF 0xff

struct BMDFile;
struct BCAFile;

extern CourseTimer g_race_timer;

extern ModelFileRef g_obj_race_flag_model_file;
extern AnimationFileRef g_obj_race_flag_wait_animation_file;

#pragma defer_codegen off

daRFlag_c::~daRFlag_c()
{ }

void daRFlag_c::update_model_matrix()
{
    matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
    m_anm_model.mat4x3.t.x = m_pos.x >> 3;
    m_anm_model.mat4x3.t.y = (m_pos.y + FX32_CONST(60)) >> 3;
    m_anm_model.mat4x3.t.z = m_pos.z >> 3;
}

int daRFlag_c::cleanup_resources()
{
    g_obj_race_flag_model_file.release();
    g_obj_race_flag_wait_animation_file.release();
    return 1;
}

int daRFlag_c::render()
{
    m_anm_model.render(0);
    return 1;
}

int daRFlag_c::behavior()
{
    unsigned int id;
    dActor_c* a;
    int b;

    if (m_has_touched_flag == 0) {
        id = md_cc_ac_c.other_owner;
        if (id != 0) {
            a = dActor_c::find_with_id(id);
            if (a != 0) {
                b = a->actor_id_value;
                b = b == R_FLAG_ACTOR_PLAYER;
                if (b) {
                    m_has_touched_flag = 1;
                    g_race_timer.stop_timer();
                    m_victory_timer = 1;
                    Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
                }
            }
        }
    }

    if (m_victory_timer != 0) {
        m_victory_timer += 1;
        if (m_victory_timer >= R_FLAG_BEHAVIOR_VICTORY_TIMER_FRAMES_LIMIT) {
            if (Audio::play_sub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, R_FLAG_GOAL_BGM_RATE, 0) != 0) {
                m_victory_timer = 0;
            }
        }
    }

    m_anm_model.advance();
    update_model_matrix();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daRFlag_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_obj_race_flag_model_file), 1, -1);
    m_anm_model.set_anim(
            dExtFrameCtrl_c::load_file(g_obj_race_flag_wait_animation_file), ANIM_LOOP, FX32_ONE, 0
    );
    md_cc_ac_c.init(
            this,
            R_FLAG_CLSN_RADIUS,
            FX32_CONST(660),
            DCC_CHAR_PROJECTILE | DCC_CHAR_BODY | DCC_PLAYER_INTERACT | DCC_HANDSTAND,
            0
    );
    m_has_touched_flag = R_FLAG_TOUCH_CHECK_OFF;
    m_victory_timer = 0;
    return 1;
}

daRFlag_c* da_r_flag_c_class_init(void)
{
    return new daRFlag_c();
}

ModelFileRef g_obj_race_flag_model_file(ASSET_OBJ_RACE_FLAG_BMD);
AnimationFileRef g_obj_race_flag_wait_animation_file(ASSET_OBJ_RACE_FLAG_WAIT_BCA);
