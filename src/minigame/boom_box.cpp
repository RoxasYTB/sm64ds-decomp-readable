enum DScMgSoundCAssetId {
    ASSET_D_2D_MG_BG_SOUND2_NCG_BIN = 0x0098,
    ASSET_D_2D_MG_BG_SOUND2_NCL_BIN = 0x0099,
    ASSET_D_2D_MG_BG_SOUND2_NSC_BIN = 0x009a,
    ASSET_D_2D_MG_SOUND_NCG_BIN = 0x00ff,
    ASSET_D_2D_MG_SOUND_NCL_BIN = 0x0100
};

#define SOUND_MAX_TRIES        3
#define SOUND_INTRO_FRAMES     32
#define SOUND_RESULT_FRAMES    80
#define SOUND_MAX_NOTES        10
#define SOUND_MAX_PAIRS        5
#define SOUND_MAX_PAIR_USES    2
#define SOUND_NUM_PATTERNS     5
#define SOUND_PATTERN_TRIPLE   3
#define SOUND_PITCHES_PER_GROUP 3
#define SOUND_TOUCH_RADIUS     0x18
#define SOUND_OBJ_PLTT_BYTES   0x100
#define SOUND_BG_PLTT_OFFSET   0x60
#define SOUND_BG_PLTT_BYTES    0x1a0
#define SOUND_BG_SCREEN_BYTES  0x800
#define SOUND_BANNER_X         0x80
#define SOUND_BANNER_Y         0xa8
#define SOUND_TALLY_X          0xe0
#define SOUND_TALLY_Y          0x14
#define SOUND_PATTERN_SFX_A    0
#define SOUND_PATTERN_VOICES   1
#define SOUND_PATTERN_SFX_B    2
#define SOUND_PATTERN_MIXED    4
#define SOUND_PLAYBACK_SFX     2
#define SOUND_BANKS            4
#define SOUND_VOICE_NOTE_BASE  0x1a
#define SOUND_NOTE_LAST_FRAME  6
#define SOUND_FLY_CATCHUP_PX   4
#define SOUND_NUM_ROWS         2
#define SOUND_POPS_PER_NOTE    3
#define SOUND_STAGGER_NOTE     7
#define SOUND_WIN_A_FRAMES     2
#define SOUND_WIN_B_FRAMES     3
#define SOUND_POP_ORIGIN_X     8
#define SOUND_POP_ORIGIN_Y     0x10

#include "minigame/boom_box.h"
#include "engine/render/sprite_attributes.h"
#include "game/actor/spawn_params.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_2d.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define POP_START  0
#define POP_FLY    1
#define POP_FINISH 2

#define ROUND_STEP_START      0
#define ROUND_PLAY       1
#define ROUND_RESULT     2
#define ROUND_LOSS_DELAY 3

#define NOTE_WAIT    0
#define NOTE_OPENING 1
#define NOTE_OPEN    2
#define NOTE_CLOSING 3
#define NOTE_SCROLL  4

typedef void (dScMgSound_c::*Pmf)(int);
struct PmfEntry {
    Pmf pmf;
};

#define RND (((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff)

extern "C" {
extern void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
extern OamEntry* s_sound_win_sprite_b_sprites[];
extern const u16 s_sound_win_sprite_b_times[4] = { 50, 3, 3, 50 };
extern OamEntry* s_sound_win_sprite_a_sprites[];
extern const u16 s_sound_win_sprite_a_times[4] = { 50, 4, 50, 0 };
extern void mg_draw_stock_counter(int count, int as_icons);
OamEntry s_sound_pops_sprite1 = { 0x8000, 0x8000, 0x002e, 0x0000 };
OamEntry s_sound_pops_sprite0 = { 0x8000, 0x8000, 0x2028, 0x0000 };
OamEntry s_sound_pops_sprite2 = { 0x8000, 0x8000, 0x0028, 0x0000 };
OamEntry* s_sound_pops_sprites[3] = { &s_sound_pops_sprite0, &s_sound_pops_sprite1, &s_sound_pops_sprite2 };
extern const int s_sound_pop12_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop12_vx[3] = { 0, 2560, -2560 };
extern const int s_sound_pop11_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop11_vx[3] = { 0, 3072, -3072 };
extern const int s_sound_pop10_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop10_vx[3] = { 0, 3584, -3584 };
extern const int s_sound_pop09_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop09_vx[3] = { 0, 4096, -4096 };
extern const int s_sound_pop08_x_offsets[3] = { 0, 65536, -65536 };
extern const int s_sound_pop07_x_offsets[3] = { 0, 65536, -65536 };
extern const u32 s_sound_pop06_vx[3] = { 0x0, 0x1000, 0xfffff000 };
extern const int s_sound_pop05_x_offsets[3] = { 0, 65536, -65536 };
extern const int s_sound_pop04_vx[3] = { 0, 3072, -3072 };
extern const int s_sound_pop03_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop03_vx[3] = { 0, 2048, -2048 };
extern const int s_sound_pop02_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop02_vx[3] = { 0, 2560, -2560 };
extern const int s_sound_pop01_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop01_vx[3] = { 0, 1536, -1536 };
extern const int s_sound_pop00_x_offsets[3] = { 0, 32768, -32768 };
extern const int s_sound_pop00_vx[3] = { 4096, 8192, -8192 };
extern const u8 s_sound_pop00_dirs[3] = { 0, 0, 1 };

extern const u8 s_sound_pop_spawn_kinds[5] = { 0, 1, 2, 2, 1 };
extern const int s_sound_scroll_row_length_alt[4] = { 4, 4, 5, 5 };
extern const int s_sound_scroll_row_length[4] = { 3, 4, 4, 4 };
extern const int s_sound_row_length_alt[4] = { 4, 4, 5, 5 };
extern const int s_sound_row_length[4] = { 3, 4, 4, 4 };

extern const u16 s_sound_note_closing_times[8] = { 2, 2, 3, 4, 4, 4, 4, 4 };
extern const u16 s_sound_note_opening_times[8] = { 2, 2, 3, 4, 4, 4, 6, 4 };

u16 s_sound_note_playback_kinds[42] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2,
                                        2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
u16 s_sound_note_sfx[42] = { 70,  71,  72,  73,  74,  75,  76,  77,  78,  79,  56,  57,  58,  59,
                             169, 170, 171, 172, 173, 174, 176, 177, 178, 266, 267, 268, 56,  120,
                             184, 248, 57,  121, 185, 249, 58,  122, 186, 250, 59,  123, 187, 251 };
extern const u8 s_sound_pitch_counts[5] = { 10, 4, 10, 4, 14 };
extern const u8 s_sound_deal_counts[5] = { 6, 6, 8, 6, 8 };
extern const u8 s_sound_note_layout_by_pattern[5] = { 0, 0, 1, 0, 1 };
extern const int s_sound_pair_note_offsets[5] = { 0, 10, 0, 14, 0 };
extern const int s_sound_bank_by_level[5] = { 3, 0, 1, 2, 3 };

u16 s_sound_note_positions6[12] = { 64, 32, 128, 32, 192, 32, 64, 112, 128, 112, 192, 112 };
u16 s_sound_note_positions8[16] = { 32, 32, 96, 32, 160, 32, 224, 32, 32, 112, 96, 112, 160, 112, 224, 112 };
u16 s_sound_note_positions10[20]
        = { 32, 32, 80, 32, 128, 32, 176, 32, 224, 32, 32, 112, 80, 112, 128, 112, 176, 112, 224, 112 };
u16* s_sound_note_positions[3]
        = { s_sound_note_positions6, s_sound_note_positions8, s_sound_note_positions10 };
void free_gfx_slots_by_id(int id);
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}
unsigned int play_char_voice2_d(u32 bank, u32 id);

