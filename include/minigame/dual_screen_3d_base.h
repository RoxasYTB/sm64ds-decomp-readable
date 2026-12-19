#ifndef DSCMGD3DBASE_C_H
#define DSCMGD3DBASE_C_H
#include "minigame/minigame_scene_base.h"
#include "game/stage/stage_scene.h"
#include "minigame/minigame_camera.h"

struct dScMgD3DBase_c : dScMgBase_c {
    virtual ~dScMgD3DBase_c() {}

    dScMgD3DBase_c() : m_draw_sub_screen(0) {}

    void operator delete(void *ptr) {
        Memory::deallocate(ptr, GAME_HEAP_PTR);
    }

    virtual bool before_init_resources();
    virtual void after_init_resources(u32 vf_success);
    virtual void after_cleanup_resources(u32 vf_success);
    virtual int  before_behavior();
    virtual int  before_render();
    virtual void after_render(u32 vf_success);
    virtual int  on_graph_callback2();
    virtual int  on_graph_callback3();
    virtual int  get_display_mode();
    virtual void open_menu();
    virtual void close_menu();
    virtual void save_screen_for_menu();
    virtual void restore_screen_from_menu();
    virtual void init_sub_screen_bg();
    virtual void init_engines();

    s32 m_saved_sub_obj_bank;
    u16 m_draw_sub_screen;   

    u8 pad_4666[0x6];

    MgCamera m_cameras[2];
    dPa_c m_particle;                  

    s32  m_unused_tail_word;                    
};

typedef char DScMgD3DBaseCSizeMustBe0x5004[sizeof(dScMgD3DBase_c) == 0x5004 ? 1 : -1];

#endif
