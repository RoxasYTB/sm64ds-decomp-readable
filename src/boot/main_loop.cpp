#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "engine/heap/memory_api.h"
#include "game/player/player_controls.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/os/os_startup.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/pad/pad_input.h"
#include "nitro/spi/spi_power.h"
#include "nitro/card/card_removal.h"
#include "game/scene/scene_base.h"
#include "nitro/hw/io_registers.h"
#include "engine/input/controller_state.h"
#include "engine/link/wireless_session.h"
#include "engine/watchdog/hang_detector.h"
#include "game/framework/process_manager.h"
#include "audio/sound_ids.h"

#define LINK_ERROR_LOOP_DELAY   0xb4
#define BLEND_ALL_PLANES (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ | GX_BLEND_PLANEMASK_BD)
#define BRIGHTNESS_FULL_WHITE 0x1f
#define HELD_KEYS_HISTORY_COUNT 0x20
#define DEBUG_SETTINGS_FLAGS_OFFSET 0x108
#define DEBUG_KEEP_VBLANK_COUNT 0x10

#define LID_OPEN          0
#define LID_CLOSING       1
#define LID_CLOSED        2
#define LID_ASLEEP        3
#define LID_WAKING        4
#define LID_OPENED        5
#define LID_SETTLING      6
#define LID_SCREENS_FORCED_ON 7
#define LID_SOUND_FRAMES_CHILD  60
#define LID_SLEEP_SOUND_FRAMES  120
#define LID_WAKE_SOUND_FRAMES   180

#define MAIN_LOOP_STEP_BEGIN_FRAME   2
#define MAIN_LOOP_STEP_SPAWN_SCENE   3
#define MAIN_LOOP_STEP_MANAGERS      4
#define MAIN_LOOP_STEP_GRAPH         5
#define MAIN_LOOP_STEP_SWAP          6
#define MAIN_LOOP_STEP_WAIT_FRAME    7
#define MAIN_LOOP_STEP_SOUND         9
#define MAIN_LOOP_STEP_LID           0xb
#define MAIN_LOOP_STEP_LINK          0x15
#define MAIN_LOOP_STEP_TOUCH         0x16
#define MAIN_LOOP_STEP_PAD           0x17

extern int g_main_loop_step;
extern unsigned char g_held_keys_history_index;
extern PadSample g_pad_data[];
extern unsigned short g_held_keys_history[];
extern int g_last_held_keys;
extern int g_global_timer;
extern unsigned char g_waiting_for_frame;
extern char g_debug_settings[];
extern int g_v_blanks_this_frame;
extern unsigned char g_sound_initialized;
extern unsigned char g_link_started;
extern unsigned char g_soft_reset_disabled;
extern int g_session_state;
extern int g_frame_step;
unsigned char g_lid_sounds_enabled = 1;
extern unsigned char g_lid_state;
extern unsigned char g_sound_muted;
extern short g_lid_timer;
extern unsigned char g_sound_asleep_for_lid;
extern u8 g_game_mode;
extern u8 g_is_sleeping;
extern unsigned char g_backlights_off_for_lid[];
extern PMBackLightSwitch g_saved_top_backlight;
extern PMBackLightSwitch g_saved_bottom_backlight;

void BeginFrame(void);
void update_soft_reset(void);
void run_graph_callback1(void);
extern "C" {
void update_lid_state(void);
void update_touch_info(void);
void update_pad_data(void);
void swap_buffers3_d(void);
void link_run_frame(void);
int session_update(void);
void sound_update(void);
int link_get_mode(void);
}
extern "C" void turn_backlights_off_for_lid(void);
extern "C" int link_is_not_host(void);
extern "C" unsigned int sound_play_bank2_2_d(unsigned int n);
extern "C" void restore_backlights(void);
extern "C" void sound_enter_sleep(void);
extern "C" void sleep_until_lid_opens(void);
extern "C" void sound_leave_sleep(void);
extern "C" void wait_for_v_blank(void);
extern "C" void session_draw_stub(void);
extern "C" void wait_for_next_frame(void);
extern "C" int on_card_pulled_out(void);

