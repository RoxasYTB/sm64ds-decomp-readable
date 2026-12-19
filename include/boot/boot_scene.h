#ifndef DSCBOOT_C_H
#define DSCBOOT_C_H

#include "game/scene/scene_base.h"

struct dScBoot_c : dScene_c {
    u16 m_fade_timer;
    u8 m_state;
    u8 m_selected_button;
    u8 m_button_flash_timer;
    u8 m_input_lock_timer;
    u8 m_erase_effect_timer;
    u8 pad_057[0x1];

    virtual ~dScBoot_c();

    virtual s32 init_resources();
    virtual s32 behavior();

    void update_button_palettes();
};

typedef char DScBootCSizeMustBe0x58[sizeof(dScBoot_c) == 0x58 ? 1 : -1];

#endif
