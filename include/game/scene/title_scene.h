#ifndef DSCTITLE_C_H
#define DSCTITLE_C_H

#include "game/scene/scene_base.h"

struct dScTitle_c : dScene_c {
    u16 m_repeat_delay;

    virtual ~dScTitle_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();
    void title_scroll_level_list();
};

typedef char DScTitleCSizeMustBe0x54[sizeof(dScTitle_c) == 0x54 ? 1 : -1];

#endif
