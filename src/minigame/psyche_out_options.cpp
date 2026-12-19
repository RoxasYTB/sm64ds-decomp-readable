#include "base_types.h"
#include "minigame/psyche_out_options.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_background_control.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

struct Mat2x2;

#define m_style m_param_a
#define m_variant m_param_b

enum {
    ICON_SOUND_PREV = 0,
    ICON_SOUND_NEXT = 1,
    ICON_SOUND_MODE = 2,
    ICON_LIGHT_ON = 3,
    ICON_LIGHT_OFF = 4,
    ICON_BACK = 5,
    ICON_SOUND_LABEL = 6,
    ICON_LIGHT_LABEL = 7,
    ICON_COUNT = 8
};

enum {
    STYLE_SOUND_MODE = 0,
    STYLE_LIGHT = 1,
    STYLE_SOUND_PREV = 2,
    STYLE_SOUND_NEXT = 3,
    STYLE_SOUND_LABEL = 4,
    STYLE_LIGHT_LABEL = 5,
    STYLE_BACK = 6
};

enum {
    PANEL_SHUT = 0,
    PANEL_OPEN = 1,
    PANEL_CLOSING = 2
};

enum {
    SND_MODE = 0x64,
    SND_BACK = 0x65,
    SND_LIGHT = 0x66,
    SND_REJECT = 0x67
};

enum {
    SUB_BG_BIT = 2
};
#define PSOPT_SOUND_ROW_Y        0x38
#define PSOPT_SOUND_MODE_X       0xac
#define PSOPT_SOUND_PREV_X       0x64
#define PSOPT_SOUND_NEXT_X       0xf4
#define PSOPT_LIGHT_ROW_Y        0x68
#define PSOPT_LIGHT_ON_X         0x8c
#define PSOPT_LIGHT_OFF_X        0xcc
#define PSOPT_LABEL_X            0x18
#define PSOPT_BACK_X             0x80
#define PSOPT_BACK_Y             0xa8
#define PSOPT_CLOSE_FRAMES       20
#define PSOPT_LAST_SOUND_MODE    2
#define PSOPT_PRESS_SHIFT        2
#define PSOPT_MODE_SCREEN_OFFSET 0x19e
#define PSOPT_MODE_FIRST_TILE    0x13
#define PSOPT_SCREEN_ROW 0x20
#define PSOPT_TILE_ROW   0x20
#define PSOPT_MODE_TILES         13
#define PSOPT_DIM_PALETTE_BITS   0x3000
#define PSOPT_TILE_MASK          0xfff
#define PSOPT_SCREEN_ROW_TILES   0x20

extern "C" {
extern void mg_draw_sprite_list_entry(void* sprite, int x, int y, Mat2x2* matrix);

u16 s_ps_opt_sound_prev_sprite[] = { 0x00f8, 0x41f8, 0xd249, 0xffff };
u16 s_ps_opt_sound_next_sprite[] = { 0x00f8, 0x41f8, 0xd247, 0xffff };
extern int get_game_language(void);
int get_sound_mode(void);
void set_sound_mode(int mode);
void turn_backlight_on(void);
void turn_backlight_off(void);
extern unsigned char g_sub_screen_layers;
extern unsigned char g_backlight_enabled;
}
void ps_opt_place_icon(dMgPsOpt_c::TouchIcon_c* icon, int style, int variant, short x, short y);

struct PsOptHalfSize {
    PsOptHalfSize(short w, short h)
        : m_half_w(w)
        , m_half_h(h)
    { }
    ~PsOptHalfSize();

    short m_half_w;
    short m_half_h;
};

PsOptHalfSize s_ps_opt_icon_pos_a[5] = {
    PsOptHalfSize(0x20, 0x10), PsOptHalfSize(0x20, 0x10), PsOptHalfSize(0x18, 0x10),
    PsOptHalfSize(0x1c, 0x10), PsOptHalfSize(0x1c, 0x10),
};
PsOptHalfSize s_ps_opt_icon_pos_b[5] = {
    PsOptHalfSize(0x30, 0x10), PsOptHalfSize(0x18, 0x10), PsOptHalfSize(0x30, 0x10),
    PsOptHalfSize(0x30, 0x10), PsOptHalfSize(0x30, 0x10),
};
PsOptHalfSize s_ps_opt_style_pos[7] = {
    PsOptHalfSize(0x3c, 0x10), PsOptHalfSize(0x1c, 0x10), PsOptHalfSize(0x08, 0x10),
    PsOptHalfSize(0x08, 0x10), PsOptHalfSize(0x18, 0x10), PsOptHalfSize(0x28, 0x10),
    PsOptHalfSize(0x20, 0x10),
};

dMgPsOpt_c::TouchIcon_c::TouchIcon_c()
{ }

