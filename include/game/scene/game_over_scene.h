#ifndef DSCGAMEOVER_C_H
#define DSCGAMEOVER_C_H

#include "game/scene/scene_base.h"

struct dScGameOver_c : dScene_c {
    s16 m_glyph_x[8];
    s16 m_glyph_y[8];
    u16 m_glyph_delay[8];
    s16 m_glyph_unused[8];

    u8 m_cursor_state;
    u8 m_selection;
    u8 m_commit_timer;
    u8 m_flash_timer;
    u8 m_intro_phase;
    u8 pad_095[0x3];

    virtual ~dScGameOver_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void update_intro();
    void update_button_palettes(int unselect_all);
};

typedef char DScGameOverCSizeMustBe0x98[sizeof(dScGameOver_c) == 0x98 ? 1 : -1];

#endif
