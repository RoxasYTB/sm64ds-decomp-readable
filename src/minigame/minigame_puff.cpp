#include "engine/math/unit_scales.h"
#define PUFF_COUNT 3
#define PUFF_MIN_X FX32_CONST(32)
#define PUFF_MAX_X FX32_CONST(224)
#define PUFF_FRAMES 90
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/render/sprite_attributes.h"

struct MinigamePuff {
    MinigamePuff();
    ~MinigamePuff();

    int x;
    int y;
    int m_vel_x;
    int m_vel_y;
    int m_spread;
    int m_scale;
    short m_active;
    short m_index;
    short m_angle;
    short m_timer;

    void draw_self();
    void refresh_frame();
    void clear();
};

extern "C" {
int get_game_language(void);
void hud_render_sprite(OamEntry* attr, int x, int y, int palette, int priority);
}

extern "C" OamEntry s_puff_german_sprite1[3];
extern "C" OamEntry s_puff_german_sprite2[3];
extern "C" OamEntry s_puff_italian_sprite1[3];
extern "C" OamEntry s_puff_french_sprite1[3];
extern "C" OamEntry s_puff_english_sprite0[3];
extern "C" OamEntry s_puff_french_sprite0[3];
extern "C" OamEntry s_puff_french_sprite2[3];
extern "C" OamEntry s_puff_spanish_sprite2[3];
extern "C" OamEntry s_puff_spanish_sprite1[3];
extern "C" OamEntry s_puff_english_sprite2[3];
extern "C" OamEntry s_puff_spanish_sprite0[3];
extern "C" OamEntry s_puff_german_sprite0[3];
extern "C" OamEntry s_puff_english_sprite1[3];
extern "C" OamEntry s_puff_italian_sprite0[3];
extern "C" OamEntry s_puff_italian_sprite2[3];
extern "C" OamEntry* s_puff_sprites_italian[3];
extern "C" OamEntry* s_puff_sprites_german[3];
extern "C" OamEntry* s_puff_sprites_english[3];
extern "C" OamEntry* s_puff_sprites_spanish[3];
extern "C" OamEntry* s_puff_sprites_french[3];

OamEntry** s_puff_sprites[5] = {
    s_puff_sprites_english, s_puff_sprites_spanish, s_puff_sprites_french,
    s_puff_sprites_german,  s_puff_sprites_italian,
};

int s_puff_next_index;
OamEntry** s_puff_x_table;
MinigamePuff s_puffs[PUFF_COUNT];

void puff_spawn(int x, int y)
{
    int i;
    int v;

    if (s_puff_next_index >= PUFF_COUNT) {
        return;
    }
    for (i = 0; i < PUFF_COUNT; i++) {
        if (s_puffs[i].m_active != 0) {
            continue;
        }
        s_puffs[i].m_index = s_puff_next_index;
        s_puffs[i].x = x << 12;
        v = s_puffs[i].x;
        if (v < PUFF_MIN_X) {
            v = PUFF_MIN_X;
        } else if (v > PUFF_MAX_X) {
            v = PUFF_MAX_X;
        }
        s_puffs[i].x = v;
        s_puffs[i].y = y << 12;
        s_puffs[i].m_vel_x = 0;
        s_puffs[i].m_vel_y = -FX32_CONST(0.25);
        s_puffs[i].m_active = 1;
        s_puffs[i].m_angle = 0;
        s_puffs[i].m_scale = FX32_CONST(1.0);
        s_puffs[i].m_spread = FX32_CONST(48);
        s_puffs[i].m_timer = PUFF_FRAMES;
        s_puff_next_index++;
        return;
    }
}

void MinigamePuff::clear()
{
    m_active = 0;
}

void MinigamePuff::refresh_frame()
{
    if (m_active == 0)
        return;
    m_angle += DEG(2.8125);
    m_spread = FX_MUL(m_spread, m_scale);
    m_vel_y -= FX32_CONST(0.015625);
    approach_linear(m_scale, FX32_CONST(0.5), FX32_CONST(0.00390625));
    if (approach_linear2(m_timer, 0, 1) != 0) {
        if (m_index != PUFF_COUNT - 1)
            m_active = 0;
    } else {
        x += m_vel_x;
        y += m_vel_y;
    }
}

