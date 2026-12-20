#pragma defer_codegen off

#include "game/scene/versus_entry_scene.h"
#include "game/stage/area_ids.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/approach.h"

extern "C" {
void decompress_lz16(void*, void*);
void deallocate(void*);

extern unsigned char g_vs_course_index;

extern int link_is_not_host(void);

int get_language_index(void);

extern OamEntry* s_choice_icon_sprites[];
extern OamEntry s_left_arrow_sprite[];
extern OamEntry s_right_arrow_sprite[];
extern OamEntry* s_character_icon_sprites[];
}

dScEntry_c::~dScEntry_c()
{ }

dScEntry_c::icon_c::~icon_c()
{ }

SpriteAnimation::~SpriteAnimation()
{ }

void dScEntry_c::icon_c::render()
{
    volatile s16 xy[2];
    u16* screen_map;
    int palette_bits;
    int row;
    int column;
    int half_width;
    int half_height;
    void* sprite;
    int y;
    int x;

    xy[0] = m_x;
    xy[1] = m_y;

    switch (m_param_a) {
        case ENTRY_ICON_COURSE_CHOICE: {
            int sprite_index;
            void* sprite_data;
            int scale;

            sprite_index = m_param_b;
            if (m_on == 0) {
                if (m_ready != 0)
                    sprite_index += ENTRY_NUM_VS_COURSES;
            }
            sprite_data = (void*)s_choice_icon_sprites[sprite_index];

            scale = m_press_timer;
            if (scale <= 0) {
                scale = FX32_CONST(1.0);
            } else if (scale < ENTRY_COURSE_PRESS_FRAMES / 2) {
                scale = (scale << 8) + FX32_ONE;
            } else {
                scale = ((ENTRY_COURSE_PRESS_FRAMES - scale) << 8) + FX32_ONE;
            }

            g_oam::render(1, (OamEntry*)sprite_data, xy[0], xy[1], -1, -1, scale, scale, 0, -1);
            return;
        }

        case ENTRY_ICON_OPTION_ROW:
        case ENTRY_ICON_SOUND_MODE:
        case ENTRY_ICON_BACKLIGHT_SWITCH:
            palette_bits = (m_on != 0) ? ENTRY_PLTT_OPTION_ON : ENTRY_PLTT_OPTION_OFF;
            if (0) {
                case ENTRY_ICON_HALF_BUTTON:
                case ENTRY_ICON_UNUSED_PANEL:
                case ENTRY_ICON_WIDE_BUTTON:
                case ENTRY_ICON_CENTER_BUTTON:
                    palette_bits = (m_on != 0) ? ENTRY_PLTT_BUTTON_ON : ENTRY_PLTT_BUTTON_OFF;
            }
            half_width = m_half_w;
            screen_map = (u16*)G2S_GetBG2ScrPtr();
            x = m_x;
            half_height = m_half_h;
            x -= half_width;
            x >>= 3;
            screen_map += x;
            y = m_y;
            y -= half_height;
            screen_map += (y >> 3) << 5;
            for (row = 0; row < m_half_h >> 2; row++) {
                for (column = 0; column < half_width >> 2; column++) {
                    screen_map[column] = (u16)(palette_bits | (screen_map[column] & ENTRY_SCR_NO_PALETTE));
                    half_width = m_half_w;
                }
                screen_map += ENTRY_SCR_WIDTH_TILES;
            }
            return;

        case ENTRY_ICON_LEFT_ARROW:
            if (m_on != 0)
                xy[0] = (s16)(xy[0] - ENTRY_ARROW_NUDGE);
            sprite = s_left_arrow_sprite;
            break;

        case ENTRY_ICON_RIGHT_ARROW:
            if (m_on != 0)
                xy[0] = (s16)(xy[0] + ENTRY_ARROW_NUDGE);
            sprite = s_right_arrow_sprite;
            break;

        case ENTRY_ICON_COURSE_MARKER:
            if (link_is_not_host() != 0 && m_param_b >= ENTRY_MAX_PLAYERS)
                return;
            sprite = s_character_icon_sprites[m_param_b];
            break;

        case ENTRY_ICON_SOUND_CAPTION:
        case ENTRY_ICON_BACKLIGHT_CAPTION:
        case ENTRY_ICON_LEFT_BUTTON:
        default:
            return;
    }

    g_oam ::render_sub((OamEntry*)sprite, xy[0], xy[1]);
}