extern "C" {
void sleep_until_lid_opens(void)
{
    g_is_sleeping = 1;
    PM_GoSleepMode(PM_TRIGGER_COVER_OPEN | PM_TRIGGER_CARD, 0, 0);
    g_is_sleeping = 0;
}

void register_card_pulled_out_callback(void)
{
    CARD_SetPulledOutCallback(on_card_pulled_out);
}

void turn_backlights_off_for_lid(void)
{
    if (g_backlights_off_for_lid[0])
        return;
    PM_GetBackLight(&g_saved_top_backlight, &g_saved_bottom_backlight);
    PM_SetBackLight(PM_LCD_ALL, PM_BACKLIGHT_OFF);
    g_backlights_off_for_lid[0] = 1;
}

void restore_backlights(void)
{
    if (g_backlights_off_for_lid[0] == 0)
        return;
    PM_SetBackLight(PM_LCD_TOP, g_saved_top_backlight);
    PM_SetBackLight(PM_LCD_BOTTOM, g_saved_bottom_backlight);
    g_backlights_off_for_lid[0] = 0;
}

static inline int is_skip_requested(void)
{
    return (link_get_mode() != LINK_MODE_LOCAL || g_soft_reset_disabled != 0) ? 1 : 0;
}

void update_lid_state(void)
{
    int skip;
    int delta;
    int closed;
    unsigned int t;

    skip = is_skip_requested();
    closed = PAD_DetectFold();
    t = g_session_state;
    delta = g_frame_step;
    t = t == SESSION_CONNECTION_ERROR;
    if (t != false)
        g_lid_sounds_enabled = 0;
    if (g_lid_state == LID_OPEN) {
        if (closed != 0) {
            if (g_sound_initialized != 0) {
                g_sound_muted = 1;
                turn_backlights_off_for_lid();
                g_lid_state = LID_CLOSING;
            }
        }
    }
    if (g_lid_state == LID_CLOSING) {
        short tv = g_lid_timer;
        if (tv <= 0) {
            if (g_lid_sounds_enabled != 0) {
                int arg;
                if (link_is_not_host() != 0) {
                    g_lid_timer = LID_SOUND_FRAMES_CHILD;
                    arg = NCS_SE_SYS_SLEEP_IN_CHILD;
                } else {
                    g_lid_timer = LID_SLEEP_SOUND_FRAMES;
                    arg = NCS_SE_SYS_SLEEP_IN;
                }
                sound_play_bank2_2_d(arg);
            } else {
                g_lid_timer = 0;
            }
            g_lid_state = LID_CLOSED;
        } else {
            g_lid_timer = tv - delta;
        }
    }
    if (g_lid_state == LID_CLOSED) {
        if (closed == 0) {
            restore_backlights();
            g_lid_state = LID_SETTLING;
        } else {
            short tv = g_lid_timer;
            if (tv <= 0) {
                if (g_sound_asleep_for_lid == 0) {
                    sound_enter_sleep();
                    g_sound_asleep_for_lid = 1;
                }
                if (skip != 0)
                    PM_SetLCDPower(PM_LCD_POWER_OFF);
                g_lid_state = LID_ASLEEP;
            } else {
                g_lid_timer = tv - delta;
            }
        }
    }
    if (g_lid_state == LID_ASLEEP) {
        if (skip == 0) {
            sleep_until_lid_opens();
            g_lid_state = LID_WAKING;
        } else {
            if (closed == 0)
                g_lid_state = LID_WAKING;
        }
    }
    if (g_lid_state == LID_WAKING) {
        if (PM_GetLCDPower() == PM_LCD_POWER_ON || PM_SetLCDPower(PM_LCD_POWER_ON) == true) {
            if (g_sound_asleep_for_lid != 0) {
                sound_leave_sleep();
                g_sound_asleep_for_lid = 0;
            }
            restore_backlights();
            g_lid_state = LID_OPENED;
            g_lid_timer = 1;
        }
    }
    if (g_lid_state == LID_OPENED) {
        short tv = g_lid_timer;
        if (tv <= 0) {
            if (g_lid_sounds_enabled != 0) {
                int arg;
                if (link_is_not_host() != 0) {
                    g_lid_timer = LID_SOUND_FRAMES_CHILD;
                    arg = NCS_SE_SYS_SLEEP_OUT_CHILD;
                } else {
                    g_lid_timer = LID_WAKE_SOUND_FRAMES;
                    arg = NCS_SE_SYS_SLEEP_OUT;
                }
                sound_play_bank2_2_d(arg);
            } else {
                g_lid_timer = 0;
            }
            g_lid_state = LID_SETTLING;
        } else {
            g_lid_timer = tv - delta;
        }
    }
    if (g_lid_state == LID_SETTLING) {
        short tv = g_lid_timer;
        if (tv <= 0) {
            g_lid_state = LID_OPEN;
            g_sound_muted = 0;
        } else {
            g_lid_timer = tv - delta;
        }
    }
}

void turn_screens_back_on(void)
{
    while (PM_GetLCDPower() != PM_LCD_POWER_ON && PM_SetLCDPower(PM_LCD_POWER_ON) != true) {
        wait_for_v_blank();
    }

    if (g_sound_asleep_for_lid != 0) {
        sound_leave_sleep();
        g_sound_asleep_for_lid = 0;
        wait_for_v_blank();
    }
    g_lid_state = LID_SCREENS_FORCED_ON;
}

void run_link_error_loop(void)
{
    int sl = LINK_ERROR_LOOP_DELAY;
    if (g_lid_state == LID_SCREENS_FORCED_ON)
        g_lid_state = LID_OPEN;
    watchdog_suspend(&g_watchdog);
    for (;;) {
        int b = !(g_game_mode == 1);
        if (b == 0)
            session_draw_stub();
        {
            int dt = g_frame_step;
            if (sl > 0)
                sl -= dt;
            else
                update_lid_state();
        }
        g_waiting_for_frame = 1;
        wait_for_next_frame();
        g_waiting_for_frame = 0;
        g_v_blanks_this_frame = 0;
        if (g_sound_initialized != 0)
            sound_update();
    }
}
}

