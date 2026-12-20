#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/link/wireless_settings.h"
#include "engine/link/wireless_session.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_2d.h"
#include "audio/sound_ids.h"

#define SESSION_MAX_PLAYERS      4
#define SESSION_ICON_X           8
#define SESSION_ICON_Y           184
#define SESSION_ERROR_PLTT_SIZE  0x40

extern "C" {
u8 g_session_player_count;
u8 g_session_abort_requested;
u8 g_session_disconnect_bits;
u8 g_session_slot_present[4];
int s_session_unused_word;
s8 g_session_slot_rank[4];
int g_session_state;

extern void link_set_mode(int v);
extern u8 g_soft_reset_disabled;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern void* s_connection_error_chars[];
extern void* s_connection_error_screens[];
extern void* s_connection_lost_screens[];
extern u8 s_connection_error_palette;
extern u8 g_session_active;
extern int g_session_unused_flag;
extern u8 g_link_started;
extern u8 g_sound_initialized;
extern u8 g_linked_player_count;
extern struct OamEntry* g_link_icon_oam_table[];
extern void (*g_session_state_handlers[])(void);

extern void disable3_d_engines(void);
extern void decompress_lz16(const void* source, void* dest);
extern void set_bg1_offset(int a, int b);
extern void set_sub_bg1_offset(int a, int b);
extern void turn_screens_back_on(void);
extern void sound_update(void);
extern void link_run_frame(void);
extern void run_link_error_loop(void);
extern int link_poll_handshake(void);
extern void link_clear_handshake_latch(void);
extern void link_raise_handshake_flag(void);
extern void link_request_download_play_stop(void);
extern void link_release_download_play_wait(void);
extern int link_is_host(void);
extern int link_is_player_present(int index);
extern int link_get_posted_player_count(void);
extern s32 link_get_signal_level(void);
extern void session_end_on_error(void);
extern void session_draw_stub(void);

int session_update(void)
{
    void (*fn)(void);
    if (g_session_state != SESSION_NONE && g_session_state < SESSION_SYNC_HOST_MASK
        && get_link_status(LINK_STATUS_ERRORS)) {
        if (get_link_status(LINK_STATUS_PLAYERS_CHANGED)) {
            g_session_disconnect_bits |= SESSION_DISCONNECT_COUNT_CHANGED;
        } else if (get_link_status(LINK_STATUS_FILE_READ_FAILED)) {
            g_session_disconnect_bits |= SESSION_DISCONNECT_LOST;
        } else {
            g_session_disconnect_bits |= SESSION_DISCONNECT_ALL_PLAYERS;
            if (g_session_state < SESSION_WATCH_PEERS)
                g_session_disconnect_bits |= SESSION_DISCONNECT_LOST;
        }
        session_end_on_error();
    } else if (g_session_state >= SESSION_RANK_PLAYERS && g_session_state < SESSION_SYNC_HOST_MASK) {
        if (link_is_player_present(0) == 0 || g_session_abort_requested != 0) {
            g_session_disconnect_bits |= SESSION_DISCONNECT_PLAYER_0;
            if (g_session_state < SESSION_WATCH_PEERS)
                g_session_disconnect_bits |= SESSION_DISCONNECT_LOST;
            if (g_session_abort_requested != 0)
                g_session_disconnect_bits |= SESSION_DISCONNECT_ABORTED;
            session_end_on_error();
        }
    }
    fn = g_session_state_handlers[g_session_state];
    if (fn != 0)
        fn();
    return 1;
}

void session_seat_posted_players(void)
{
    int n = link_get_posted_player_count();
    int i;
    int j;
    for (i = 0; i < n; i++) {
        g_session_slot_present[i] = 1;
        g_session_slot_rank[i] = i;
    }
    for (j = n; j < SESSION_MAX_PLAYERS; j++) {
        g_session_slot_present[j] = 0;
        g_session_slot_rank[j] = -1;
    }
    g_session_player_count = n;
}

void session_gather_present_players(void)
{
    int count;
    int i;
    signed char cnt;
    int k;
    unsigned char mask;

    get_local_player_id();
    count = g_linked_player_count;
    for (i = 0; i < count; i++) {
        if (link_is_player_present(i))
            g_session_slot_present[i] = 1;
        else
            g_session_slot_present[1] = 0;
    }

    cnt = 0;
    mask = 0;
    for (k = 0; k < SESSION_MAX_PLAYERS; k++) {
        if (g_session_slot_present[k] != 0) {
            g_session_slot_rank[k] = cnt;
            cnt = cnt + 1;
            mask |= (1 << k);
        } else {
            g_session_slot_rank[k] = -1;
        }
    }

    g_session_player_count = cnt;
    if (g_session_player_count != link_get_posted_player_count())
        return;
    if (g_session_state != SESSION_NONE)
        g_session_state = SESSION_WATCH_PEERS;
    set_session_player_mask(mask);
}

void session_check_peers_present(void)
{
    int i;
    unsigned char* p = g_session_slot_present + 1;
    for (i = 1; i < SESSION_MAX_PLAYERS; i++) {
        if (*p != 0 && link_is_player_present(i) == 0) {
            g_session_disconnect_bits |= 1 << i;
            session_end_on_error();
        }
        p++;
    }
}

void session_sync_host_player_mask(void)
{
    if (link_is_host() != 0) {
        u8 flags = 0;
        int j;
        for (j = 0; j < SESSION_MAX_PLAYERS; j++) {
            if (link_is_player_present(j) != 0)
                flags = (u8)(flags | (1 << j));
        }
        set_session_player_mask(flags);
    }
    int i;
    for (i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (g_session_slot_present[i] != 0) {
            if (is_player_in_session(i) == 0) {
                g_session_disconnect_bits = (u8)(g_session_disconnect_bits | (1 << i));
                g_session_slot_present[i] = 0;
            }
        }
    }
    if (g_session_slot_present[0] == 0)
        return;
    if (g_session_slot_present[get_local_player_id()] != 0)
        return;
    g_session_disconnect_bits |= SESSION_DISCONNECT_ALL_PLAYERS;
    session_end_on_error();
}

void session_start(int arg)
{
    int i;
    link_set_mode(arg);
    clear_link_errors();
    for (i = 0; i < SESSION_MAX_PLAYERS; i++) {
        g_session_slot_present[i] = 0;
        g_session_slot_rank[i] = -1;
    }
    g_session_player_count = 0;
    g_session_disconnect_bits = 0;
    if (arg == LINK_MODE_DOWNLOAD_PLAY_PARENT)
        g_session_state = SESSION_SEAT_POSTED_PLAYERS;
    else
        g_session_state = SESSION_RANK_PLAYERS;
    s_session_unused_word = 0;
    g_session_abort_requested = 0;
    g_soft_reset_disabled = 1;
}

void session_leave(void)
{
    link_set_mode(LINK_MODE_LOCAL);
    g_session_state = SESSION_NONE;
}

void link_release_download_play_wait_veneer(void)
{
    link_release_download_play_wait();
}

void session_stop(void)
{
    link_request_download_play_stop();
    g_session_state = SESSION_NONE;
    g_soft_reset_disabled = 0;
}

void session_rank_present_players(void)
{
    signed char acc;
    int i;
    unsigned char* source;
    signed char* dest;
    if (g_session_state == SESSION_NONE)
        return;
    acc = 0;
    source = g_session_slot_present;
    dest = g_session_slot_rank;
    i = 0;
    do {
        unsigned char b = *source;
        i++;
        source++;
        if (b != 0) {
            *dest = acc;
            acc = (acc + 1);
        } else {
            *dest = -1;
        }
        dest++;
    } while (i < SESSION_MAX_PLAYERS);
    g_session_player_count = acc;
    g_session_disconnect_bits = 0;
    g_session_state = SESSION_WATCH_PEERS;
}

int session_get_slot_of_rank(int val)
{
    signed char i = 0;
    signed char* p = g_session_slot_rank;
    do {
        if (val == *p)
            return i;
        i = i + 1;
        p = p + 1;
    } while (i < SESSION_MAX_PLAYERS);
    return -1;
}

void session_seat_local_players(int n)
{
    int i;
    g_session_player_count = n;
    for (i = 0; i < n; i++) {
        g_session_slot_rank[i] = i;
        g_session_slot_present[i] = 1;
    }
    for (i = n; i < SESSION_MAX_PLAYERS; i++) {
        g_session_slot_rank[i] = -1;
        g_session_slot_present[i] = 0;
    }
}

void session_arm_handshake(void)
{
    link_clear_handshake_latch();
    link_raise_handshake_flag();
}

int session_is_handshake_done(void)
{
    return link_poll_handshake();
}

void session_draw_link_icon(void)
{
    if (g_session_state != SESSION_NONE) {
        struct OamEntry* oam = g_link_icon_oam_table[link_get_signal_level()];
        g_oam::render(false, oam, SESSION_ICON_X, SESSION_ICON_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    }
    session_draw_stub();
}

void session_draw_stub(void)
{ }
}

extern s32 get_language_index_vs(void);
void show_connection_error_screen(void);

extern "C" void session_end_on_error(void)
{
    g_session_state = SESSION_CONNECTION_ERROR;
    if (g_session_active == 0)
        return;
    link_set_mode(LINK_MODE_LOCAL);
    show_connection_error_screen();
    g_session_unused_flag = 0;
    turn_screens_back_on();
    if (g_link_started != 0 && g_sound_initialized != 0) {
        sound_play_bank2_2_d(NCS_SE_BTL_CONNECT_ERROR);
        Audio::stop_loaded_music_layer1(4);
        sound_update();
    }
    link_run_frame();
    run_link_error_loop();
}

void show_connection_error_screen(void)
{
    void* p;

    g_main_screen_layers = 0;
    g_sub_screen_layers = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);

    disable3_d_engines();
    Gfx::disable_all_banks();
    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );
    G2_BG1Mosaic(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG1Mosaic(0);

    decompress_lz16(s_connection_error_chars[get_language_index_vs()], G2_GetBG1CharPtr());
    decompress_lz16(s_connection_error_chars[get_language_index_vs()], G2S_GetBG1CharPtr());

    GX_LoadBGPltt(&s_connection_error_palette, 0, SESSION_ERROR_PLTT_SIZE);
    GXS_LoadBGPltt(&s_connection_error_palette, 0, SESSION_ERROR_PLTT_SIZE);

    if (g_session_disconnect_bits & SESSION_DISCONNECT_LOST_MASK) {
        p = s_connection_lost_screens[get_language_index_vs()];
    } else {
        p = s_connection_error_screens[get_language_index_vs()];
    }
    decompress_lz16(p, G2_GetBG1ScrPtr());
    decompress_lz16(p, G2S_GetBG1ScrPtr());

    G2_SetBG1Priority(0);
    G2S_SetBG1Priority(0);
    set_bg1_offset(0, 0);
    set_sub_bg1_offset(0, 0);

    g_main_screen_layers = DISPLAY_LAYER_BG1;
    g_sub_screen_layers = DISPLAY_LAYER_BG1;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG1);
    GXS_SetVisiblePlane(DISPLAY_LAYER_BG1);
}