PmfEntry s_sound_note_state_table[5] = {
    { &dScMgSound_c::note_state_wait },   { &dScMgSound_c::note_state_opening },
    { &dScMgSound_c::note_state_open },   { &dScMgSound_c::note_state_closing },
    { &dScMgSound_c::note_state_scroll },
};
PmfEntry s_sound_pop_update_table[13] = {
    { &dScMgSound_c::pop00_update }, { &dScMgSound_c::pop01_update }, { &dScMgSound_c::pop02_update },
    { &dScMgSound_c::pop03_update }, { &dScMgSound_c::pop04_update }, { &dScMgSound_c::pop05_update },
    { &dScMgSound_c::pop06_update }, { &dScMgSound_c::pop07_update }, { &dScMgSound_c::pop08_update },
    { &dScMgSound_c::pop09_update }, { &dScMgSound_c::pop10_update }, { &dScMgSound_c::pop11_update },
    { &dScMgSound_c::pop12_update },
};
Pmf s_sound_pop00_table[3] = {
    &dScMgSound_c::pop00_start,
    &dScMgSound_c::pop00_fly,
    &dScMgSound_c::pop00_finish,
};
PmfEntry s_sound_pop01_table[3] = {
    { &dScMgSound_c::pop01_start },
    { &dScMgSound_c::pop01_fly },
    { &dScMgSound_c::pop01_finish },
};
PmfEntry s_sound_pop02_table[3] = {
    { &dScMgSound_c::pop02_start },
    { &dScMgSound_c::pop02_fly },
    { &dScMgSound_c::pop02_finish },
};
PmfEntry s_sound_pop03_table[3] = {
    { &dScMgSound_c::pop03_start },
    { &dScMgSound_c::pop03_fly },
    { &dScMgSound_c::pop03_finish },
};
PmfEntry s_sound_pop04_table[3] = {
    { &dScMgSound_c::pop04_start },
    { &dScMgSound_c::pop04_fly },
    { &dScMgSound_c::pop04_finish },
};
PmfEntry s_sound_pop05_table[3] = {
    { &dScMgSound_c::pop05_start },
    { &dScMgSound_c::pop05_fly },
    { &dScMgSound_c::pop05_finish },
};
PmfEntry s_sound_pop06_table[3] = {
    { &dScMgSound_c::pop06_start },
    { &dScMgSound_c::pop06_fly },
    { &dScMgSound_c::pop06_finish },
};
PmfEntry s_sound_pop07_table[3] = {
    { &dScMgSound_c::pop07_start },
    { &dScMgSound_c::pop07_fly },
    { &dScMgSound_c::pop07_finish },
};
PmfEntry s_sound_pop08_table[3] = {
    { &dScMgSound_c::pop08_start },
    { &dScMgSound_c::pop08_fly },
    { &dScMgSound_c::pop08_finish },
};
Pmf s_sound_pop09_table[3] = {
    &dScMgSound_c::pop09_start,
    &dScMgSound_c::pop09_fly,
    &dScMgSound_c::pop09_finish,
};
Pmf s_sound_pop10_table[3] = {
    &dScMgSound_c::pop10_start,
    &dScMgSound_c::pop10_fly,
    &dScMgSound_c::pop10_finish,
};
PmfEntry s_sound_pop11_table[3] = {
    { &dScMgSound_c::pop11_start },
    { &dScMgSound_c::pop11_fly },
    { &dScMgSound_c::pop11_finish },
};
PmfEntry s_sound_pop12_table[3] = {
    { &dScMgSound_c::pop12_start },
    { &dScMgSound_c::pop12_fly },
    { &dScMgSound_c::pop12_finish },
};

inline dScMgSound_c::dScMgSound_c()
{ }

dScMgSound_c* d_sc_mg_sound_c_class_init(void)
{
    return new dScMgSound_c;
}

BaseSpawnInfo<dScMgSound_c> g_profile_mg_sound = {
    d_sc_mg_sound_c_class_init,
    0x16f,
    0x16f,
};

