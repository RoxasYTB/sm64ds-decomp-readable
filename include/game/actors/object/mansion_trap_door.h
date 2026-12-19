#ifndef DATRSTRAP_C_H
#define DATRSTRAP_C_H

#define BOOKSHELF_STATE_WAIT_BOOKS 0
#define BOOKSHELF_STATE_OPEN_CHIME 1
#define BOOKSHELF_STATE_SLIDE 2
#define BOOKSHELF_STATE_WAIT_CHIME_END 3

#define BOOKSHELF_BOOKS_MASK 7
#define BOOKSHELF_BOOKS_ALL 7
#define BOOKSHELF_FLAG_PLAYER_NEAR 8
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "game/actor/game_actor.h"

struct daTrsTrap_c : dActor_c {
    dExtSimpleModel_c m_model;

    dActor_c *m_standing_actor;

    u32 m_parent_unique_id;
    Vector3 m_home_pos;
    s16 m_ang_vel_x;
    s16 m_ang_vel_y;
    s16 m_ang_vel_z;
    u8  pad_13e[0x2];

    s32 m_index;
    s32 m_rise_progress;
    u32 m_sound_handle;
    u16 m_state_timer;
    u16 m_sound_timer;
    u8  m_state;

    u8  m_step_index;
    u8  m_init_latch;

    u8  m_occupied_flag;
    u8 m_unused_flag;

    u8  m_triggered;
    u8  m_visible;

    u8  m_book_flags;
    s8  m_saved_area_id;
    u8  pad_159[0x3];
    dBgW_KcMbg m_moving_mesh_collider;
    Matrix4x3 m_clsn_mat;

    virtual ~daTrsTrap_c();
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void update_staircase();
    void update_tilting_trap();
    void update_bookshelf();
    void update_merry_go_round();

    void update_model_transform();
    void update_clsn_matrix();
    int settle_staircase(int);
    void update_occupied_flag();

    static void on_mesh_clsn_touch(dBgW *, dActor_c *, dActor_c *);
    void latch_standing_actor(dActor_c *);
    void on_book_switch(int m);
};

typedef char DaTrsTrapCSizeMustBe0x354[sizeof(daTrsTrap_c) == 0x354 ? 1 : -1];

#endif
