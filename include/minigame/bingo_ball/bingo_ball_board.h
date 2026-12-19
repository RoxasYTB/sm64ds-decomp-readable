#ifndef CMGSMARTBALL_BOARD_C_H
#define CMGSMARTBALL_BOARD_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_board_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();
    cMgSmartball_board_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_board_c() {}

    int  any_line_active();
    void paint_cell(int idx, int *pos);
    void claim_cell(int idx);
    static void shuffle_cells();

    u8 m_cells[9]; 

    s32 m_cell_flip_angle[9]; 

    u8  m_cell_highlight[9]; 

    u8  pad_069[3];

    s32 m_line_timer[8]; 

    u8  m_line_scored[8]; 

    s32 m_fanfare_timer;  

    s32 m_lines_scored;   
};

typedef char CMgSmartballBoardCSizeMustBe0x9c[sizeof(cMgSmartball_board_c) == 0x9c ? 1 : -1];

#endif