s32 dScMgSound_c::init_resources()
{
    void *obj_chars, *obj_pltt, *file;

    g_main_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    obj_chars = load_file(ASSET_D_2D_MG_SOUND_NCG_BIN);
    obj_pltt = load_file(ASSET_D_2D_MG_SOUND_NCL_BIN);
    decompress_lz16(obj_chars, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_pltt, 0, SOUND_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    file = load_file(ASSET_D_2D_MG_BG_SOUND2_NCG_BIN);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x14000
    );
    decompress_lz16(file, G2S_GetBG2CharPtr());
    deallocate(file);

    file = load_file(ASSET_D_2D_MG_BG_SOUND2_NCL_BIN);
    GXS_LoadBGPltt(file, SOUND_BG_PLTT_OFFSET, SOUND_BG_PLTT_BYTES);
    deallocate(file);

    file = load_file(ASSET_D_2D_MG_BG_SOUND2_NSC_BIN);
    GXS_LoadBG2Scr(file, 0, SOUND_BG_SCREEN_BYTES);
    deallocate(file);

    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    decompress_lz16(obj_chars, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(obj_pltt, 0, SOUND_OBJ_PLTT_BYTES);
    deallocate(obj_chars);
    deallocate(obj_pltt);

    camera_init_presenter_view(&m_camera);
    if (m_table.load() == 0)
        return 0;

    m_table.m_quiet = 1;
    reset_round();
    deal_notes();
    m_tries = SOUND_MAX_TRIES;
    m_state = ROUND_PLAY;
    m_intro_timer = SOUND_INTRO_FRAMES;
    mg_reset_record_banner_pos();
    mg_show_banner(MG_BANNER_LEVEL, SOUND_BANNER_X, SOUND_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    m_hud_score = 0;
    return 1;
}

s32 dScMgSound_c::behavior()
{
    switch (m_state) {
        case ROUND_STEP_START:
            m_state = ROUND_PLAY;
            break;
        case ROUND_PLAY:
            if (m_intro_timer != 0) {
                m_intro_timer--;
                if (m_intro_timer == 0) {
                    free_gfx_slots_by_id(MG_BANNER_NONE);
                    if (m_prompt_blink_count == 0) {
                        m_prompt_enabled = 1;
                        m_prompt_blink_count = 1;
                        m_prompt_blink_timer = 0;
                    }
                }
            }
            update_notes();
            check_pair();
            update_pops();
            check_round_over();
            break;
        case ROUND_RESULT:
            update_notes();
            update_pops();
            if (m_result_timer != 0) {
                m_result_timer--;
                if (m_result_timer == 0) {
                    if (m_tries != 0) {
                        m_table.m_quiet = 0;
                        m_table.play_cheer();
                        if (m_tries == SOUND_MAX_TRIES)
                            mg_set_perfect_banner();
                        mg_set_shared_state(MG_STATE_ROUND_CLEAR);
                        {
                            dScMgBase_c* active = g_mg_scene;
                            if (active != 0) {
                                if (active->m_hud_score < MG_COUNTER_MAX)
                                    (active->m_hud_score)++;
                                if (active->m_hud_score > active->m_best_hud_score)
                                    active->m_best_hud_score = active->m_hud_score;
                            }
                        }
                        mg_submit_score(g_mg_scene != 0 ? g_mg_scene->m_hud_score : 0);
                        start_win_sprite_a();
                        start_win_sprite_b();
                        m_prompt_enabled = 0;
                    } else {
                        m_state = ROUND_LOSS_DELAY;
                        m_result_timer = SOUND_INTRO_FRAMES;
                        reveal_unmatched();
                    }
                }
            } else {
                update_win_sprite_a();
                update_win_sprite_b();
            }
            break;
        case ROUND_LOSS_DELAY:
            update_notes();
            update_pops();
            if (m_result_timer != 0) {
                m_result_timer--;
                if ((s16)m_result_timer <= 0) {
                    m_table.m_quiet = 0;
                    m_table.play_lose();
                    mg_set_shared_state(MG_STATE_GAME_OVER);
                    m_prompt_enabled = 0;
                    m_result_timer = 0;
                }
            }
            break;
    }

    m_table.refresh_frame();
    return 1;
}

s32 dScMgSound_c::render()
{
    draw_score_tally(SOUND_TALLY_X, SOUND_TALLY_Y, 1);
    draw_pops();
    draw_notes();
    draw_tries();
    draw_win_sprite_b();
    draw_win_sprite_a();
    m_table.draw_self();
    return 1;
}

void dScMgSound_c::start_round(int mode)
{
    dScMgBase_c* active;
    int total;

    m_state = ROUND_STEP_START;

    if (mode == MG_STATE_ROUND_CLEAR) {
        m_level = m_level + 1;
        if (m_level > FX32_CONST(2.4409179688))
            m_level = FX32_CONST(2.4409179688);
    } else {
        m_level = 0;
        if (m_level > FX32_CONST(2.4409179688))
            m_level = FX32_CONST(2.4409179688);

        active = g_mg_scene;
        if (active)
            active->m_hud_score = 0;

        active = g_mg_scene;
        if (active)
            total = active->m_hud_score;
        else
            total = 0;
        mg_submit_score(total);
    }

    m_table.m_quiet = 1;
    reset_round();

    m_tries = SOUND_MAX_TRIES;
    deal_notes();

    m_intro_timer = SOUND_INTRO_FRAMES;
    mg_show_banner(MG_BANNER_LEVEL, SOUND_BANNER_X, SOUND_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    Audio::load_and_set_music_layer1(NCS_BGM_OTOATE);
}

void dScMgSound_c::on_new_record()
{
    m_table.play_cheer();
}

void dScMgSound_c::reset_round()
{
    int pop_slot;
    int note_slot;
    int pair_index;

    for (note_slot = 0; note_slot < SOUND_MAX_NOTES; note_slot++) {
        m_notes[note_slot].x = 0;
        m_notes[note_slot].y = 0;
        m_notes[note_slot].timer = 0;
        m_notes[note_slot].state = NOTE_WAIT;
        m_notes[note_slot].alive = 0;
        m_notes[note_slot].shown = 0;
        m_notes[note_slot].frame = 0;
        m_notes[note_slot].note = 0;
    }

    for (pair_index = 0; pair_index < SOUND_MAX_PAIRS; pair_index++) {
        m_pair_uses[pair_index] = 0;
        m_pair_notes[pair_index] = 0;
    }

    for (pop_slot = 0; pop_slot < POP_NUM; pop_slot++) {
        m_pops[pop_slot].x = 0;
        m_pops[pop_slot].y = 0;
        m_pops[pop_slot].vel_x = 0;
        m_pops[pop_slot].vel_y = 0;
        m_pops[pop_slot].scale = 0;
        m_pops[pop_slot].timer = 0;
        m_pops[pop_slot].active = 0;
        m_pops[pop_slot].visible = 0;
        m_pops[pop_slot].sprite = 0;
        m_pops[pop_slot].unused_flag = 0;
        m_pops[pop_slot].active = 0;
        m_pops[pop_slot].state = 0;
        m_pops[pop_slot].phase = POP_START;
        m_pops[pop_slot].kind = 0;
        m_pops[pop_slot].dir = 0;
    }

    m_sprite_b.active = 0;
    m_sprite_b.visible = 1;
    m_sprite_b.x = FX32_CONST(189);
    m_sprite_b.y = FX32_CONST(151);
    m_sprite_b.frame = 0;
    m_sprite_a.active = 0;
    m_sprite_a.visible = 1;
    m_sprite_a.x = FX32_CONST(160);
    m_sprite_a.y = FX32_CONST(157);
    m_sprite_a.frame = 0;

    m_queue[1] = 0;
    m_queue[0] = m_queue[1];
    m_queue_timer = 0;
    m_queue_len = 0;
    m_touch_count = 0;
    m_result_timer = 0;

    m_table.reset_pose();
}

void dScMgSound_c::deal_notes()
{
    int selected_pattern;
    int pattern;
    int note_count;
    int note_index;
    int pair_count;
    int pitch_count;
    int pair_index;
    int pair;
    int layout;

    selected_pattern = m_level;
    m_prev_pattern = m_pattern;
    if (selected_pattern >= SOUND_NUM_PATTERNS) {
        selected_pattern = (RND * SOUND_NUM_PATTERNS) >> 15;
        if (selected_pattern == m_prev_pattern) {
            selected_pattern += ((RND << 2) >> 15) + 1;
            if (selected_pattern >= SOUND_NUM_PATTERNS)
                selected_pattern -= SOUND_NUM_PATTERNS;
        }
    }
    m_pattern = selected_pattern;
    pattern = m_pattern;
    note_count = s_sound_deal_counts[pattern];
    pitch_count = s_sound_pitch_counts[pattern];
    if (pattern == SOUND_PATTERN_TRIPLE) {
        int pitch_group = (RND << 2) >> 15;
        int first_pitch = (RND * SOUND_PITCHES_PER_GROUP) >> 15;
        m_pair_notes[0] = first_pitch;
        m_pair_notes[1] = m_pair_notes[0] + 1;
        if (m_pair_notes[1] >= SOUND_PITCHES_PER_GROUP)
            m_pair_notes[1] -= SOUND_PITCHES_PER_GROUP;
        m_pair_notes[2] = m_pair_notes[1] + 1;
        if (m_pair_notes[2] >= SOUND_PITCHES_PER_GROUP)
            m_pair_notes[2] -= SOUND_PITCHES_PER_GROUP;
        m_pair_notes[0] += pitch_group * SOUND_PITCHES_PER_GROUP;
        m_pair_notes[1] += pitch_group * SOUND_PITCHES_PER_GROUP;
        m_pair_notes[2] += pitch_group * SOUND_PITCHES_PER_GROUP;
    } else {
        pair_count = note_count >> 1;
        for (pair_index = 0; pair_index < pair_count; pair_index++) {
            int pitch = (RND * pitch_count) >> 15;
            m_pair_notes[pair_index] = pitch;
            if (pair_index != 0) {
                int duplicate;
                int previous_pair;
                for (;;) {
                    duplicate = 0;
                    previous_pair = 0;
                    for (; previous_pair < pair_index; previous_pair++) {
                        if (m_pair_notes[pair_index] == m_pair_notes[previous_pair]) {
                            duplicate = 1;
                            break;
                        }
                    }
                    if (duplicate == 0)
                        break;
                    m_pair_notes[pair_index] = (RND * pitch_count) >> 15;
                }
            }
        }
    }
    pattern = m_pattern;
    if (pattern == SOUND_PATTERN_VOICES || pattern == SOUND_PATTERN_MIXED) {
        m_bank = s_sound_bank_by_level[(m_level >> 2) & (SOUND_BANKS - 1)];
    }
    pair_count = note_count >> 1;
    for (pair_index = 0; pair_index < pair_count; pair_index++) {
        m_pair_notes[pair_index] += s_sound_pair_note_offsets[m_pattern];
    }
    for (note_index = 0; note_index < note_count; note_index++) {
        layout = s_sound_note_layout_by_pattern[m_pattern];
        m_notes[note_index].x = s_sound_note_positions[layout][note_index * 2] << 12;
        m_notes[note_index].y = s_sound_note_positions[layout][note_index * 2 + 1] << 12;
        m_notes[note_index].timer = 0;
        m_notes[note_index].state = NOTE_WAIT;
        m_notes[note_index].alive = 1;
        m_notes[note_index].shown = 1;
        m_notes[note_index].frame = 0;
        m_notes[note_index].checked = 0;
        do {
            pair = (RND * pair_count) >> 15;
        } while (m_pair_uses[pair] >= SOUND_MAX_PAIR_USES);
        m_notes[note_index].note = m_pair_notes[pair];
        m_pair_uses[pair]++;
    }
}

void dScMgSound_c::note_state_wait(int slot)
{
    u8 player;
    int touch_pressed;
    int dx;
    int dy;

    if (m_state != ROUND_PLAY) {
        return;
    }
    if (m_touch_count >= SOUND_MAX_PAIR_USES) {
        return;
    }

    touch_pressed = 0;
    player = g_active_player_slot;
    if (g_touch_info[player].held != 0) {
        if (g_touch_info[player].edge != 0) {
            touch_pressed = 1;
        }
    }
    if (touch_pressed == 0) {
        return;
    }

    dx = g_touch_info[player].x - (m_notes[slot].x >> 12);
    dy = g_touch_info[player].y - (m_notes[slot].y >> 12);

    if (dx > SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dx < -SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dy > SOUND_TOUCH_RADIUS) {
        return;
    }
    if (dy < -SOUND_TOUCH_RADIUS) {
        return;
    }

    m_notes[slot].state = NOTE_OPENING;
    m_notes[slot].timer = 0;
    m_notes[slot].frame = 0;
    m_touch_count++;
    Audio::play_bank2_2_d(NCS_SE_MGS_SSOPEN);
}

void dScMgSound_c::note_state_opening(int idx)
{
    u8 note;
    u8 pattern;

    m_notes[idx].timer = m_notes[idx].timer + 1;
    if (m_notes[idx].timer < s_sound_note_opening_times[m_notes[idx].frame])
        return;
    m_notes[idx].timer = 0;
    m_notes[idx].frame = m_notes[idx].frame + 1;
    if (m_notes[idx].frame <= SOUND_NOTE_LAST_FRAME)
        return;
    m_notes[idx].frame = SOUND_NOTE_LAST_FRAME;
    m_notes[idx].state = NOTE_OPEN;

    m_queue[m_queue_len] = m_notes[idx].note + 1;
    m_queue[m_queue_len] |= idx << 8;
    m_queue_len++;
    m_queue_timer = SOUND_INTRO_FRAMES;

    spawn_pops(idx);
    note = m_notes[idx].note;

    if (is_alt_variant()) {
        pattern = m_pattern;
        if (pattern == SOUND_PATTERN_SFX_A || pattern == SOUND_PATTERN_SFX_B) {
            if (s_sound_note_playback_kinds[note] == SOUND_PLAYBACK_SFX) {
                sound_play_bank2_2_d(s_sound_note_sfx[note]);
            } else {
                play_char_voice2_d(m_bank, s_sound_note_sfx[note]);
            }
        } else if (pattern == SOUND_PATTERN_VOICES) {
            int bank_index = note - SOUND_VOICE_NOTE_BASE;
            int sound_group = 0;
            while (bank_index >= SOUND_BANKS) {
                bank_index -= SOUND_BANKS;
                sound_group++;
            }
            play_char_voice2_d(
                    bank_index, s_sound_note_sfx[SOUND_VOICE_NOTE_BASE + sound_group * SOUND_BANKS]
            );
        } else {
            Audio::play_bank2_2_d(s_sound_note_sfx[note]);
        }
    } else {
        pattern = m_pattern;
        if (pattern == SOUND_PATTERN_SFX_A || pattern == SOUND_PATTERN_SFX_B) {
            sound_play_bank2_2_d(s_sound_note_sfx[note]);
        } else if (pattern == SOUND_PATTERN_VOICES) {
            play_char_voice2_d(m_bank, s_sound_note_sfx[note]);
        } else if (pattern == SOUND_PATTERN_MIXED) {
            if (s_sound_note_playback_kinds[note] == SOUND_PLAYBACK_SFX) {
                Audio::play_bank2_2_d(s_sound_note_sfx[note]);
            } else {
                play_char_voice2_d(m_bank, s_sound_note_sfx[note]);
            }
        } else {
            Audio::play_bank2_2_d(s_sound_note_sfx[note]);
        }
    }

    if (m_touch_count == 1)
        m_table.play_cheer_loop();
}

void dScMgSound_c::note_state_open(int slot)
{
    if (m_touch_count == 0) {
        m_notes[slot].state = NOTE_CLOSING;
    }
}

void dScMgSound_c::note_state_closing(int slot)
{
    unsigned char frame;
    m_notes[slot].timer = (unsigned short)(m_notes[slot].timer + 1);
    frame = m_notes[slot].frame;
    if (m_notes[slot].timer < s_sound_note_closing_times[frame])
        return;
    m_notes[slot].timer = 0;
    m_notes[slot].frame = (unsigned char)(m_notes[slot].frame - 1);
    if (m_notes[slot].frame == 0)
        m_notes[slot].state = NOTE_WAIT;
}

void dScMgSound_c::note_state_scroll(int slot)
{
    int column;
    int previous_offset;
    int row_size;

    m_notes[slot].x -= FX32_CONST(16);

    if (is_alt_variant() != 0) {
        row_size = s_sound_scroll_row_length_alt[m_pattern];
    } else {
        row_size = s_sound_scroll_row_length[m_pattern];
    }

    if (m_notes[slot].checked == 0) {
        column = slot;
        if (slot >= row_size) {
            do {
                column = column - row_size;
            } while (column >= row_size);
        }
        if (column == 0) {
            m_notes[slot].checked = 1;
            return;
        }
        for (previous_offset = 0; previous_offset < column; previous_offset++) {
            int previous_slot = slot - previous_offset - 1;
            if (m_notes[previous_slot].alive != 0) {
                if ((m_notes[slot].x - m_notes[previous_slot].x) >> 12 <= SOUND_FLY_CATCHUP_PX) {
                    m_notes[slot].checked = 1;
                    m_notes[previous_slot].state = NOTE_SCROLL;
                }
            }
        }
    }

    if (m_notes[slot].x >> 12 > -SOUND_TOUCH_RADIUS)
        return;

    m_notes[slot].alive = 0;
    m_notes[slot].shown = 0;
}

void dScMgSound_c::reveal_unmatched()
{
    int row_size;
    int row;
    int last_alive_slot;
    int row_offset;
    if (is_alt_variant()) {
        row_size = s_sound_row_length_alt[m_pattern];
    } else {
        row_size = s_sound_row_length[m_pattern];
    }
    for (row = 0, row_offset = 0; row < SOUND_NUM_ROWS; row++) {
        int column;
        last_alive_slot = -1;
        for (column = 0; column < row_size; column++) {
            int slot = column + row_offset;
            if (m_notes[slot].alive != 0)
                last_alive_slot = slot;
        }
        if (last_alive_slot != -1) {
            m_notes[last_alive_slot].state = NOTE_SCROLL;
        }
        row_offset += row_size;
    }
}

void dScMgSound_c::update_notes()
{
    int slot;
    for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
        if (m_notes[slot].alive != 0) {
            (this->*s_sound_note_state_table[m_notes[slot].state].pmf)(slot);
        }
    }
}

void dScMgSound_c::check_pair()
{
    if (m_queue_len < SOUND_MAX_PAIR_USES)
        return;
    if (m_queue_timer != 0) {
        m_queue_timer -= 1;
        if ((short)m_queue_timer <= 0)
            m_queue_timer = 0;
        return;
    }
    if ((m_queue[0] & 0xff) == (m_queue[1] & 0xff)) {
        m_notes[m_queue[0] >> 8].alive = 0;
        m_notes[m_queue[1] >> 8].alive = 0;
        sound_play_bank2_2_d(NCS_SE_SYS_CORRECT_CHIME);
        m_table.play_match();
    } else {
        m_notes[m_queue[0] >> 8].state = NOTE_CLOSING;
        m_notes[m_queue[1] >> 8].state = NOTE_CLOSING;
        sound_play_bank2_2_d(NCS_SE_SYS_BUZZER);
        m_tries--;
        sound_play_bank2_2_d(NCS_SE_MGM_HERU_HEART);
        m_table.play_miss();
    }
    m_queue[1] = 0;
    m_queue[0] = m_queue[1];
    m_queue_len = 0;
    m_touch_count = 0;
}

void dScMgSound_c::check_round_over()
{
    if (m_tries == 0) {
        m_state = ROUND_RESULT;
        m_result_timer = SOUND_RESULT_FRAMES;
        return;
    }
    {
        int has_alive_note = 0;
        int slot;
        for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
            if (m_notes[slot].alive != 0) {
                has_alive_note++;
                break;
            }
        }
        if (has_alive_note != 0)
            return;
        m_result_timer = SOUND_RESULT_FRAMES;
        m_state = ROUND_RESULT;
    }
}

void dScMgSound_c::spawn_pops(int note_slot)
{
    int spawn_index;
    int pop_slot;
    const u8* sprite_entry = s_sound_pop_spawn_kinds;

    for (spawn_index = 0; spawn_index < SOUND_POPS_PER_NOTE; sprite_entry++, spawn_index++) {
        for (pop_slot = 0; pop_slot < POP_NUM; pop_slot++) {
            if (m_pops[pop_slot].active == 0) {
                m_pops[pop_slot].active = 1;
                m_pops[pop_slot].x = m_notes[note_slot].x;
                m_pops[pop_slot].y = m_notes[note_slot].y - FX32_CONST(8);
                m_pops[pop_slot].start_y = m_pops[pop_slot].y;
                m_pops[pop_slot].sprite = *sprite_entry;
                m_pops[pop_slot].kind = *sprite_entry;
                m_pops[pop_slot].timer = 0;
                if (m_notes[note_slot].note == SOUND_STAGGER_NOTE) {
                    if (spawn_index >= SOUND_POPS_PER_NOTE) {
                        m_pops[pop_slot].timer = 16;
                    } else {
                        m_pops[pop_slot].timer = 8;
                    }
                }
                m_pops[pop_slot].scale = FX32_CONST(1.0);
                m_pops[pop_slot].vel_x = 0;
                m_pops[pop_slot].vel_y = 0;
                m_pops[pop_slot].state = 0;
                m_pops[pop_slot].phase = POP_START;
                break;
            }
        }
    }
}

void dScMgSound_c::update_pops()
{
    int slot;
    for (slot = 0; slot < POP_NUM; slot++) {
        if (m_pops[slot].active != 0) {
            (this->*s_sound_pop_update_table[m_pops[slot].state].pmf)(slot);
        }
    }
}

void dScMgSound_c::pop00_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop00_table[phase])(slot);
}

