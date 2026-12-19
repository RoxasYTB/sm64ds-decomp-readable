#ifndef DSCENE_C_H
#define DSCENE_C_H

#include "game/framework/process_base.h"

struct dFdBrightness_c;

extern "C" mHeap::Heap_t* GAME_HEAP_PTR;

#define FADE_COLOR_BLACK 0x0000
#define FADE_COLOR_WHITE 0x7fff

#define ENTRY_START_NEW         0
#define ENTRY_START_FROM_COURSE 1
#define ENTRY_START_REMATCH     2

struct dScene_c : dBase_c {
    dScene_c();

    virtual ~dScene_c()
    { }

    void operator delete(void* ptr)
    {
        Memory::deallocate(ptr, GAME_HEAP_PTR);
    }

    virtual bool before_init_resources();
    virtual void after_init_resources(u32 vf_success);
    virtual int before_cleanup_resources();
    virtual void after_cleanup_resources(u32 vf_success);
    virtual int before_behavior();
    virtual void after_behavior(u32 vf_success);
    virtual int before_render();
    virtual void after_render(u32 vf_success);

    bool reset_faders_and_sound();

    static void set_faders(dFdBrightness_c* fader);
    static void set_and_stop_color_fader();
    static void start_scene_fade(u32 scene_id, u32 param, u16 fade_color);
    static int set_scene_to_spawn(u32 scene_id, u32 param);
    static int spawn_if_necessary();
    static void prepare_to_spawn_boot();
    static void initialise3_d_graphics();
    static void reset_hardware_registers();
};

inline dScene_c::dScene_c()
{
    pause_flags |= FBASE_PAUSE_CHILDREN;
    pause_flags |= FBASE_HIDE_CHILDREN;
}

typedef char DSceneCSizeMustBe0x50[sizeof(dScene_c) == 0x50 ? 1 : -1];

#endif
