enum DaBgSnwmnCAssetId {
    ASSET_BIG_SNOWMAN_BODY_BMD = 0x02ad,
    ASSET_BIG_SNOWMAN_HEAD_BMD = 0x02af,
    ASSET_BIG_SNOWMAN_SMILE_BTP = 0x02b0
};

#include "game/actors/npc/big_snowman.h"
#include "game/actor/spawn_params.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"

#include "engine/math/matrix_stack.h"
#include "game/stage/area_ids.h"

#define ACTOR_BIG_SNOWMAN_HEAD 273

#define BGSNWMN_SHADOW_ALPHA 15

int is_star_collected_in_level(s8 level_id, int star_id);

extern ModelFileRef gda_bg_snwmn_big_snowman_body_model_file;
extern ModelFileRef gda_bg_snwmn_big_snowman_head_model_file;
extern TexPatternFileRef gda_bg_snwmn_big_snowman_smile_texture_sequence_file;
extern FxVec3 s_big_snowman_body_offset;

daBgSnwmn_c* da_bg_snwmn_c_class_init()
{
    return new daBgSnwmn_c();
}

extern "C" SpawnInfo<daBgSnwmn_c> g_profile_big_snowman
        = { da_bg_snwmn_c_class_init, 0x0110, 0x0083, 3, 1, 0x0012c000, 0x01000000, 0x00001000 };

s32 daBgSnwmn_c::init_resources()
{
    FxVec3 pos;
    void* model;

    if (is_star_collected_in_level(SUBLEVEL_SNOW_MT, 5) == 0) {
        dActor_c::spawn(ACTOR_BIG_SNOWMAN_HEAD, 0, m_pos, &m_angle, m_area_id, -1);
        mark_for_destruction();
    }

    model = dExtSimpleModel_c::load_file(gda_bg_snwmn_big_snowman_head_model_file);
    m_model1.set_file((BMDFile*)model, 1, 1);
    model = dExtSimpleModel_c::load_file(gda_bg_snwmn_big_snowman_body_model_file);
    m_model2.set_file((BMDFile*)model, 1, 1);

    dExtAnmTexPat_c::load_file(gda_bg_snwmn_big_snowman_smile_texture_sequence_file);
    dExtAnmTexPat_c::prepare(
            *(BMDFile*)gda_bg_snwmn_big_snowman_head_model_file.file_ptr,
            *(BTPFile*)gda_bg_snwmn_big_snowman_smile_texture_sequence_file.file_ptr
    );
    m_tex_seq.set_file(
            *(BTPFile*)gda_bg_snwmn_big_snowman_smile_texture_sequence_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );

    if (m_shadow.init_cylinder() == 0)
        return 0;

    m_cyl_clsn.init(
            this,
            s_big_snowman_body_offset,
            FX32_CONST(195),
            FX32_CONST(380),
            DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT,
            0
    );

    pos.x = m_pos.x;
    pos.y = m_pos.y;
    pos.z = m_pos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(pos, 0);
    if (ground.detect_clsn())
        m_pos.y = ground.clsn_y;
    else
        m_pos.y = pos.y;
    m_pos.y += FX32_CONST(195);
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_scale.x = FX32_CONST(1.5);
    m_scale.y = FX32_CONST(1.5);
    m_scale.z = FX32_CONST(1.5);
    update_model_transform();
    return 1;
}

s32 daBgSnwmn_c::behavior()
{
    m_tex_seq.advance();
    m_cyl_clsn.set_pos_relative_to_actor(s_big_snowman_body_offset);
    m_cyl_clsn.clear();
    m_cyl_clsn.refresh_frame();
    return 1;
}

s32 daBgSnwmn_c::render()
{
    m_tex_seq.refresh_frame(m_model1.data);
    m_model1.render(&m_scale);
    m_model2.render(&m_scale);
    return 1;
}

void daBgSnwmn_c::on_pending_destroy()
{ }

s32 daBgSnwmn_c::cleanup_resources()
{
    gda_bg_snwmn_big_snowman_head_model_file.release();
    gda_bg_snwmn_big_snowman_body_model_file.release();
    gda_bg_snwmn_big_snowman_smile_texture_sequence_file.release();
    return 1;
}

void daBgSnwmn_c::update_model_transform()
{
    matrix4_x3_from_rotation_y(&m_model1.mat4x3, m_angle.y);
    m_model1.mat4x3.t.x = m_pos.x >> 3;
    m_model1.mat4x3.t.y = (m_pos.y + FX32_CONST(315)) >> 3;
    m_model1.mat4x3.t.z = m_pos.z >> 3;

    matrix4_x3_from_rotation_y(&m_model2.mat4x3, m_angle.y);
    m_model2.mat4x3.t.x = m_pos.x >> 3;
    m_model2.mat4x3.t.y = m_pos.y >> 3;
    m_model2.mat4x3.t.z = m_pos.z >> 3;

    drop_shadow_rad_height(m_shadow, m_model2.mat4x3, FX32_CONST(230), FX32_CONST(300), BGSNWMN_SHADOW_ALPHA);
}

ModelFileRef gda_bg_snwmn_big_snowman_body_model_file(ASSET_BIG_SNOWMAN_BODY_BMD);
ModelFileRef gda_bg_snwmn_big_snowman_head_model_file(ASSET_BIG_SNOWMAN_HEAD_BMD);
TexPatternFileRef gda_bg_snwmn_big_snowman_smile_texture_sequence_file(ASSET_BIG_SNOWMAN_SMILE_BTP);
FxVec3 s_big_snowman_body_offset(0, -0x50000, 0);