void dScMgSound_c::pop00_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop00_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = 0;
    m_pops[slot].vel_x = s_sound_pop00_vx[m_pops[slot].kind];
    m_pops[slot].dir = s_sound_pop00_dirs[m_pops[slot].kind];
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop00_fly(int slot)
{
    int dir;

    m_pops[slot].x += m_pops[slot].vel_x;

    dir = m_pops[slot].dir;
    if (dir == 0) {
        m_pops[slot].vel_x -= FX32_CONST(0.0625);
        if (m_pops[slot].vel_x < -FX32_CONST(0.75)) {
            m_pops[slot].vel_x = -FX32_CONST(0.75);
            m_pops[slot].dir = 1;
        }
    } else if (dir != 0) {
        m_pops[slot].vel_x += FX32_CONST(0.0625);
        if (m_pops[slot].vel_x > FX32_CONST(0.75)) {
            m_pops[slot].vel_x = FX32_CONST(0.75);
            m_pops[slot].dir = 0;
        }
    }

    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y -= FX32_CONST(0.046875);

    if ((m_pops[slot].start_y - m_pops[slot].y) >> 12 >= 0x40) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop00_finish(int slot)
{ }

void dScMgSound_c::pop01_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop01_table[phase].pmf)(slot);
}

void dScMgSound_c::pop01_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop01_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = -FX32_CONST(2.5);
    m_pops[slot].vel_x = s_sound_pop01_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop01_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].vel_y = 0;
        m_pops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::pop01_finish(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.0625);
    if (((m_pops[slot].start_y - m_pops[slot].y) >> 0xc) > 0x18)
        return;
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop02_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop02_table[phase].pmf)(slot);
}