dMgPsOpt_c::dMgPsOpt_c()
{
    ps_opt_place_icon(
            &m_icons[ICON_SOUND_MODE],
            STYLE_SOUND_MODE,
            get_sound_mode(),
            PSOPT_SOUND_MODE_X,
            PSOPT_SOUND_ROW_Y
    );
    ps_opt_place_icon(&m_icons[ICON_SOUND_PREV], STYLE_SOUND_PREV, 0, PSOPT_SOUND_PREV_X, PSOPT_SOUND_ROW_Y);
    ps_opt_place_icon(&m_icons[ICON_SOUND_NEXT], STYLE_SOUND_NEXT, 0, PSOPT_SOUND_NEXT_X, PSOPT_SOUND_ROW_Y);
    ps_opt_place_icon(
            &m_icons[ICON_SOUND_LABEL],
            STYLE_SOUND_LABEL,
            0,
            s_ps_opt_icon_pos_a[get_game_language()].m_half_w + PSOPT_LABEL_X,
            PSOPT_SOUND_ROW_Y
    );
    ps_opt_place_icon(&m_icons[ICON_LIGHT_ON], STYLE_LIGHT, 0, PSOPT_LIGHT_ON_X, PSOPT_LIGHT_ROW_Y);
    ps_opt_place_icon(&m_icons[ICON_LIGHT_OFF], STYLE_LIGHT, 0, PSOPT_LIGHT_OFF_X, PSOPT_LIGHT_ROW_Y);
    ps_opt_place_icon(
            &m_icons[ICON_LIGHT_LABEL],
            STYLE_LIGHT_LABEL,
            0,
            s_ps_opt_icon_pos_b[get_game_language()].m_half_w + PSOPT_LABEL_X,
            PSOPT_LIGHT_ROW_Y
    );
    ps_opt_place_icon(&m_icons[ICON_BACK], STYLE_BACK, 0, PSOPT_BACK_X, PSOPT_BACK_Y);

    m_icon_count = ICON_COUNT;
    m_icon_count = 0;
    m_active = PANEL_SHUT;
}

dMgPsOpt_c::~dMgPsOpt_c()
{ }

dMgPsOpt_c::TouchIcon_c::~TouchIcon_c()
{ }

void dMgPsOpt_c::open()
{
    m_icons[ICON_SOUND_MODE].m_on = 1;
    if (g_backlight_enabled != 0) {
        m_icons[ICON_LIGHT_ON].m_on = 1;
        m_icons[ICON_LIGHT_OFF].m_on = 0;
    } else {
        m_icons[ICON_LIGHT_ON].m_on = 0;
        m_icons[ICON_LIGHT_OFF].m_on = 1;
    }
    m_icons[ICON_BACK].m_on = 0;
    g_sub_screen_layers |= SUB_BG_BIT;
    m_icon_count = ICON_COUNT;
    m_active = PANEL_OPEN;
}

void dMgPsOpt_c::close_panel()
{
    g_sub_screen_layers &= ~SUB_BG_BIT;
    m_icon_count = 0;
    m_active = PANEL_SHUT;
}

u8 dMgPsOpt_c::refresh_frame()
{
    u8 state = m_active;

    switch (state) {
        case PANEL_OPEN:
            if (m_icons[ICON_BACK].touch_area_update(-1)) {
                m_icons[ICON_BACK].press();
                m_close_timer = PSOPT_CLOSE_FRAMES;
                m_active = PANEL_CLOSING;
                sound_play_bank2_2_d(SND_BACK);
            } else {
                if (m_icons[ICON_SOUND_MODE].m_ready != 0) {
                    int changed = 0;
                    int mode = get_sound_mode();

                    if (m_icons[ICON_SOUND_MODE].touch_area_update(-1)
                        || m_icons[ICON_SOUND_NEXT].touch_area_update(-1)
                        || m_icons[ICON_SOUND_LABEL].touch_area_update(-1)) {
                        if (mode == PSOPT_LAST_SOUND_MODE)
                            mode = 0;
                        else
                            mode = (mode + 1) & 0xff;
                        m_icons[ICON_SOUND_NEXT].m_on = 0;
                        m_icons[ICON_SOUND_NEXT].press();
                        changed = 1;
                    } else if (m_icons[ICON_SOUND_PREV].touch_area_update(-1)) {
                        if (mode == 0)
                            mode = PSOPT_LAST_SOUND_MODE;
                        else
                            mode = (mode - 1) & 0xff;
                        m_icons[ICON_SOUND_PREV].m_on = 0;
                        m_icons[ICON_SOUND_PREV].press();
                        changed = 1;
                    }

                    if (changed != 0) {
                        set_sound_mode(mode);
                        m_icons[ICON_SOUND_MODE].m_variant = mode;
                        m_icons[ICON_SOUND_MODE].select();
                        sound_play_bank2_2_d(SND_MODE);
                    }
                }

                if (m_icons[ICON_LIGHT_ON].m_ready != 0 && m_icons[ICON_LIGHT_OFF].m_ready != 0) {
                    int dir = 0;

                    if (m_icons[ICON_LIGHT_ON].touch_area_update(-1)) {
                        dir = -1;
                    } else if (m_icons[ICON_LIGHT_OFF].touch_area_update(-1)) {
                        dir = 1;
                    } else if (m_icons[ICON_LIGHT_LABEL].touch_area_update(-1)) {
                        dir = (m_icons[ICON_LIGHT_ON].m_on != 0) ? 1 : -1;
                    }

                    if (dir < 0) {
                        if (m_icons[ICON_LIGHT_ON].m_on != 0) {
                            sound_play_bank2_2_d(SND_REJECT);
                        } else {
                            turn_backlight_on();
                            sound_play_bank2_2_d(SND_LIGHT);
                        }
                        m_icons[ICON_LIGHT_ON].select();
                        m_icons[ICON_LIGHT_OFF].m_on = 0;
                    } else if (dir > 0) {
                        if (m_icons[ICON_LIGHT_OFF].m_on != 0) {
                            sound_play_bank2_2_d(SND_REJECT);
                        } else {
                            turn_backlight_off();
                            sound_play_bank2_2_d(SND_LIGHT);
                        }
                        m_icons[ICON_LIGHT_ON].m_on = 0;
                        m_icons[ICON_LIGHT_OFF].select();
                    }
                }
            }
            break;

        case PANEL_CLOSING:
            if (dec_if_above0_byte(&m_close_timer) == 0)
                close_panel();
            break;
    }

    for (int i = 0; i < m_icon_count; i++)
        m_icons[i].behavior();

    return m_active;
}

