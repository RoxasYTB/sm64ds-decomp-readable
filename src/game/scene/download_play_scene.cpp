#include "game/scene/download_play_scene.h"
#include "game/actor/profile_ids.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"
#include "engine/task/background_job.h"
#include "game/game_decls.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "engine/heap/heap_core.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
#include "engine/file/archive_ids.h"

#define MB_SCREEN_CENTER_X       128
#define MB_WAVE_CENTER_Y         128
#define MB_WAVE_SHIFT            10
#define MB_BACKDROP_WHITE        0xffff
#define MB_TILE_BYTES            0x20
#define MB_OBJ_FIRST_TILE        0x94
#define MB_PLTT_BYTES            0x20
#define MB_PLTT5_OFFSET          0xa0
#define MB_STEP_WAIT_LOAD_SIGNAL 0
#define MB_STEP_WAIT_JOB         1
#define MB_STEP_UNUSED_2         2
#define MB_STEP_UNUSED_3         3
#define MB_STEP_START_LOAD       4
#define MB_STEP_WAIT_LOAD        5
#define MB_STEP_WAIT_FILES       6
#define MB_STEP_WAIT_HANDSHAKE   7
#define MB_STEP_DONE             8

#define MB_STILL_FRAMES 120
#define MB_TIMEOUT_FRAMES        5400