void dScMgSound_c::pop02_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop02_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = -FX32_CONST(2);
    m_pops[slot].vel_x = s_sound_pop02_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop02_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.0625);
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].vel_y = 0;
        m_pops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::pop02_finish(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.0625);
    if (((m_pops[slot].start_y - m_pops[slot].y) >> 0xc) > 0x10)
        return;
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop03_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop03_table[phase].pmf)(slot);
}

void dScMgSound_c::pop03_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop03_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = -FX32_CONST(4.5);
    m_pops[slot].vel_x = s_sound_pop03_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop03_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.25);
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].vel_y = 0;
        m_pops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::pop03_finish(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (((m_pops[slot].start_y - m_pops[slot].y) >> 0xc) > 0x20)
        return;
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop04_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop04_table[phase].pmf)(slot);
}

void dScMgSound_c::pop04_start(int slot)
{
    m_pops[slot].scale = FX32_CONST(3.0);
    m_pops[slot].visible = 1;
    m_pops[slot].vel_y = -FX32_CONST(1.0);
    m_pops[slot].vel_x = s_sound_pop04_vx[m_pops[slot].kind];
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop04_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    if (m_pops[slot].scale > FX32_CONST(0.5)) {
        m_pops[slot].scale -= FX32_CONST(0.0625);
        if (m_pops[slot].scale < FX32_CONST(0.5))
            m_pops[slot].scale = FX32_CONST(0.5);
    }
    m_pops[slot].vel_y -= FX32_CONST(0.0078125);
    {
        int rise_pixels = (m_pops[slot].start_y - m_pops[slot].y) >> 12;
        if (rise_pixels >= 0x38) {
            m_pops[slot].active = 0;
            m_pops[slot].visible = 0;
        }
    }
}

