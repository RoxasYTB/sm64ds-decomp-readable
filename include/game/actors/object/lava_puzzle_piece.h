#ifndef DAOBJFL_PUZZLE_C_H
#define DAOBJFL_PUZZLE_C_H
#include "game/actor/terrain_actor.h"

enum {
    PIECE_STATE_INIT = 0,
    PIECE_STATE_WAIT = 1,
    PIECE_STATE_MOVE_NEG_X = 2,
    PIECE_STATE_MOVE_POS_X = 3,
    PIECE_STATE_MOVE_NEG_Z = 4,
    PIECE_STATE_MOVE_POS_Z = 5
};

struct daObjFl_Puzzle_c : dBgActor_c {
    u32 m_coin_mgr_id;

    const s8 *m_step_script;
    u8 m_step_index;
    u8 pad_329[0x3];
    s32 m_unused_word;

    s32 m_shake_offset_y;
    u16 m_step_timer;    
    u8 m_state;
    u8 m_type;

    u8 m_had_clsn;
    u8 m_step_active;   
    u8 m_can_spawn_coin;

    virtual ~daObjFl_Puzzle_c() {}

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void spawn_coin();
    void state_move_pos_z();
    void state_move_neg_z();
    void state_move_pos_x();
    void state_move_neg_x();
    void state_wait();
    void state_init();
    void shake_then_slide(int dx, int dz, int slide_ticks);
    void mark_touched_by_player(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void advance_step_script();
    void update_clsn_matrix();
    void update_model_matrix();
};

typedef char DaObjFlPuzzleCSizeMustBe0x33c[sizeof(struct daObjFl_Puzzle_c) == 0x33c ? 1 : -1];

#endif