extern "C" {
u8 s_multiboot_obj_palette[32] = {
    0x7f, 0x1a, 0x00, 0x00, 0x9c, 0x7f, 0xb5, 0x7e, 0x31, 0x7e, 0xac, 0x7d, 0x28, 0x7d, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
u8 s_multiboot_obj_tiles_lz[356] = {
    0x10, 0x40, 0x05, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x4f, 0x44, 0x44, 0x44, 0x82, 0x10, 0x07, 0x5f,
    0x55, 0x55, 0x55, 0x5f, 0x00, 0x05, 0x5f, 0x63, 0x4f, 0x00, 0x03, 0x10, 0x07, 0xf5, 0x55, 0x55, 0x10,
    0x17, 0x00, 0x1e, 0x74, 0xf4, 0x10, 0x07, 0x00, 0x1e, 0x00, 0x11, 0x66, 0x20, 0x03, 0x65, 0x56, 0xc2,
    0x30, 0x03, 0x10, 0x17, 0x1f, 0x11, 0x11, 0x11, 0xa0, 0x3f, 0x1f, 0xd8, 0xb0, 0x3f, 0x00, 0x1e, 0xf1,
    0xf0, 0x3f, 0x70, 0x3f, 0xbf, 0xbb, 0xbb, 0x5a, 0xbb, 0xa0, 0x3f, 0xbf, 0xb0, 0x3f, 0x00, 0x1e, 0xfb,
    0xd0, 0x3f, 0xf5, 0x4f, 0x5f, 0x30, 0x03, 0x00, 0x00, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0x50, 0x01,
    0xe9, 0xf0, 0x7f, 0xf0, 0x7f, 0xb0, 0x7f, 0xff, 0x20, 0x03, 0xf5, 0x5f, 0x30, 0x03, 0xf2, 0xf0, 0x51,
    0xf0, 0x01, 0xf0, 0x01, 0x90, 0x01, 0xb1, 0xaa, 0x70, 0x03, 0xa1, 0x00, 0x99, 0x11, 0x11, 0xa1, 0x99,
    0xa1, 0xaa, 0xaa, 0x00, 0x99, 0x81, 0x99, 0x99, 0x99, 0x11, 0x98, 0x99, 0x04, 0x99, 0xaa, 0x19, 0x00,
    0x00, 0x50, 0x03, 0x99, 0x18, 0x81, 0x10, 0x03, 0x11, 0x11, 0x99, 0xaa, 0xaa, 0x1a, 0x00, 0x1e, 0x00,
    0x18, 0x99, 0x99, 0x89, 0x11, 0x11, 0x71, 0x88, 0x02, 0x88, 0x10, 0x11, 0x87, 0x88, 0x00, 0x00, 0x08,
    0x00, 0xae, 0x00, 0x08, 0x00, 0x00, 0x08, 0x00, 0x00, 0x08, 0x00, 0x58, 0x10, 0x03, 0x00, 0x00, 0x88,
    0x88, 0x17, 0x11, 0x88, 0x78, 0x11, 0x01, 0xab, 0x00, 0x06, 0x00, 0x00, 0x06, 0x00, 0x00, 0x06, 0x00,
    0x00, 0x06, 0x30, 0x1c, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01,
    0xf0, 0x01, 0xf0, 0x01, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01,
    0xf0, 0x01, 0xf0, 0x01, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01,
    0xf0, 0x01, 0xf0, 0x01, 0xfd, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0x80, 0x01, 0x02, 0xe3,
    0x66, 0xa0, 0x03, 0xff, 0x02, 0xe4, 0x94, 0x13, 0x53, 0xa7, 0x50, 0x03, 0x13, 0x03, 0x94, 0x13, 0x00,
    0x33, 0xb0, 0x03, 0xff, 0x40, 0x3f, 0x54, 0x13, 0xf0, 0x3f, 0x30, 0x3f, 0x54, 0x13, 0xf0, 0x3f, 0x30,
    0x3f, 0x53, 0x93, 0xff, 0x53, 0xe7, 0x50, 0x03, 0x50, 0x3f, 0x53, 0x93, 0xf0, 0xd1, 0xf0, 0x01, 0xf0,
    0x01, 0xa0, 0xff, 0xf8, 0xf0, 0x7f, 0xa0, 0x7f, 0x73, 0xeb, 0x10, 0x03, 0xd0, 0x7f, 0x00, 0x00,
};
u8 s_multiboot_obj_palette5[32] = {
    0x44, 0x76, 0xff, 0x02, 0x7f, 0x1e, 0x7b, 0x18, 0x7f, 0x39, 0xff, 0x7f, 0x9c, 0x73, 0xd6, 0x5a,
    0xc6, 0x18, 0x00, 0x00, 0x00, 0x00, 0xc7, 0x26, 0x67, 0x06, 0x8c, 0x31, 0x00, 0x00, 0x00, 0x00,
};
void decompress_lz16(void* src, void* dst);

void session_arm_handshake(void);

void run_scene_overlay_hooks(int actor_id_value);
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern struct OamEntry* g_language_obj_sprites[];

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;

extern dGraph_c::callback_c* g_graph_callback;
extern int g_frame_step;
}
void* create_heap_in_sound_memory(void);

int s_mb_job_done;

dScMB_c::graphCallback_c s_mb_graph_callback;

#pragma defer_codegen off

dScMB_c::~dScMB_c()
{ }

void dScMB_c::graphCallback_c::init(void* owner)
{
    dScMB_c::graphCallback_c* callback = (dScMB_c::graphCallback_c*)this;
    callback->m_owner = owner;
    callback->m_spin_angle = 0;
    callback->m_still_timer = 0;
    callback->m_enabled = 1;
    callback->m_advancing = 1;
    callback->m_unused_flag = 0;
}

int dScMB_c::graphCallback_c::graph_callback3()
{
    if (m_owner != 0) {
        ((dScMB_c*)m_owner)->update_fader();
    }
    g_oam::reset();

    if (m_enabled != 0) {
        int language = get_language_index();
        OamEntry* sprite = g_language_obj_sprites[language];

        if (m_still_timer == 0) {
            int sprite_angle = m_spin_angle;
            int any_on_arc = 0;

            do {
                int y;
                if (sprite_angle >= 0 && sprite_angle < DEG(360)) {
                    u16 angle = sprite_angle;
                    y = (FX_SinIdx((u16)(s16)angle >> 4) >> MB_WAVE_SHIFT) + MB_WAVE_CENTER_Y;
                    any_on_arc = 1;
                } else {
                    y = MB_WAVE_CENTER_Y;
                }

                g_oam::render(false, sprite, MB_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);
                g_oam::render(true, sprite, MB_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);

                if (sprite->attr3 == OAM_ATTR3_LAST)
                    break;
                sprite++;
                sprite_angle -= DEG(45);
            } while (1);

            if (m_advancing != 0) {
                m_spin_angle += (g_frame_step << 10);
                if (any_on_arc == 0)
                    m_still_timer = MB_STILL_FRAMES;
            }
        } else {
            g_oam::render(0, sprite, MB_SCREEN_CENTER_X, MB_WAVE_CENTER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            g_oam::render_sub(sprite, MB_SCREEN_CENTER_X, MB_WAVE_CENTER_Y);
            m_still_timer -= g_frame_step;
            m_spin_angle = 0;
        }
    }

    session_draw_link_icon();
    g_oam::Flush();
    g_oam::load();
    return 1;
}

int dScMB_c::graphCallback_c::graph_callback2()
{
    return 0;
}

int dScMB_c::graphCallback_c::graph_callback0()
{
    return 0;
}

void dScMB_c::update_fader()
{
    if (fader.is_at_start())
        return;
    fader.advance_fade();
}

s32 dScMB_c::cleanup_resources()
{
    g_graph_callback = 0;
    dScene_c::set_and_stop_color_fader();
    return 1;
}

s32 dScMB_c::render()
{
    return 1;
}

s32 dScMB_c::behavior()
{
    switch (m_step) {
        case MB_STEP_WAIT_LOAD_SIGNAL:
            if (link_is_load_signal_raised() == 0)
                break;
            decompress_lz16(g_language_obj_graphics[get_language_index()], G2_GetOBJCharPtr());
            decompress_lz16(g_language_obj_graphics[get_language_index()], G2S_GetOBJCharPtr());
            g_main_screen_layers = DISPLAY_LAYER_OBJ;
            g_sub_screen_layers = DISPLAY_LAYER_OBJ;
            GX_SetVisiblePlane(DISPLAY_LAYER_OBJ);
            GXS_SetVisiblePlane(DISPLAY_LAYER_OBJ);
            m_step++;
            break;

        case MB_STEP_WAIT_JOB: {
            int done = async_job_is_done();
            s_mb_job_done = done;
            if (done == 0)
                break;
        }
            m_step++;
        case MB_STEP_UNUSED_2:
            m_step++;
        case MB_STEP_UNUSED_3:
            m_step++;
        case MB_STEP_START_LOAD:
            async_job_start(
                    load_multi_boot_resources, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE
            );
            m_step++;
        case MB_STEP_WAIT_LOAD:
            if (async_job_is_done() == 0)
                break;
            m_step++;
        case MB_STEP_WAIT_FILES:
            if (link_has_file_read_failed() != 0)
                break;
            multiplayer_screens_load_sub_graphics();
            multiplayer_screens_load_main_graphics();
            link_drop_load_request();
            session_arm_handshake();
            m_step++;
        case MB_STEP_WAIT_HANDSHAKE:
            if (session_is_handshake_done() == 0)
                break;
            dScene_c::start_scene_fade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_WHITE);
            sound_play_bank2_2_d(NCS_SE_BTL_FINISH_DOWNLOAD);
            m_step++;
            break;
    }

    if (m_step < MB_STEP_DONE) {
        m_timeout++;
        if (m_timeout >= MB_TIMEOUT_FRAMES) {
            g_session_abort_requested = 1;
        }
    }

    return 1;
}

void load_multi_boot_resources(int unused)
{
    load_archive(ARCHIVE_AR0);
    mHeap::Heap_t* heap = (mHeap::Heap_t*)create_overlay_gap_heap();
    static mHeap::Heap_t* s_prev_heap = heap->set_default();
    load_text_narcs();
    load_archive(ARCHIVE_EN1);
    s_prev_heap->set_default();
    run_scene_overlay_hooks(6);
    load_overlay((int)&OVERLAY_100_ID);
    load_overlay((int)&OVERLAY_102_ID);
    s_prev_heap = ((mHeap::Heap_t*)create_heap_in_sound_memory())->set_default();
    load_archive(ARCHIVE_AR1);
    s_prev_heap->set_default();
}

s32 dScMB_c::init_resources()
{
    volatile u16 fill_main;
    volatile u16 fill_sub;

    GX_DispOff();
    GXS_DispOff();
    session_start(2);

    GX_SetPower(GX_POWER_ALL);
    multiplayer_screens_set_up_display();

    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x3800,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x2000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG1Mosaic(0);

    fill_main = MB_BACKDROP_WHITE;
    MI_CpuFill16((char*)HW_BG_PLTT, fill_main, sizeof(u16));
    fill_sub = MB_BACKDROP_WHITE;
    MI_CpuFill16((char*)HW_DB_BG_PLTT, fill_sub, sizeof(u16));

    decompress_lz16(&s_multiboot_obj_tiles_lz, (u8*)G2_GetOBJCharPtr() + MB_OBJ_FIRST_TILE * MB_TILE_BYTES);
    GX_LoadOBJPltt(&s_multiboot_obj_palette, 0, MB_PLTT_BYTES);
    GX_LoadOBJPltt(&s_multiboot_obj_palette5, MB_PLTT5_OFFSET, MB_PLTT_BYTES);
    GXS_LoadOBJPltt(&s_multiboot_obj_palette, 0, MB_PLTT_BYTES);

    G2_SetBG1Priority(0);
    G2S_SetBG1Priority(0);
    set_bg1_offset(0, 0);
    set_sub_bg1_offset(0, 0);

    g_main_screen_layers = 0;
    g_sub_screen_layers = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_DispOn();

    GXS_DispOn();
    s_mb_graph_callback.init(this);

    g_graph_callback = &s_mb_graph_callback;
    m_step = MB_STEP_WAIT_LOAD_SIGNAL;
    m_timeout = 0;
    dScene_c::set_faders(&fader);

    fader.color = FADE_COLOR_WHITE;
    g_frame_step = 1;
    s_mb_job_done = async_job_start(run_boot_job, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);

    return 1;
}

void* d_sc_mb_c_class_init(void)
{
    return new dScMB_c;
}