void dScMgSound_c::pop04_finish(int slot)
{ }

void dScMgSound_c::pop05_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop05_table[phase].pmf)(slot);
}

void dScMgSound_c::pop05_start(int slot)
{
    unsigned char kind;
    m_pops[slot].visible = 1;
    kind = m_pops[slot].kind;
    m_pops[slot].x += s_sound_pop05_x_offsets[kind];
    m_pops[slot].vel_y = -FX32_CONST(4);
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop05_fly(int slot)
{
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.25);
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].vel_y = 0;
        m_pops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::pop05_finish(int slot)
{
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.0625);
    if (((m_pops[slot].start_y - m_pops[slot].y) >> 12) <= 0x18) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop06_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop06_table[phase].pmf)(slot);
}

void dScMgSound_c::pop06_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].vel_y = 0;
    m_pops[slot].vel_x = s_sound_pop06_vx[m_pops[slot].kind];
    m_pops[slot].phase = POP_FLY;
    m_pops[slot].timer = 0;
}

void dScMgSound_c::pop06_fly(int slot)
{
    int velocity_x;
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    velocity_x = m_pops[slot].vel_x;
    if (velocity_x > FX32_CONST(0.0078125)) {
        m_pops[slot].vel_x = velocity_x - FX32_CONST(0.0078125);
    } else if (velocity_x < -FX32_CONST(0.0078125)) {
        m_pops[slot].vel_x = velocity_x + FX32_CONST(0.0078125);
    }
    m_pops[slot].vel_y -= FX32_CONST(0.015625);
    m_pops[slot].timer += 1;
    if (m_pops[slot].timer >= 40) {
        m_pops[slot].timer = 0;
        m_pops[slot].phase = POP_FINISH;
        m_pops[slot].dir = 0;
        m_pops[slot].vel_x = FX32_CONST(0.75);
    }
}