int dMgPsOpt_c::draw_self()
{
    int i;

    if (m_active == PANEL_SHUT)
        return 0;

    for (i = 0; i < m_icon_count; i++) {
        m_icons[i].render();
    }

    return 1;
}

int dMgPsOpt_c::is_idle()
{
    int i;

    for (i = 0; i < m_icon_count; i++) {
        if (m_icons[i].m_press_timer != 0)
            return 0;
    }

    return 1;
}

void ps_opt_place_icon(dMgPsOpt_c::TouchIcon_c* icon, int style, int variant, short x, short y)
{
    int kind;
    int lang, lang2;

    icon->m_style = style;
    kind = (style < STYLE_BACK) ? 2 : 1;
    icon->m_variant = variant;

    if (style == STYLE_SOUND_LABEL) {
        lang = get_game_language();
        lang2 = get_game_language();
        icon->place_at(kind, x, y, s_ps_opt_icon_pos_a[lang].m_half_w, s_ps_opt_icon_pos_a[lang2].m_half_h);
    } else if (style == STYLE_LIGHT_LABEL) {
        lang = get_game_language();
        lang2 = get_game_language();
        icon->place_at(kind, x, y, s_ps_opt_icon_pos_b[lang].m_half_w, s_ps_opt_icon_pos_b[lang2].m_half_h);
    } else {
        icon->place_at(kind, x, y, s_ps_opt_style_pos[style].m_half_w, s_ps_opt_style_pos[style].m_half_h);
    }
}

void dMgPsOpt_c::TouchIcon_c::render()
{
    volatile s16 xy[2];
    void* sprites;
    u16* scr;
    u16 tile;
    int i;
    int w;
    int mask;
    int row;
    int col;
    int y;
    int h;
    int x;

    xy[0] = m_x;
    xy[1] = m_y;

    switch (m_style) {
        case STYLE_SOUND_PREV:
            if (m_on != 0)
                xy[0] = (xy[0] - PSOPT_PRESS_SHIFT);
            sprites = s_ps_opt_sound_prev_sprite;
            break;

        case STYLE_SOUND_NEXT:
            if (m_on != 0)
                xy[0] = (xy[0] + PSOPT_PRESS_SHIFT);
            sprites = s_ps_opt_sound_next_sprite;
            break;

        case STYLE_SOUND_MODE:
            scr = (u16*)((char*)G2S_GetBG1ScrPtr() + PSOPT_MODE_SCREEN_OFFSET);
            tile = ((m_variant << 6) + PSOPT_MODE_FIRST_TILE);
            for (i = 0; i < PSOPT_MODE_TILES; i++) {
                scr[0] = tile;
                scr[PSOPT_SCREEN_ROW] = (tile + PSOPT_TILE_ROW);
                scr++;
                tile++;
            }
        case STYLE_LIGHT:
        case STYLE_BACK:
            mask = (m_on != 0) ? 0 : PSOPT_DIM_PALETTE_BITS;
            w = m_half_w;
            scr = (u16*)G2S_GetBG1ScrPtr();
            x = m_x;
            h = m_half_h;
            x -= w;
            x >>= 3;
            scr += x;
            y = m_y;
            y -= h;
            scr += (y >> 3) << 5;
            for (row = 0; row < m_half_h >> 2; row++) {
                for (col = 0; col < w >> 2; col++) {
                    scr[col] = (mask | (scr[col] & PSOPT_TILE_MASK));
                    w = m_half_w;
                }
                scr += PSOPT_SCREEN_ROW_TILES;
            }
            return;

        default:
            return;
    }

    mg_draw_sprite_list_entry(sprites, xy[0], xy[1], 0);
}
