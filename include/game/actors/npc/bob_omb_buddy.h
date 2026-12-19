#ifndef DAREDBOMBHEI_C_H
#define DAREDBOMBHEI_C_H

#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "game/actor/game_actor.h"

struct daPly_c;

struct daRedBombhei_c : dActor_c {
    dCcAc_c     md_cc_ac_c;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;
    daPly_c *m_talk_player;
    u32         m_shutter_id;
    Matrix4x3   m_shadow_mat;
    Vector3     m_saved_cam_look_at;
    Vector3     m_saved_cam_pos;
    s32         m_state;
    u8          m_cutscene_step;
    u8          pad_1e9;
    u8          m_cannon_opened;
    u8          m_msg_page;
    u16         m_prev_msg_page_state;
    u8 m_msg_hint;
    u8          pad_1ef;

    virtual ~daRedBombhei_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_cannon_opening();
    void enter_cannon_opening();
    void update_talk();
    void enter_talk();
    void update_idle();
    void enter_idle();
    void change_state(int state);
    void update_state();
    void show_talk_message(int msgID, u8 msg_flag);
    int is_character_specific();
    int is_red_coin_role();
    int is_cannon_role();
    int pan_camera_to_shutter();
    int pan_camera_back();
    int step_camera_point(Vector3 *cur, Vector3 *target);
    void update_model_transform();
};

typedef char DaRedBombheiCSizeMustBe0x1f0[
    sizeof(daRedBombhei_c) == 0x1f0 ? 1 : -1];

#endif