void dScMgSound_c::pop06_finish(int slot)
{
    int direction;
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y -= FX32_CONST(0.015625);
    direction = m_pops[slot].dir;
    if (direction == 0) {
        m_pops[slot].vel_x -= FX32_CONST(0.0625);
        if (m_pops[slot].vel_x < -FX32_CONST(0.75)) {
            m_pops[slot].vel_x = -FX32_CONST(0.75);
            m_pops[slot].dir = 1;
        }
    } else if (direction != 0) {
        m_pops[slot].vel_x += FX32_CONST(0.0625);
        if (m_pops[slot].vel_x > FX32_CONST(0.75)) {
            m_pops[slot].vel_x = FX32_CONST(0.75);
            m_pops[slot].dir = 0;
        }
    }
    if ((m_pops[slot].start_y - m_pops[slot].y) >> 12 >= 0x30) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop07_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop07_table[phase].pmf)(slot);
}

void dScMgSound_c::pop07_start(int slot)
{
    unsigned short delay = m_pops[slot].timer;
    if (delay != 0) {
        m_pops[slot].timer = delay - 1;
        if ((short)m_pops[slot].timer < 0)
            m_pops[slot].timer = 0;
        return;
    }
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop07_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = -FX32_CONST(4);
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop07_fly(int slot)
{
    int velocity_y = m_pops[slot].vel_y;
    int position_y = m_pops[slot].y;
    m_pops[slot].y = position_y + velocity_y;
    velocity_y = m_pops[slot].vel_y;
    m_pops[slot].vel_y = velocity_y + FX32_CONST(0.25);
    {
        int rise = m_pops[slot].start_y - m_pops[slot].y;
        rise >>= 12;
        if (rise >= 0x20) {
            m_pops[slot].active = 0;
            m_pops[slot].visible = 0;
        }
    }
}

void dScMgSound_c::pop07_finish(int slot)
{ }

void dScMgSound_c::pop08_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop08_table[phase].pmf)(slot);
}

void dScMgSound_c::pop08_start(int slot)
{
    unsigned char kind;
    m_pops[slot].visible = 1;
    kind = m_pops[slot].kind;
    m_pops[slot].x += s_sound_pop08_x_offsets[kind];
    m_pops[slot].vel_y = -FX32_CONST(4);
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop08_fly(int slot)
{
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.25);
    if (m_pops[slot].vel_y > 0) {
        m_pops[slot].vel_y = 0;
        m_pops[slot].phase = POP_FINISH;
    }
}

void dScMgSound_c::pop08_finish(int slot)
{
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y -= FX32_CONST(0.0234375);
    if ((m_pops[slot].start_y - m_pops[slot].y) >> 0xc >= 0x3c) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop09_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop09_table[phase])(slot);
}

void dScMgSound_c::pop09_start(int slot)
{
    unsigned char kind;
    m_pops[slot].visible = 1;
    kind = m_pops[slot].kind;
    m_pops[slot].x += s_sound_pop09_x_offsets[kind];
    m_pops[slot].vel_y = -FX32_CONST(3.5);
    m_pops[slot].vel_x = s_sound_pop09_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop09_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (m_pops[slot].vel_y <= 0)
        return;
    m_pops[slot].vel_y = 0;
    m_pops[slot].phase = POP_FINISH;
    m_pops[slot].timer = 0;
}

void dScMgSound_c::pop09_finish(int slot)
{
    int scale = m_pops[slot].scale;
    if (scale > FX32_CONST(0.5)) {
        m_pops[slot].scale = scale - FX32_CONST(0.0234375);
        if (m_pops[slot].scale < FX32_CONST(0.5))
            m_pops[slot].scale = FX32_CONST(0.5);
    }
    m_pops[slot].timer += 1;
    if (m_pops[slot].timer >= 32) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop10_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*s_sound_pop10_table[phase])(slot);
}

void dScMgSound_c::pop10_start(int slot)
{
    unsigned char kind;
    m_pops[slot].visible = 1;
    kind = m_pops[slot].kind;
    m_pops[slot].x += s_sound_pop10_x_offsets[kind];
    m_pops[slot].vel_y = -FX32_CONST(3.125);
    m_pops[slot].vel_x = s_sound_pop10_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop10_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (m_pops[slot].vel_y <= 0)
        return;
    m_pops[slot].vel_y = 0;
    m_pops[slot].phase = POP_FINISH;
    m_pops[slot].timer = 0;
}

void dScMgSound_c::pop10_finish(int slot)
{
    int scale = m_pops[slot].scale;
    if (scale > FX32_CONST(0.5)) {
        m_pops[slot].scale = scale - FX32_CONST(0.02734375);
        if (m_pops[slot].scale < FX32_CONST(0.5))
            m_pops[slot].scale = FX32_CONST(0.5);
    }
    m_pops[slot].timer += 1;
    if (m_pops[slot].timer >= 32) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop11_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*(s_sound_pop11_table[phase].pmf))(slot);
}

void dScMgSound_c::pop11_start(int slot)
{
    m_pops[slot].visible = 1;
    m_pops[slot].x += s_sound_pop11_x_offsets[m_pops[slot].kind];
    m_pops[slot].vel_y = -FX32_CONST(2.5);
    m_pops[slot].vel_x = s_sound_pop11_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop11_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (m_pops[slot].vel_y <= 0)
        return;
    m_pops[slot].vel_y = 0;
    m_pops[slot].phase = POP_FINISH;
    m_pops[slot].timer = 0;
}