void MinigamePuff::draw_self()
{
    OamEntry* sprite;
    int sine;
    int offset_x;
    int draw_x;
    if (m_active == 0)
        return;
    if (s_puff_x_table != 0) {
        sprite = s_puff_x_table[m_index];
    } else {
        int language = get_game_language();
        sprite = s_puff_sprites[language][m_index];
    }
    sine = FX_SinIdx((unsigned short)m_angle >> 4);
    offset_x = FX_MUL(m_spread, sine);
    draw_x = x + offset_x;
    hud_render_sprite(sprite, draw_x >> 12, y >> 12, -1, -1);
}

void puff_clear_all(int next_index, OamEntry** x_table)
{
    int i;
    for (i = 0; i < PUFF_COUNT; i++) {
        s_puffs[i].clear();
    }
    s_puff_next_index = next_index;
    s_puff_x_table = x_table;
}

void puff_update_all(void)
{
    int i;
    for (i = 0; i < PUFF_COUNT; i++) {
        s_puffs[i].refresh_frame();
    }
}

void puff_draw_all(void)
{
    int i;
    for (i = PUFF_COUNT - 1; i >= 0; i--) {
        s_puffs[i].draw_self();
    }
}

inline MinigamePuff::~MinigamePuff()
{ }

inline MinigamePuff::MinigamePuff()
{ }

OamEntry s_puff_german_sprite1[3] = {
    { 0x00f8, 0x4018, 0x001a, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_german_sprite2[3] = {
    { 0x00f8, 0x4018, 0x001c, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_italian_sprite1[3] = {
    { 0x00f8, 0x4018, 0x001a, 0x0000 },
    { 0x40f8, 0x81d8, 0x0040, 0x0000 },
    { 0x40f8, 0x81f8, 0x0044, 0xffff },
};
OamEntry s_puff_french_sprite1[3] = {
    { 0x00f8, 0x4018, 0x001a, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_english_sprite0[3] = {
    { 0x00f8, 0x4018, 0x0018, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_french_sprite0[3] = {
    { 0x00f8, 0x4018, 0x0018, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_french_sprite2[3] = {
    { 0x00f8, 0x4018, 0x001c, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_spanish_sprite2[3] = {
    { 0x00f8, 0x41d8, 0x001c, 0x0000 },
    { 0x40f8, 0x81e8, 0x0040, 0x0000 },
    { 0x40f8, 0x8008, 0x0044, 0xffff },
};
OamEntry s_puff_spanish_sprite1[3] = {
    { 0x00f8, 0x41d8, 0x001a, 0x0000 },
    { 0x40f8, 0x81e8, 0x0040, 0x0000 },
    { 0x40f8, 0x8008, 0x0044, 0xffff },
};
OamEntry s_puff_english_sprite2[3] = {
    { 0x00f8, 0x4018, 0x001c, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_spanish_sprite0[3] = {
    { 0x00f8, 0x41d8, 0x0018, 0x0000 },
    { 0x40f8, 0x81e8, 0x0000, 0x0000 },
    { 0x40f8, 0x8008, 0x0004, 0xffff },
};
OamEntry s_puff_german_sprite0[3] = {
    { 0x00f8, 0x4018, 0x0018, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_english_sprite1[3] = {
    { 0x00f8, 0x4018, 0x001a, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_italian_sprite0[3] = {
    { 0x00f8, 0x4018, 0x0018, 0x0000 },
    { 0x40f8, 0x81d8, 0x0000, 0x0000 },
    { 0x40f8, 0x81f8, 0x0004, 0xffff },
};
OamEntry s_puff_italian_sprite2[3] = {
    { 0x00f8, 0x4018, 0x001c, 0x0000 },
    { 0x40f8, 0x81d8, 0x0040, 0x0000 },
    { 0x40f8, 0x81f8, 0x0044, 0xffff },
};

OamEntry* s_puff_sprites_italian[3] = {
    s_puff_italian_sprite0,
    s_puff_italian_sprite1,
    s_puff_italian_sprite2,
};
OamEntry* s_puff_sprites_german[3] = {
    s_puff_german_sprite0,
    s_puff_german_sprite1,
    s_puff_german_sprite2,
};
OamEntry* s_puff_sprites_english[3] = {
    s_puff_english_sprite0,
    s_puff_english_sprite1,
    s_puff_english_sprite2,
};
OamEntry* s_puff_sprites_spanish[3] = {
    s_puff_spanish_sprite0,
    s_puff_spanish_sprite1,
    s_puff_spanish_sprite2,
};
OamEntry* s_puff_sprites_french[3] = {
    s_puff_french_sprite0,
    s_puff_french_sprite1,
    s_puff_french_sprite2,
};

short s_trmp_goal_row[2];
