#include "base_types.h"
#include "engine/display/screen_fader.h"

extern unsigned char g_mini_gm_launched_game;
extern unsigned char g_mg_save_dirty;
extern void clear_kuppa_scripts(void);
extern void wipe_reset(void);
extern void restore_sound_player_limits(void);
extern "C" {
extern int get_sound_mode(void);
extern void set_sound_mode(int mode);
extern void clear_pad_data(void);
extern void clear_touch_info(void);
}

extern void reset_input(void);
extern unsigned char g_soft_reset_combo_pressed;

u8 g_soft_reset_pending;

static u8 s_soft_reset_combo_held;

u8 g_soft_reset_disabled;

dFader_c* g_soft_reset_fader;

extern "C" void clear_soft_reset(void)
{
    g_soft_reset_pending = 0;
    clear_kuppa_scripts();
    g_mini_gm_launched_game = 0;
    g_mg_save_dirty = 0;
    wipe_reset();
    restore_sound_player_limits();
    set_sound_mode(get_sound_mode());
}

void update_soft_reset(void)
{
    if (g_soft_reset_pending != 0) {
        clear_pad_data();
        clear_touch_info();
        reset_input();
        return;
    }
    if (s_soft_reset_combo_held != 0) {
        if (g_soft_reset_combo_pressed == 0)
            s_soft_reset_combo_held = 0;
        return;
    }
    if (g_soft_reset_disabled != 0)
        return;
    if (g_soft_reset_combo_pressed != 0) {
        g_soft_reset_pending = 1;
        s_soft_reset_combo_held = 1;
    }
}

void advance_soft_reset_fader(void)
{
    dFader_c* fader = g_soft_reset_fader;
    if (!fader)
        return;
    fader->advance_fade();
}