void dScMgSound_c::pop11_finish(int slot)
{
    int scale = m_pops[slot].scale;
    if (scale > FX32_CONST(0.65625)) {
        m_pops[slot].scale = scale - FX32_CONST(0.0234375);
        if (m_pops[slot].scale < FX32_CONST(0.65625))
            m_pops[slot].scale = FX32_CONST(0.65625);
    }
    m_pops[slot].timer += 1;
    if (m_pops[slot].timer >= 24) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

void dScMgSound_c::pop12_update(int slot)
{
    unsigned char phase = m_pops[slot].phase;
    (this->*(s_sound_pop12_table[phase].pmf))(slot);
}

void dScMgSound_c::pop12_start(int slot)
{
    unsigned char kind;
    m_pops[slot].visible = 1;
    kind = m_pops[slot].kind;
    m_pops[slot].x += s_sound_pop12_x_offsets[kind];
    m_pops[slot].vel_y = -FX32_CONST(2.25);
    m_pops[slot].vel_x = s_sound_pop12_vx[m_pops[slot].kind];
    m_pops[slot].timer = 0;
    m_pops[slot].phase = POP_FLY;
}

void dScMgSound_c::pop12_fly(int slot)
{
    m_pops[slot].x += m_pops[slot].vel_x;
    m_pops[slot].y += m_pops[slot].vel_y;
    m_pops[slot].vel_y += FX32_CONST(0.125);
    if (m_pops[slot].vel_y <= 0)
        return;
    m_pops[slot].vel_y = 0;
    m_pops[slot].phase = POP_FINISH;
    m_pops[slot].timer = 0;
}

void dScMgSound_c::pop12_finish(int slot)
{
    int scale = m_pops[slot].scale;
    if (scale > FX32_CONST(0.84375)) {
        m_pops[slot].scale = scale - FX32_CONST(0.0234375);
        if (m_pops[slot].scale < FX32_CONST(0.84375))
            m_pops[slot].scale = FX32_CONST(0.84375);
    }
    m_pops[slot].timer += 1;
    if (m_pops[slot].timer >= 24) {
        m_pops[slot].active = 0;
        m_pops[slot].visible = 0;
    }
}

extern "C" void mg_render_sprite_both_pal_mtx(OamEntry* attr, int x, int y, int palette, Mat2x2* matrix);

void dScMgSound_c::draw_pops()
{
    int slot;

    int sinAngle = FX_SinCosTable_[0];
    long long cosAngle = FX_SinCosTable_[1];

    for (slot = 0; slot < POP_NUM; slot++) {
        if (m_pops[slot].visible) {
            Mat2x2 matrix;
            long long scale = m_pops[slot].scale;
            int x = m_pops[slot].x;
            int y = m_pops[slot].y;
            int scaled_cos = (int)((cosAngle * scale + FX32_CONST(0.5)) >> 12);
            int scaled_sin = FX_MUL(sinAngle, (int)scale);
            matrix.m00 = scaled_cos;
            matrix.m11 = scaled_cos;
            matrix.m01 = scaled_sin;
            matrix.m10 = -scaled_sin;
            mg_render_sprite_both_pal_mtx(
                    s_sound_pops_sprites[m_pops[slot].sprite],
                    (x >> 12) - SOUND_POP_ORIGIN_X,
                    (y >> 12) - SOUND_POP_ORIGIN_Y,
                    -1,
                    &matrix
            );
        }
        sinAngle = FX_SinCosTable_[0];
    }
}

OamEntry s_sound_notes_sprite5[2] = {
    { 0x4000, 0xc1e8, 0x3017, 0x0000 },
    { 0x00e0, 0x8000, 0x4012, 0xffff },
};
OamEntry s_sound_notes_sprite4[2] = {
    { 0x4000, 0xc1e0, 0x3016, 0x0000 },
    { 0x40e0, 0xc1e0, 0x4097, 0xffff },
};
OamEntry s_sound_notes_sprite6[2] = {
    { 0x4000, 0xc1e8, 0x3017, 0x0000 },
    { 0x40e0, 0xc1e8, 0x408f, 0xffff },
};
OamEntry s_sound_notes_sprite2[3] = {
    { 0x4000, 0xc1e0, 0x3016, 0x0000 },
    { 0x00e0, 0x81e8, 0x4081, 0x0000 },
    { 0x80e0, 0x8008, 0x4085, 0xffff },
};
OamEntry s_sound_notes_sprite3[3] = {
    { 0x4000, 0xc1e0, 0x3016, 0x0000 },
    { 0x00e0, 0x81e8, 0x4101, 0x0000 },
    { 0x80e0, 0x8008, 0x4105, 0xffff },
};
OamEntry s_sound_notes_sprite1[3] = {
    { 0x40f0, 0x81e0, 0x4040, 0x0000 },
    { 0x40f0, 0x8000, 0x4044, 0x0000 },
    { 0x4000, 0xc1e0, 0x3016, 0xffff },
};
OamEntry s_sound_notes_sprite0[3] = {
    { 0x40f0, 0x81e0, 0x4000, 0x0000 },
    { 0x40f0, 0x8000, 0x4004, 0x0000 },
    { 0x4000, 0xc1e0, 0x3016, 0xffff },
};
OamEntry* s_sound_notes_sprites[7]
        = { s_sound_notes_sprite0, s_sound_notes_sprite1, s_sound_notes_sprite2, s_sound_notes_sprite3,
            s_sound_notes_sprite4, s_sound_notes_sprite5, s_sound_notes_sprite6 };
void dScMgSound_c::draw_notes()
{
    int slot;
    for (slot = 0; slot < SOUND_MAX_NOTES; slot++) {
        if (m_notes[slot].shown != 0 && m_notes[slot].alive != 0) {
            int screen_x = m_notes[slot].x >> 12;
            int screen_y = m_notes[slot].y >> 12;
            int priority = 0;
            if (m_state != ROUND_PLAY)
                priority = 1;
            hud_render_sprite(s_sound_notes_sprites[m_notes[slot].frame], screen_x, screen_y, -1, priority);
        }
    }
}

void dScMgSound_c::draw_tries()
{
    mg_draw_stock_counter(m_tries, 1);
}

void dScMgSound_c::start_win_sprite_a()
{
    m_sprite_a.active = 1;
    m_sprite_a.timer = 0;
    m_sprite_a.frame = 0;
}

void dScMgSound_c::update_win_sprite_a()
{
    if (m_sprite_a.active == 0)
        return;
    if (m_sprite_a.frame >= SOUND_WIN_A_FRAMES)
        return;
    m_sprite_a.timer++;
    if (m_sprite_a.timer < s_sound_win_sprite_a_times[m_sprite_a.frame])
        return;
    m_sprite_a.timer = 0;
    m_sprite_a.frame++;
}

void dScMgSound_c::draw_win_sprite_a()
{
    if (m_sprite_a.visible == 0)
        return;
    hud_render_sprite(
            s_sound_win_sprite_a_sprites[m_sprite_a.frame], m_sprite_a.x >> 0xc, m_sprite_a.y >> 0xc, -1, -1
    );
}

void dScMgSound_c::start_win_sprite_b()
{
    m_sprite_b.active = 1;
    m_sprite_b.timer = 0;
    m_sprite_b.frame = 0;
}

void dScMgSound_c::update_win_sprite_b()
{
    if (m_sprite_b.active == 0)
        return;
    if (m_sprite_b.frame >= SOUND_WIN_B_FRAMES)
        return;
    m_sprite_b.timer += 1;
    if (m_sprite_b.timer < s_sound_win_sprite_b_times[m_sprite_b.frame])
        return;
    m_sprite_b.timer = 0;
    m_sprite_b.frame += 1;
}

void dScMgSound_c::draw_win_sprite_b()
{
    if (m_sprite_b.visible == 0)
        return;
    hud_render_sprite(
            s_sound_win_sprite_b_sprites[m_sprite_b.frame], m_sprite_b.x >> 0xc, m_sprite_b.y >> 0xc, -1, -1
    );
}