void dScEntry_c::icon_c::behavior()
{
    if (m_param_a == ENTRY_ICON_COURSE_MARKER) {
        if (m_param_b == g_vs_course_index) {
            approach_linear2(m_y, ENTRY_MARKER_SHOWN_Y, ENTRY_MARKER_SPEED);
        } else {
            if (approach_linear2(m_y, -ENTRY_MARKER_HIDDEN_Y, ENTRY_MARKER_SPEED) != 0)
                m_param_b = g_vs_course_index;
        }
    }
    dThIcon_c::behavior();
}

void dScEntry_c::icon_c::place_at(int type, int index, s16 x, s16 y)
{
    int touch_kind;
    int width_language, height_language;
    m_param_a = type;
    m_param_b = index;
    touch_kind = (m_param_a < ENTRY_ICON_COURSE_CHOICE) ? ENTRY_TOUCH_ON_ENTER
            : (m_param_a < ENTRY_ICON_COURSE_MARKER)    ? ENTRY_TOUCH_ON_NEW_TOUCH
                                                        : ENTRY_TOUCH_NEVER;
    if (type == ENTRY_ICON_SOUND_CAPTION) {
        width_language = get_language_index();
        height_language = get_language_index();
        dThIcon_c::place_at(
                touch_kind,
                x,
                y,
                s_sound_caption_half_extents_by_language[width_language].w,
                s_sound_caption_half_extents_by_language[height_language].h
        );
    } else if (type == ENTRY_ICON_BACKLIGHT_CAPTION) {
        width_language = get_language_index();
        height_language = get_language_index();
        dThIcon_c::place_at(
                touch_kind,
                x,
                y,
                s_backlight_caption_half_extents_by_language[width_language].w,
                s_backlight_caption_half_extents_by_language[height_language].h
        );
    } else if (type == ENTRY_ICON_CENTER_BUTTON) {
        width_language = get_language_index();
        height_language = get_language_index();
        dThIcon_c::place_at(
                touch_kind,
                x,
                y,
                s_center_button_half_extents_by_language[width_language].w,
                s_center_button_half_extents_by_language[height_language].h
        );
    } else {
        dThIcon_c::place_at(touch_kind, x, y, s_icon_half_extents[type].w, s_icon_half_extents[type].h);
    }
}

void dScEntry_c::graphCallback_c::init(dScEntry_c* scene, int screen_base)
{
    entry_scene = scene;
    bg2_screen_base = screen_base;
}

void dScEntry_c::graphCallback_c::set_bg2_screen_base(int screen_base)
{
    bg2_screen_base = screen_base;
}

void dScEntry_c::graphCallback_c::queue_bg2_screen(void* screen)
{
    if (compressed_bg2_screen == 0)
        compressed_bg2_screen = screen;
}

int dScEntry_c::graphCallback_c::graph_callback2()
{
    u16 value = (u16)(REG_DB_BG2CNT & ~ENTRY_BGCNT_SCRBASE_MASK);
    REG_DB_BG2CNT = value | (bg2_screen_base << 8);

    if (compressed_bg2_screen != 0) {
        unsigned short* screen = (unsigned short*)G2S_GetBG2ScrPtr();
        decompress_lz16(compressed_bg2_screen, screen);
        deallocate(compressed_bg2_screen);
        compressed_bg2_screen = 0;
    }

    if (entry_scene != 0)
        entry_scene->render_icons();

    return 1;
}

dScEntry_c::graphCallback_c::graphCallback_c()
    : compressed_bg2_screen(0)
    , entry_scene(0)
{ }

void dScEntry_c::render_icons()
{
    int icon_count = m_icon_count;
    int icon_index = 0;
    if (icon_count <= 0)
        return;
    icon_c* icon = m_icons;
    do {
        icon->render();
        icon_count = m_icon_count;
        icon_index++;
        icon++;
    } while (icon_index < icon_count);
}

extern "C" {
int session_get_slot_of_rank(int val);
}
extern u8 g_session_player_count;