void run_main_loop(void)
{
    G2_SetBlendBrightness(BLEND_ALL_PLANES, BRIGHTNESS_FULL_WHITE);
    G2S_SetBlendBrightness(BLEND_ALL_PLANES, BRIGHTNESS_FULL_WHITE);
    do {
        unsigned short v;
        g_main_loop_step = MAIN_LOOP_STEP_LID;
        update_lid_state();
        g_main_loop_step = MAIN_LOOP_STEP_BEGIN_FRAME;
        BeginFrame();
        g_main_loop_step = MAIN_LOOP_STEP_TOUCH;
        update_touch_info();
        g_main_loop_step = MAIN_LOOP_STEP_PAD;
        update_pad_data();
        v = g_pad_data[g_active_player_slot].held;
        g_held_keys_history[g_held_keys_history_index] = v;
        g_last_held_keys = v;
        g_held_keys_history_index = (g_held_keys_history_index + 1) & (HELD_KEYS_HISTORY_COUNT - 1);
        update_soft_reset();
        g_main_loop_step = MAIN_LOOP_STEP_SPAWN_SCENE;
        dScene_c::spawn_if_necessary();
        g_main_loop_step = MAIN_LOOP_STEP_MANAGERS;
        FManagerC::main_loop();
        g_main_loop_step = MAIN_LOOP_STEP_GRAPH;
        run_graph_callback1();
        g_main_loop_step = MAIN_LOOP_STEP_SWAP;
        g_global_timer = g_global_timer + 1;
        OS_DisableIrqMask(OS_IE_V_BLANK);
        swap_buffers3_d();
        g_waiting_for_frame = 1;
        OS_EnableIrqMask(OS_IE_V_BLANK);
        g_main_loop_step = MAIN_LOOP_STEP_WAIT_FRAME;
        wait_for_next_frame();
        g_waiting_for_frame = 0;
        g_main_loop_step = MAIN_LOOP_STEP_LINK;
        link_run_frame();
        if ((*(int*)(g_debug_settings + DEBUG_SETTINGS_FLAGS_OFFSET) & DEBUG_KEEP_VBLANK_COUNT) == 0)
            g_v_blanks_this_frame = 0;
        g_main_loop_step = MAIN_LOOP_STEP_SOUND;
        if (g_sound_initialized != 0)
            sound_update();
        if (g_link_started != 0 || get_link_status(LINK_STATUS_ERRORS) != 0)
            session_update();
    } while (1);
}

unsigned char g_backlights_off_for_lid[0x54];