static inline void set_palette(u16* entry, u16 pal)
{
    *entry = (*entry & ENTRY_SCR_NO_PALETTE) | (u16)(pal << 12);
}

void dScEntry_c::set_slot_border_palette(int slot, int dim)
{
    int players = g_session_player_count;
    u16* map = (u16*)G2_GetBG1ScrPtr();
    u16 pal = session_get_slot_of_rank(slot) + ENTRY_PLAYER_PLTT_BASE;
    u16* p;
    int i;
    int n = ENTRY_MAX_PLAYERS - players;
    int offset = slot * (n * 0x20 + 0xa0) + (n * 0x40 + 0x84);

    p = map + offset;
    if (dim)
        pal -= ENTRY_BORDER_DIM_PLTT;

    set_palette(&p[ENTRY_SCR_ROW_1], pal);
    set_palette(&p[ENTRY_SCR_ROW_2], pal);
    set_palette(&p[ENTRY_SCR_ROW_1 + ENTRY_SLOT_BORDER_WIDTH - 1], pal);
    set_palette(&p[ENTRY_SCR_ROW_2 + ENTRY_SLOT_BORDER_WIDTH - 1], pal);
    for (i = 0; i < ENTRY_SLOT_BORDER_WIDTH; i++) {
        set_palette(&p[0], pal);
        set_palette(&p[ENTRY_SCR_ROW_3], pal);
        p++;
    }
}

extern "C" {
extern u8 s_score_row_start_x[4];
extern OamEntry s_score_star_icon_sprite[];
extern OamEntry s_digit_sprite[];
extern OamEntry s_score_coin_icon_sprite[];
extern s8 g_num_stage_stars[];
extern s16 g_num_coins[];
extern char g_debug_settings[];
}

static inline int entry_player_index(int slot)
{
    return session_get_slot_of_rank(slot);
}

void dScEntry_c::render_player_scores()
{
    int count = g_session_player_count;
    int stride;
    int tens;
    int hundreds;
    int i;
    int d = ENTRY_MAX_PLAYERS - count;
    int xbase;
    xbase = s_score_row_start_x[d];
    stride = (d * 16) + ENTRY_SCORE_STRIDE;
    for (i = 0; i < count; i++) {
        int* p;
        int pid = entry_player_index(i);
        g_oam::render(
                false,
                s_score_star_icon_sprite,
                xbase + i * stride,
                ENTRY_SCORE_STAR_ROW_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        p = (int*)g_oam::render(
                false,
                s_digit_sprite,
                xbase + ENTRY_SCORE_STAR_NUMBER_DX + i * stride,
                ENTRY_SCORE_STAR_ROW_Y,
                -1,
                -1,
                FX32_ONE,
                0
        );
        if (p != 0) {
            int* q = p + 1;
            int val = *q;
            *q = (val & (~ENTRY_OAM_TILE_MASK))
                    | ((g_num_stage_stars[pid] + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
        }
        g_oam::render(
                false,
                s_score_coin_icon_sprite,
                xbase + i * stride,
                ENTRY_SCORE_COIN_ROW_Y,
                -1,
                -1,
                FX32_ONE,
                FX32_ONE,
                0,
                -1
        );
        {
            int n;
            int dx = ENTRY_SCORE_COIN_NUMBER_DX;
            int rem;
            n = (*((int*)(g_debug_settings + DEBUG_SETTINGS_WIN_COUNT_ADD))) + g_num_coins[pid];
            hundreds = n / ENTRY_SCORE_MODULUS;
            rem = n % ENTRY_SCORE_MODULUS;
            tens = rem / ENTRY_SCORE_BASE;
            if (hundreds != 0) {
                p = (int*)g_oam::render(
                        false,
                        s_digit_sprite,
                        xbase + ENTRY_SCORE_COIN_NUMBER_DX + i * stride,
                        ENTRY_SCORE_COIN_ROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        0
                );
                if (p != 0) {
                    int* q = p + 1;
                    int val = *q;
                    *q = (val & (~ENTRY_OAM_TILE_MASK))
                            | ((hundreds + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
                }
                dx = dx + ENTRY_DIGIT_ADVANCE;
            } else {
                dx = dx + ENTRY_DIGIT_GAP_ADVANCE;
            }
            if ((tens != 0) || (hundreds != 0)) {
                p = (int*)g_oam::render(
                        false,
                        s_digit_sprite,
                        xbase + dx + i * stride,
                        ENTRY_SCORE_COIN_ROW_Y,
                        -1,
                        -1,
                        FX32_ONE,
                        0
                );
                if (p != 0) {
                    int* q = p + 1;
                    int val = *q;
                    *q = (val & (~ENTRY_OAM_TILE_MASK))
                            | ((tens + (((u32)(val << 22)) >> 22)) & ENTRY_OAM_TILE_MASK);
                }
                dx = dx + ENTRY_DIGIT_ADVANCE;
            } else {
                dx = dx + ENTRY_DIGIT_GAP_ADVANCE;
            }
            p = (int*)g_oam::render(
                    false,
                    s_digit_sprite,
                    xbase + dx + i * stride,
                    ENTRY_SCORE_COIN_ROW_Y,
                    -1,
                    -1,
                    FX32_ONE,
                    0
            );
            if (p != 0) {
                int* q = p + 1;
                int val = *q;
                *q = (val & (~ENTRY_OAM_TILE_MASK))
                        | (((((u32)(val << 22)) >> 22) + (rem % ENTRY_SCORE_BASE)) & ENTRY_OAM_TILE_MASK);
            }
        }
    }
}

extern "C" {
OamEntry s_entry_anim_sprites[6] = {
    { 0x8018, 0x0008, 0xe282, 0x0000 }, { 0x0018, 0x41f8, 0xe280, 0xffff },
    { 0x0010, 0x001d, 0xe11d, 0x0000 }, { 0x0009, 0x0013, 0xe11e, 0xffff },
    { 0x0010, 0x11cb, 0xe11d, 0x0000 }, { 0x0009, 0x11d5, 0xe11e, 0xffff },
};
}

extern "C" {
OamEntry s_choice_icon3_sprite[1] = {
    { 0x00e0, 0xc1e0, 0x8090, 0xffff },
};
OamEntry s_choice_icon2_sprite[1] = {
    { 0x00e0, 0xc1e0, 0x6080, 0xffff },
};
OamEntry s_left_arrow_sprite[1] = {
    { 0x00f8, 0x41f8, 0xf590, 0xffff },
};
OamEntry s_right_arrow_sprite[1] = {
    { 0x00f8, 0x41f8, 0xf5d0, 0xffff },
};
OamEntry s_choice_icon1_sprite[1] = {
    { 0x00e0, 0xc1e0, 0x4090, 0xffff },
};
OamEntry s_score_star_icon_sprite[1] = {
    { 0x00f0, 0x81f0, 0x948a, 0xffff },
};
OamEntry s_score_coin_icon_sprite[1] = {
    { 0x00f8, 0x41f8, 0x049a, 0xffff },
};
OamEntry s_choice_icon0_sprite[1] = {
    { 0x00e0, 0xc1e0, 0x2080, 0xffff },
};
OamEntry s_character_icon_sprite_sets[16] = {
    { 0x40f0, 0xc180, 0xe200, 0x0000 }, { 0x40f0, 0xc1c0, 0xe208, 0x0000 },
    { 0x40f0, 0xc000, 0xe210, 0x0000 }, { 0x40f0, 0xc040, 0xe218, 0xffff },
    { 0x40f0, 0xc180, 0xe280, 0x0000 }, { 0x40f0, 0xc1c0, 0xe288, 0x0000 },
    { 0x40f0, 0xc000, 0xe290, 0x0000 }, { 0x40f0, 0xc040, 0xe298, 0xffff },
    { 0x40f0, 0xc180, 0xe300, 0x0000 }, { 0x40f0, 0xc1c0, 0xe308, 0x0000 },
    { 0x40f0, 0xc000, 0xe310, 0x0000 }, { 0x40f0, 0xc040, 0xe318, 0xffff },
    { 0x40f0, 0xc180, 0xe380, 0x0000 }, { 0x40f0, 0xc1c0, 0xe388, 0x0000 },
    { 0x40f0, 0xc000, 0xe390, 0x0000 }, { 0x40f0, 0xc040, 0xe398, 0xffff },
};
OamEntry s_character_icon_start_sprites[8] = {
    { 0x40f8, 0x8180, 0x1040, 0x0000 }, { 0x40f8, 0x81a0, 0x1044, 0x0000 },
    { 0x40f8, 0x81c0, 0x1048, 0x0000 }, { 0x40f8, 0x81e0, 0x104c, 0x0000 },
    { 0x40f8, 0x8000, 0x1050, 0x0000 }, { 0x40f8, 0x8020, 0x1054, 0x0000 },
    { 0x40f8, 0x8040, 0x1058, 0x0000 }, { 0x40f8, 0x8060, 0x105c, 0xffff },
};
OamEntry s_choice_icon_alt_sprites[36] = {
    { 0x00e0, 0xc1e0, 0x2088, 0x0000 }, { 0x40e8, 0x81e8, 0x3180, 0x0000 },
    { 0x00e8, 0x4008, 0x3184, 0x0000 }, { 0x40f8, 0x41e8, 0x31c0, 0x0000 },
    { 0x40f8, 0x0008, 0x31c4, 0x0000 }, { 0x4000, 0x81e8, 0x3186, 0x0000 },
    { 0x0000, 0x4008, 0x318a, 0x0000 }, { 0x4010, 0x41e8, 0x31c6, 0x0000 },
    { 0x4010, 0x0008, 0x31ca, 0xffff }, { 0x00e0, 0xc1e0, 0x2088, 0x0000 },
    { 0x40e8, 0x81e8, 0x519a, 0x0000 }, { 0x00e8, 0x4008, 0x519e, 0x0000 },
    { 0x40f8, 0x41e8, 0x51da, 0x0000 }, { 0x40f8, 0x0008, 0x51de, 0x0000 },
    { 0x4000, 0x81e8, 0x5194, 0x0000 }, { 0x0000, 0x4008, 0x5198, 0x0000 },
    { 0x4010, 0x41e8, 0x51d4, 0x0000 }, { 0x4010, 0x0008, 0x51d8, 0xffff },
    { 0x00e0, 0xc1e0, 0x2088, 0x0000 }, { 0x40e8, 0x81e8, 0x7180, 0x0000 },
    { 0x00e8, 0x4008, 0x7184, 0x0000 }, { 0x40f8, 0x41e8, 0x71c0, 0x0000 },
    { 0x40f8, 0x0008, 0x71c4, 0x0000 }, { 0x4000, 0x81e8, 0x7186, 0x0000 },
    { 0x0000, 0x4008, 0x718a, 0x0000 }, { 0x4010, 0x41e8, 0x71c6, 0x0000 },
    { 0x4010, 0x0008, 0x71ca, 0xffff }, { 0x00e0, 0xc1e0, 0x2088, 0x0000 },
    { 0x40e8, 0x81e8, 0x919a, 0x0000 }, { 0x00e8, 0x4008, 0x919e, 0x0000 },
    { 0x40f8, 0x41e8, 0x91da, 0x0000 }, { 0x40f8, 0x0008, 0x91de, 0x0000 },
    { 0x4000, 0x81e8, 0x9194, 0x0000 }, { 0x0000, 0x4008, 0x9198, 0x0000 },
    { 0x4010, 0x41e8, 0x91d4, 0x0000 }, { 0x4010, 0x0008, 0x91d8, 0xffff },
};
OamEntry* s_character_icon_sprites[5] = { s_character_icon_sprite_sets,
                                         &s_character_icon_sprite_sets[4],
                                         &s_character_icon_sprite_sets[8],
                                         &s_character_icon_sprite_sets[12],
                                         s_character_icon_start_sprites };
OamEntry* s_choice_icon_sprites[8]
        = { s_choice_icon0_sprite,         s_choice_icon_alt_sprites,     s_choice_icon1_sprite,
            &s_choice_icon_alt_sprites[9], s_choice_icon2_sprite,         &s_choice_icon_alt_sprites[18],
            s_choice_icon3_sprite,         &s_choice_icon_alt_sprites[27] };
}

#pragma defer_codegen on

extern dScEntry_c::StepProc s_enter_solo_confirm_step;
extern dScEntry_c::StepProc s_enter_step_fade_out_step;
extern dScEntry_c::StepProc s_render_waiting_text_step;
extern dScEntry_c::StepProc s_enter_results_step;
extern dScEntry_c::StepProc s_render_course_select_title_step;
extern dScEntry_c::StepProc s_update_control_settings_step;
extern dScEntry_c::StepProc s_update_quit_step;
extern dScEntry_c::StepProc s_update_step_fade_out_step;
extern dScEntry_c::StepProc s_enter_control_settings_step;
extern dScEntry_c::StepProc s_update_player_sync_step;
extern dScEntry_c::StepProc s_enter_course_select_step;
extern dScEntry_c::StepProc s_update_rematch_prompt_step;
extern dScEntry_c::StepProc s_render_sync_waiting_text_step;
extern dScEntry_c::StepProc s_render_win_counts_step;
extern dScEntry_c::StepProc s_render_control_settings_step;
extern dScEntry_c::StepProc s_enter_quit_confirm_step;
extern dScEntry_c::StepProc s_enter_solo_start_step;
extern dScEntry_c::StepProc s_arm_link_handshake_step;
extern dScEntry_c::StepProc s_update_quit_confirm_step;
extern dScEntry_c::StepProc s_update_solo_confirm_step;
extern dScEntry_c::StepProc s_update_player_select_intro_step;
extern dScEntry_c::StepProc s_enter_quit_step;
extern dScEntry_c::StepProc s_update_sound_settings_step;
extern dScEntry_c::StepProc s_update_rematch_sync_step;
extern dScEntry_c::StepProc s_enter_player_select_intro_step;
extern dScEntry_c::StepProc s_enter_rematch_prompt_step;
extern dScEntry_c::StepProc s_update_settings_sync_step;
extern dScEntry_c::StepProc s_update_recruit_step;
extern dScEntry_c::StepProc s_update_results_step;
extern dScEntry_c::StepProc s_render_sound_settings_step;
extern dScEntry_c::StepProc s_update_match_loading_step;
extern dScEntry_c::StepProc s_enter_settings_sync_step;
extern dScEntry_c::StepProc s_enter_recruit_step;
extern dScEntry_c::StepProc s_enter_rematch_sync_step;
extern dScEntry_c::StepProc s_render_results_step;
extern dScEntry_c::StepProc s_enter_sound_settings_step;
extern dScEntry_c::StepProc s_enter_player_sync_step;
extern dScEntry_c::StepProc s_render_rematch_win_counts_step;
extern dScEntry_c::StepProc s_update_course_select_step;
extern dScEntry_c::StepProc s_enter_quit_message_step;
extern dScEntry_c::StepProc s_enter_match_loading_step;
extern dScEntry_c::StepProc s_update_solo_start_step;
extern dScEntry_c::StepProc s_enter_session_start_step;
extern dScEntry_c::StepProc s_render_recruit_text_step;
extern dScEntry_c::StepProc s_update_step_delay_step;
extern dScEntry_c::StepProc s_update_session_start_step;

dScEntry_c::graphCallback_c s_entry_graph_callback;
extern "C" VsEntryPair s_icon_half_extents[14] __attribute__((aligned(4)))
= { VsEntryPair(0x80, 0x10), VsEntryPair(0x3c, 0x10), VsEntryPair(0x1c, 0x10), VsEntryPair(8, 0x10),
    VsEntryPair(8, 0x10),    VsEntryPair(0x20, 0x10), VsEntryPair(0x30, 0x10), VsEntryPair(0x20, 0x20),
    VsEntryPair(0x28, 0x10), VsEntryPair(0x58, 0x10), VsEntryPair(0x78, 0x10), VsEntryPair(0x20, 0x10),
    VsEntryPair(0xa, 0x10),  VsEntryPair(0, 0) };
extern "C" VsEntryPair s_sound_caption_half_extents_by_language[5] __attribute__((aligned(4)))
= { VsEntryPair(0x20, 0x10),
    VsEntryPair(0x18, 0x10),
    VsEntryPair(0x1c, 0x10),
    VsEntryPair(0x1c, 0x10),
    VsEntryPair(0x20, 0x10) };
extern "C" VsEntryPair s_backlight_caption_half_extents_by_language[5] __attribute__((aligned(4)))
= { VsEntryPair(0x30, 0x10),
    VsEntryPair(0x30, 0x10),
    VsEntryPair(0x30, 0x10),
    VsEntryPair(0x30, 0x10),
    VsEntryPair(0x18, 0x10) };
extern "C" VsEntryPair s_center_button_half_extents_by_language[5] __attribute__((aligned(4)))
= { VsEntryPair(0x20, 0x10),
    VsEntryPair(0x20, 0x10),
    VsEntryPair(0x28, 0x10),
    VsEntryPair(0x20, 0x10),
    VsEntryPair(0x30, 0x10) };

dScEntry_c::VsStepSet entry_delay_steps = { 0, s_update_step_delay_step, 0 };
dScEntry_c::VsStepSet entry_fade_out_steps = { s_enter_step_fade_out_step, s_update_step_fade_out_step, 0 };
dScEntry_c::VsStepSet s_entry_recruit_steps
        = { s_enter_recruit_step, s_update_recruit_step, s_render_recruit_text_step };
dScEntry_c::VsStepSet s_entry_solo_confirm_steps = { s_enter_solo_confirm_step, s_update_solo_confirm_step, 0 };
dScEntry_c::VsStepSet s_entry_session_start_steps
        = { s_enter_session_start_step, s_update_session_start_step, s_render_waiting_text_step };
dScEntry_c::VsStepSet s_entry_solo_start_steps = { s_enter_solo_start_step, s_update_solo_start_step, 0 };
dScEntry_c::VsStepSet s_entry_player_sync_steps
        = { s_enter_player_sync_step, s_update_player_sync_step, s_render_sync_waiting_text_step };
dScEntry_c::VsStepSet entry_player_select_intro_steps
        = { s_enter_player_select_intro_step, s_update_player_select_intro_step, 0 };
dScEntry_c::VsStepSet entry_course_select_steps
        = { s_enter_course_select_step, s_update_course_select_step, s_render_course_select_title_step };
dScEntry_c::VsStepSet entry_match_loading_steps
        = { s_enter_match_loading_step, s_update_match_loading_step, 0 };
dScEntry_c::VsStepSet s_entry_arm_link_handshake_steps = { 0, s_arm_link_handshake_step, 0 };
dScEntry_c::VsStepSet s_entry_results_steps
        = { s_enter_results_step, s_update_results_step, s_render_results_step };
dScEntry_c::VsStepSet s_entry_rematch_prompt_steps
        = { s_enter_rematch_prompt_step, s_update_rematch_prompt_step, s_render_rematch_win_counts_step };
dScEntry_c::VsStepSet s_entry_rematch_sync_steps
        = { s_enter_rematch_sync_step, s_update_rematch_sync_step, s_render_win_counts_step };
dScEntry_c::VsStepSet s_entry_quit_confirm_steps = { s_enter_quit_confirm_step, s_update_quit_confirm_step, 0 };
dScEntry_c::VsStepSet s_entry_quit_steps = { s_enter_quit_step, s_update_quit_step, 0 };
dScEntry_c::VsStepSet s_entry_quit_message_steps = { s_enter_quit_message_step, 0, 0 };
dScEntry_c::VsStepSet s_entry_control_settings_steps
        = { s_enter_control_settings_step, s_update_control_settings_step, s_render_control_settings_step };
dScEntry_c::VsStepSet s_entry_sound_settings_steps
        = { s_enter_sound_settings_step, s_update_sound_settings_step, s_render_sound_settings_step };
dScEntry_c::VsStepSet s_entry_settings_sync_steps
        = { s_enter_settings_sync_step, s_update_settings_sync_step, 0 };

extern "C" u8 s_score_row_start_x[4] = { 0x20, 0x2c, 0x48, 0x00 };

extern "C" s8 s_vs_course_sublevels[4]
        = { SUBLEVEL_VS_MAIN, SUBLEVEL_VS_ISLAND, SUBLEVEL_PEACH_SLIDER, SUBLEVEL_VS_CROSS };

extern "C" const s16 s_left_button_x_by_language[6] = { 0x56, 0x56, 0x4e, 0x56, 0x46, 0x00 };
