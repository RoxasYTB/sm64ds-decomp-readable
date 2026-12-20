#include "menu/hud/minimap.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "game/player/player_actor.h"
#include "game/actor/game_actor.h"
#include "game/camera/camera.h"
#include "engine/display/fader_brightness.h"
#include "engine/save/save_file.h"
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/hw/io_registers.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "game/stage/area_ids.h"

#pragma defer_codegen off

struct Event {
    static int get_bit(unsigned int bit);
};

#define ICON_X_VISIBLE(x) ((u16)((x) + 0x10) < 0x120)
#define ICON_Y_VISIBLE(y) ((u16)((y) + 0x10) < 0xe0)

extern "C" {
extern signed char g_current_sublevel;
extern u8 g_current_star_id;
}

extern "C" int sublevel_to_level(int i);
int is_star_collected(int level, int star);
extern "C" {
extern u8 g_level_clear_screen_active;
extern u8 g_game_paused;
extern u8 g_vs_exit_screen_active;
extern u8 g_local_player_id;
extern u8 g_level_clear_step;
extern u8 g_game_mode;
extern daPly_c* g_players[];
extern s8 g_current_minimap_id;
extern u8 g_star_marker_types[];
extern int g_frame_step;

extern u8 g_show_red_coin_markers;

extern u8 g_map_cap_icon_shown[];
extern u8 g_map_cap_icon_characters[];
extern u8 g_msg_box_open;
extern s32 g_global_timer;
extern dFdBrightness_c* g_scene_fader;
extern dCamera_c* g_camera;
extern u32 g_next_actor_update_mask;
extern u8 g_camera_press_state[];
extern s8 g_next_sublevel;
extern u8 g_game_over_screen_active;
extern u8 g_vs_exiting_course;
extern PadInputState g_controller_inputs[];
extern u8 g_sub_screen_layers;
extern u8 g_map_intro_rotating;
extern u8 g_map_intro_zooming;
extern dActor_c* g_star_markers[12];
extern int g_map_cap_icon_owners[];
extern dActor_c* g_spike_bombs[];
extern dActor_c* g_castle_key_rabbit;
extern void set_sub_bg2_offset(s32 a, s32 b);
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

extern s32 get_minimap_id(dActor_c* actor, s32 arg);
extern s32 get_minimap_scale(s32 idx);
struct MinimapDesc;
extern void update_minimap(MinimapDesc* a, u32 b, u32 c, u32 d, u32 e);
FxVec3* vec3_div_scalar_in_place(FxVec3* v, int s);

static FxVec3 s_map_screen_center(0x80000, 0, 0x60000);

#define DMAP_SMALL_BOX_LEFT   96
#define DMAP_SMALL_BOX_RIGHT  160
#define DMAP_SMALL_BOX_TOP    64
#define DMAP_SMALL_BOX_BOTTOM 128
#define DMAP_BOX_LEFT         36
#define DMAP_BOX_RIGHT        220
#define DMAP_BOX_TOP          36
#define DMAP_BOX_BOTTOM       156
#define DMAP_ICON_PRIORITY    2
#define DMAP_ZOOM_STEP        0x1c
#define DMAP_INTRO_ZOOM_STEP  9
#define DMAP_MSGBOX_INV_SCALE 0xbb8
#define DMAP_TOUCH_CIRCLE_FRAMES 30
#define DMAP_STARS_SHOWN      12
#define DMAP_CAP_ICONS        9
#define DMAP_SPIKE_BOMBS      8
#define DMAP_PLAYERS          4
#define DMAP_STAR_MARKER_RED_COIN 4
#define DMAP_STAR_ANIM_FRAMES 12
#define DMAP_LEVEL_CLEAR_STEP_MENU 3
#define DMAP_EVENT_WATER_GONE 0xe
#define DMAP_BG3CNT_KEEP      0x43
#define DMAP_BG3CNT_CHAR_BASE 0x10
#define DMAP_BG3CNT_EXT_PLTT  0x4000
#define DMAP_MAP_SCREEN_BASE_BLOCKS 0x1f

#define DMAP_BATTAN_KING_BACK 0x734
#define DMAP_BATTAN_KING_TILE 0x39c
#define DMAP_BATTAN_KING_ROWS 4
#define DMAP_KAIZOKU_IRIE_BACK 0x6ea
#define DMAP_KAIZOKU_IRIE_TILE 0x35c
#define DMAP_KAIZOKU_IRIE_ROWS 6
#define DMAP_WATER_LAND_BACK 0x748
#define DMAP_WATER_LAND_TILE 0x35d
#define DMAP_WATER_LAND_ROWS 6
#define DMAP_MAIN_CASTLE_BACK 0x73a
#define DMAP_MAIN_CASTLE_TILE 0x396
#define DMAP_MAIN_CASTLE_ROWS 4
#define DMAP_CASTLE_B1_BACK 0x1ca4
#define DMAP_CASTLE_B1_TILE 0x38e
#define DMAP_CASTLE_B1_ROWS 4
#define DMAP_DESERT_LAND_BACK 0x736
#define DMAP_DESERT_LAND_TILE 0x3de
#define DMAP_DESERT_LAND_ROWS 2
#define DMAP_TIBI_DEKA_D_BACK 0x752
#define DMAP_TIBI_DEKA_D_TILE 0x3be
#define DMAP_TIBI_DEKA_D_ROWS 3
#define DMAP_TIBI_DEKA_T_BACK 0x712
#define DMAP_TIBI_DEKA_T_TILE 0x3fe
#define DMAP_PATCH_ROW_ENTRIES   0x10
#define DMAP_B1_PATCH_ROW_ENTRIES 0x20
#define DMAP_TILE_SHEET_ROW      0x20
#define DMAP_MIN_STAR_ID         2
#define DMAP_THI_ROOM_MINIMAP_ID 2
#define DMAP_THI_FAR_ANCHOR_X (-FX32_CONST(4560))
#define DMAP_THI_FAR_ANCHOR_Z (-FX32_CONST(2716))
#define DMAP_THI_NEAR_ANCHOR_Z (-FX32_CONST(2239))
#define DMAP_THI_FAR_DEPTH_DIV   (-FX32_CONST(2.8984375))
#define DMAP_THI_FAR_Z_SCALE FX32_CONST(0.125)
#define DMAP_THI_NEAR_X_SCALE FX32_CONST(0.25)
#define DMAP_THI_NEAR_Z_SCALE FX32_CONST(0.875)
#define DMAP_BG_PLTT_BYTES       0x200
#define DMAP_BG_EXT_PLTT_SLOT3   0x6000
#define DMAP_BACKDROP_COLOR_BYTES 2
#define DMAP_SCREEN_BLOCK_SIDE   32
#define DMAP_BIG_MAP_WIDTH       256
#define DMAP_SMALL_MAP_WIDTH     128
#define DMAP_SCALE_DIVISOR       10
#define DMAP_ARROW_ANGLE(yaw) (((yaw) ^ 0xffff) + 0x8001)
#define DMAP_ARROW_NONE          0
#define DMAP_ARROW_FIXED_MAP     1
#define DMAP_ARROW_ROTATING_MAP  2
#define DMAP_ICONS_PER_CHARACTER 4
#define DMAP_ICON_NO_CAP         3
#define DMAP_FLICKER_SPAN        10
#define DMAP_STAR_MARKER_NO_BLINK 3
#define DMAP_STAR_KEY_BLINK_FRAMES 5
#define DMAP_STAR_KEY_LIT_FRAMES 2
#define DMAP_MSGBOX_BLINK_BIT    8
#define DMAP_CIRCLE_CENTER_X     256
#define DMAP_CIRCLE_CENTER_Y     128
#define DMAP_CIRCLE_BLEND_EV1    4
#define DMAP_PLANEMASK_BACKDROP  0x20
#define DMAP_BG3_PRIORITY        2
#define DMAP_CIRCLE_BLEND_EV2    0xd

dMap_c::~dMap_c()
{ }

void dMap_c::fix_thi_painting_room_pos(FxVec3& v_)
{
    struct FxVec3* v = &v_;
    struct FxVec3 p0, p1, far_offset, near_offset;

    p0.x = DMAP_THI_FAR_ANCHOR_X;
    p0.y = 0;
    p0.z = DMAP_THI_FAR_ANCHOR_Z;
    p1.x = -FX32_CONST(5184);
    p1.y = 0;
    p1.z = DMAP_THI_NEAR_ANCHOR_Z;

    if (sublevel_to_level(g_current_sublevel) != COURSE_CASTLE)
        return;
    if (g_current_sublevel != SUBLEVEL_CASTLE_2F)
        return;
    if (g_current_minimap_id != DMAP_THI_ROOM_MINIMAP_ID)
        return;

    if (v->z <= p0.z) {
        int factor;
        vec3_sub(&far_offset, v, &p0);
        factor = FX32_CONST(0.75) - (FX_Div(far_offset.z, DMAP_THI_FAR_DEPTH_DIV) >> 12);
        v->x = p0.x + FX_MUL(far_offset.x, factor);
        v->z = p0.z + FX_MUL(far_offset.z, DMAP_THI_FAR_Z_SCALE);
    } else {
        if (v->x > p1.x)
            return;
        vec3_sub(&near_offset, v, &p1);
        v->x = p1.x + FX_MUL(near_offset.x, DMAP_THI_NEAR_X_SCALE);
        v->z = p1.z + FX_MUL(near_offset.z, DMAP_THI_NEAR_Z_SCALE);
    }
}

#define DMAP_TILE_STORE(p, tile, k) (p)[k] = (tile) + (k);
#define DMAP_ROW_2(p, tile) DMAP_TILE_STORE(p, tile, 0) DMAP_TILE_STORE(p, tile, 1)
#define DMAP_ROW_3(p, tile) DMAP_ROW_2(p, tile) DMAP_TILE_STORE(p, tile, 2)
#define DMAP_ROW_4(p, tile) DMAP_ROW_3(p, tile) DMAP_TILE_STORE(p, tile, 3)
#define DMAP_ROW_5(p, tile) DMAP_ROW_4(p, tile) DMAP_TILE_STORE(p, tile, 4)
#define DMAP_ROW_6(p, tile) DMAP_ROW_5(p, tile) DMAP_TILE_STORE(p, tile, 5)
#define DMAP_ROW_7(p, tile) DMAP_ROW_6(p, tile) DMAP_TILE_STORE(p, tile, 6)
#define DMAP_ROW_8(p, tile) DMAP_ROW_7(p, tile) DMAP_TILE_STORE(p, tile, 7)
#define DMAP_ROW_9(p, tile) DMAP_ROW_8(p, tile) DMAP_TILE_STORE(p, tile, 8)
#define DMAP_ROW_10(p, tile) DMAP_ROW_9(p, tile) DMAP_TILE_STORE(p, tile, 9)
#define DMAP_ROW_11(p, tile) DMAP_ROW_10(p, tile) DMAP_TILE_STORE(p, tile, 10)
#define DMAP_ROW_12(p, tile) DMAP_ROW_11(p, tile) DMAP_TILE_STORE(p, tile, 11)
#define DMAP_ROW_13(p, tile) DMAP_ROW_12(p, tile) DMAP_TILE_STORE(p, tile, 12)
#define DMAP_ROW_14(p, tile) DMAP_ROW_13(p, tile) DMAP_TILE_STORE(p, tile, 13)
#define DMAP_ROW_15(p, tile) DMAP_ROW_14(p, tile) DMAP_TILE_STORE(p, tile, 14)
#define DMAP_ROW_16(p, tile) DMAP_ROW_15(p, tile) DMAP_TILE_STORE(p, tile, 15)
#define DMAP_ROW_17(p, tile) DMAP_ROW_16(p, tile) DMAP_TILE_STORE(p, tile, 16)
#define DMAP_ROW_18(p, tile) DMAP_ROW_17(p, tile) DMAP_TILE_STORE(p, tile, 17)

void dMap_c::update_level_specific()
{
    int sublevel = g_current_sublevel;
    switch (sublevel) {
        case SUBLEVEL_BATTAN_KING_MAP: {
            u16* p;
            u16 tile;
            int i;
            if (!is_star_collected(sublevel_to_level(sublevel), 1))
                return;
            if (g_current_star_id < DMAP_MIN_STAR_ID)
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_BATTAN_KING_BACK);
            tile = DMAP_BATTAN_KING_TILE;
            for (i = 0; i < DMAP_BATTAN_KING_ROWS; i++) {
                DMAP_ROW_4(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_KAIZOKU_IRIE: {
            u16 tile;
            int i;
            u16* p;
            if (!is_star_collected(sublevel_to_level(sublevel), 1))
                return;
            if (g_current_star_id < DMAP_MIN_STAR_ID)
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_KAIZOKU_IRIE_BACK);
            tile = DMAP_KAIZOKU_IRIE_TILE;
            for (i = 0; i < DMAP_KAIZOKU_IRIE_ROWS; i++) {
                DMAP_ROW_4(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_WATER_LAND: {
            u16 tile;
            int i;
            u16* p;
            if (!(g_save_block.file.file_flags & 0x204))
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_WATER_LAND_BACK);
            tile = DMAP_WATER_LAND_TILE;
            for (i = 0; i < DMAP_WATER_LAND_ROWS; i++) {
                DMAP_ROW_3(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_MAIN_CASTLE: {
            u16 tile;
            int i;
            u16* p;
            if (!(g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED))
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_MAIN_CASTLE_BACK);
            tile = DMAP_MAIN_CASTLE_TILE;
            for (i = 0; i < DMAP_MAIN_CASTLE_ROWS; i++) {
                DMAP_ROW_10(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_CASTLE_B1: {
            u16 tile;
            int i;
            u16* p;
            if (!(g_save_block.file.event_flags & FILE_EVENT_BASEMENT_WATER_DRAINED))
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_CASTLE_B1_BACK);
            tile = DMAP_CASTLE_B1_TILE;
            for (i = 0; i < DMAP_CASTLE_B1_ROWS; i++) {
                DMAP_ROW_18(p, tile);
                p += DMAP_B1_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_DESERT_LAND: {
            u16 tile;
            int i;
            u16* p;
            if (!Event::get_bit(DMAP_EVENT_WATER_GONE))
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_DESERT_LAND_BACK);
            tile = DMAP_DESERT_LAND_TILE;
            for (i = 0; i < DMAP_DESERT_LAND_ROWS; i++) {
                DMAP_ROW_2(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_TIBI_DEKA_D: {
            u16 tile;
            int i;
            u16* p;
            if (!Event::get_bit(DMAP_EVENT_WATER_GONE))
                return;
            p = (u16*)((char*)G2S_GetBG3CharPtr() - DMAP_TIBI_DEKA_D_BACK);
            tile = DMAP_TIBI_DEKA_D_TILE;
            for (i = 0; i < DMAP_TIBI_DEKA_D_ROWS; i++) {
                DMAP_ROW_2(p, tile);
                p += DMAP_PATCH_ROW_ENTRIES;
                tile += DMAP_TILE_SHEET_ROW;
            }
            break;
        }
        case SUBLEVEL_TIBI_DEKA_T: {
            u16* p;
            if (!Event::get_bit(DMAP_EVENT_WATER_GONE))
                return;
            p = (u16*)((int)G2S_GetBG3CharPtr() - DMAP_TIBI_DEKA_T_BACK);
            DMAP_ROW_2(p, DMAP_TIBI_DEKA_T_TILE);
            break;
        }
    }
}

s32 dMap_c::cleanup_resources()
{
    return 1;
}

void dMap_c::on_pending_destroy()
{ }

static inline int IsVsMode(void)
{
    return g_game_mode == 1;
}

int dMap_c::render()
{
    u8 level_clear_active = g_level_clear_screen_active;
    u8 paused = g_game_paused;
    u8 vs_exit_active = g_vs_exit_screen_active;
    int i;
    int j;
    u8 idx = g_local_player_id;

    if ((u8)(vs_exit_active | (paused | level_clear_active)) == 0
        || !(g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)
        || (level_clear_active != 0 && g_level_clear_step < DMAP_LEVEL_CLEAR_STEP_MENU)) {
        daPly_c* player = g_players[idx];
        if (IsVsMode()) {
            g_oam::render_sub(
                    g_oam::g_mm_vs_player_icons[player->create_param + idx * 4],
                    this->m_player_icon_x[idx],
                    this->m_player_icon_y[idx],
                    -1,
                    DMAP_ICON_PRIORITY
            );
            {
                u16 ang = this->m_angle + (DMAP_ARROW_ANGLE(player->m_angle.y));
                s16 cs = FX_CosIdx((u16)(s16)ang >> 4);
                this->m_arrow_matrix_a = (s16)FX_MUL(cs, this->m_arrow_scale);
                s16 sn = FX_SinIdx((u16)(s16)ang >> 4);
                this->m_arrow_matrix_b = (s16)FX_MUL(sn, this->m_arrow_scale);
                this->m_arrow_matrix_c = -this->m_arrow_matrix_b;
                this->m_arrow_matrix_d = this->m_arrow_matrix_a;
                g_oam::render(
                        1,
                        &g_oam::g_mm_arrow,
                        this->m_player_icon_x[idx],
                        this->m_player_icon_y[idx],
                        -1,
                        DMAP_ICON_PRIORITY,
                        this->m_arrow_scale,
                        ang
                );
            }
            {
                for (i = 0, j = 0; i < DMAP_PLAYERS; i++, j += DMAP_PLAYERS) {
                    if (i != idx) {
                        int y = this->m_player_icon_y[i];
                        if (ICON_Y_VISIBLE(y)) {
                            int x = this->m_player_icon_x[i];
                            if (ICON_X_VISIBLE(x)) {
                                if (g_current_minimap_id == this->m_player_map_i_ds[i]) {
                                    g_oam::render_sub(
                                            g_oam::g_mm_vs_player_icons_s[j + g_players[i]->create_param],
                                            x,
                                            y,
                                            -1,
                                            DMAP_ICON_PRIORITY
                                    );
                                }
                            }
                        }
                    }
                }
            }
        } else {
            u16 flicker_timer = player->m_teleport_timer;

            if (flicker_timer == 0 || ((flicker_timer / DMAP_FLICKER_SPAN) & 1) == 0) {
                if (this->m_in_intro_cutscene == 0) {
                    int icon;
                    if (player->has_no_cap() != 0)
                        icon = player->m_character * DMAP_ICONS_PER_CHARACTER + DMAP_ICON_NO_CAP;
                    else
                        icon = player->create_param + player->m_character * DMAP_ICONS_PER_CHARACTER;
                    g_oam::render_sub(
                            g_oam::g_mm_player_icons[icon],
                            this->m_player_icon_x[idx],
                            this->m_player_icon_y[idx],
                            -1,
                            DMAP_ICON_PRIORITY
                    );
                }
                if (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) {
                    u8 s = this->m_arrow_type;
                    if (s != 0) {
                        u16 ang;
                        if (s == DMAP_ARROW_FIXED_MAP)
                            ang = DMAP_ARROW_ANGLE(player->m_angle.y);
                        else
                            ang = this->m_angle + (DMAP_ARROW_ANGLE(player->m_angle.y));
                        {
                            s16 cs = FX_CosIdx((u16)(s16)ang >> 4);
                            this->m_arrow_matrix_a = (s16)FX_MUL(cs, this->m_arrow_scale);
                            s16 sn = FX_SinIdx((u16)(s16)ang >> 4);
                            this->m_arrow_matrix_b = (s16)FX_MUL(sn, this->m_arrow_scale);
                            this->m_arrow_matrix_c = -this->m_arrow_matrix_b;
                            this->m_arrow_matrix_d = this->m_arrow_matrix_a;
                            g_oam::render(
                                    1,
                                    &g_oam::g_mm_arrow,
                                    this->m_player_icon_x[idx],
                                    this->m_player_icon_y[idx],
                                    -1,
                                    DMAP_ICON_PRIORITY,
                                    this->m_arrow_scale,
                                    ang
                            );
                        }
                    }
                }
            }
        }

        {
            u8* p = g_star_marker_types;
            for (i = 0; i < DMAP_STARS_SHOWN; p++, i++) {
                s8 lvl = this->m_star_map_i_ds[i];
                if (lvl >= 0) {
                    if (*p != DMAP_STAR_MARKER_RED_COIN) {
                        if (g_current_minimap_id == lvl) {
                            this->m_star_icon_anim_frame[i] += g_frame_step;
                            if (this->m_star_icon_anim_frame[i] >= DMAP_STAR_ANIM_FRAMES)
                                this->m_star_icon_anim_frame[i] = 0;
                            {
                                int flag = 0;
                                u8 k = *p;
                                if (k != DMAP_STAR_MARKER_NO_BLINK) {
                                    if (this->m_star_icon_anim_frame[i] % DMAP_STAR_ANIM_FRAMES > 4)
                                        flag = 1;
                                }
                                int icon = flag + k * 2;
                                {
                                    int y = this->m_star_icon_y[i];
                                    if (ICON_Y_VISIBLE(y)) {
                                        int x = this->m_star_icon_x[i];
                                        if (ICON_X_VISIBLE(x)) {
                                            g_oam::render_sub(
                                                    g_oam::g_mm_star_markers[icon],
                                                    x,
                                                    y,
                                                    -1,
                                                    DMAP_ICON_PRIORITY
                                            );
                                        }
                                    }
                                }
                            }
                        } else {
                            this->m_star_icon_anim_frame[i] = 0;
                        }
                    } else {
                        if (g_show_red_coin_markers != 0) {
                            g_oam::render(
                                    true,
                                    &g_oam::g_mm_red_coin,
                                    this->m_star_icon_x[i],
                                    this->m_star_icon_y[i],
                                    -1,
                                    DMAP_ICON_PRIORITY,
                                    0
                            );
                        }
                    }
                } else {
                    this->m_star_icon_anim_frame[i] = 0;
                }
            }
        }

        {
            u8* shown = g_map_cap_icon_shown;
            u8* character = g_map_cap_icon_characters;
            OamEntry** tbl = IsVsMode() ? g_oam::g_mm_vs_cap_icons : g_oam::g_mm_cap_icons;
            for (i = 0; i < DMAP_CAP_ICONS; i++, shown++, character++) {
                if (*shown != 0) {
                    if (g_current_minimap_id == this->m_cap_map_i_ds[i]) {
                        int y = this->m_cap_icon_y[i];
                        if (ICON_Y_VISIBLE(y)) {
                            int x = this->m_cap_icon_x[i];
                            if (ICON_X_VISIBLE(x)) {
                                g_oam::render(true, tbl[*character], x, y, -1, DMAP_ICON_PRIORITY, 0);
                            }
                        }
                    }
                }
            }
        }

        if (!(g_save_block.file.file_flags & FILE_FLAG_RABBIT_7_KEY_TAKEN)
            && (g_save_block.file.event_flags & FILE_EVENT_LAKITU_TALK_DONE)) {
            this->m_star_key_blink_timer += 1;
            if (this->m_star_key_blink_timer >= DMAP_STAR_KEY_BLINK_FRAMES)
                this->m_star_key_blink_timer = 0;
            if (this->m_star_key_map_id >= 0) {
                if (g_msg_box_open == 0 || !(g_global_timer & DMAP_MSGBOX_BLINK_BIT)) {
                    int sel = this->m_star_key_blink_timer < DMAP_STAR_KEY_LIT_FRAMES;
                    g_oam::render(
                            true,
                            g_oam::g_mm_star_keys[sel],
                            this->m_star_key_icon_x,
                            this->m_star_key_icon_y,
                            -1,
                            DMAP_ICON_PRIORITY,
                            0
                    );
                }
            }
        }

        for (i = 0; i < DMAP_SPIKE_BOMBS; i++) {
            if (g_current_minimap_id == this->m_spike_bomb_map_i_ds[i]) {
                int y = this->m_spike_bomb_icon_y[i];
                if (ICON_Y_VISIBLE(y)) {
                    int x = this->m_spike_bomb_icon_x[i];
                    if (ICON_X_VISIBLE(x)) {
                        g_oam::render(true, &g_oam::g_mm_spike_bomb, x, y, -1, DMAP_ICON_PRIORITY, 0);
                    }
                }
            }
        }
    }

    return 1;
}

s32 dMap_c::behavior()
{
    dActor_c* focus;
    FxVec3 mini_pos, focus_pos, clamped_world, player_pos, scroll_delta;
    FxVec3* focus_pos_src;
    daPly_c* player;
    dCamera_c* cam;
    u32 flags_or;
    s32 i;

    cam = g_camera;
    player = g_players[g_local_player_id];
    focus = 0;

    if (g_scene_fader->is_at_start() != 0 && !(g_next_actor_update_mask & ACTOR_UPDATE_MASK_STAGE_ENDING)
        && g_transition_fader == 0 && g_camera_press_state[g_local_player_id] == 0
        && player->get_camera_zoom_state() != 1) {
        u8 touching;

        if (this->m_touch_circle_timer != 0) {
            this->m_touch_circle_timer -= g_frame_step;
        }

        flags_or = g_game_paused | g_level_clear_screen_active | g_vs_exit_screen_active;
        if (!(u8)flags_or && g_next_sublevel < 0 && g_game_over_screen_active == 0 && g_vs_exiting_course == 0
            && g_msg_box_open == 0
            && ((touching = g_controller_inputs[g_active_player_slot].touching) != 0
                || this->m_touch_circle_timer != 0)) {
            g_sub_screen_layers |= DISPLAY_LAYER_BG2;
            if (touching != 0) {
                this->m_touch_circle_timer = DMAP_TOUCH_CIRCLE_FRAMES;
                set_sub_bg2_offset(
                        DMAP_CIRCLE_CENTER_X - g_controller_inputs[g_active_player_slot].tx,
                        DMAP_CIRCLE_CENTER_Y - g_controller_inputs[g_active_player_slot].ty
                );
            }
            G2S_SetBlendAlpha(
                    GX_PLANEMASK_BG2,
                    GX_PLANEMASK_BG3 | DMAP_PLANEMASK_BACKDROP,
                    DMAP_CIRCLE_BLEND_EV1,
                    DMAP_CIRCLE_BLEND_EV2
            );
            if (g_controller_inputs[g_active_player_slot].mode != CONTROLLER_MODE_DUAL_HAND)
                G2S_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_512x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0x9800,
                        GX_BG_CHARBASE_0x00000
                );
            else
                G2S_SetBG2ControlText(
                        GX_BG_SCRSIZE_TEXT_512x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE_0xa800,
                        GX_BG_CHARBASE_0x00000
                );
        } else {
            if (IsVsMode() || (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE)) {
                g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;
                if (!(u8)flags_or) {
                    GXS_SetVisiblePlane(g_sub_screen_layers);
                    G2S_BlendNone();
                }
                this->m_touch_circle_timer = 0;
            }
        }
    } else {
        if ((g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) || g_transition_fader != 0)
            g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;
    }

    if (cam != 0) {
        if ((sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
             && g_current_sublevel != SUBLEVEL_MAIN_CASTLE && g_current_sublevel != SUBLEVEL_VS_MAIN
             && g_current_sublevel != SUBLEVEL_MAIN_GARDEN)
            || sublevel_to_level(g_current_sublevel) == COURSE_TERESA_HOUSE
            || (sublevel_to_level(g_current_sublevel) == COURSE_EX_LUIGI
                && g_current_sublevel == SUBLEVEL_EX_L_MAP)
            || (is_game_mode(0) && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
                && this->m_in_intro_cutscene == 0)) {
            this->m_angle = 0;
        } else if (this->m_in_intro_cutscene != 0) {
            if (g_map_intro_rotating != 0) {
                this->m_angle += DEG(0.3515625);
                if ((u16)this->m_angle >= DEG(180))
                    g_map_intro_rotating = 0;
            }
        } else if (g_msg_box_open == 0
                   && !(cam->m_flags & (CAMERA_FLAG_TALK_RESTORE | CAMERA_FLAG_TALK_SAVED))
                   && !(cam->m_flags & CAMERA_FLAG_SCRIPT_HOLD)) {
            this->m_angle = (cam->m_angle_y & 0xffe0);
        }
        focus = cam->m_target_player;
    }

    if (focus != 0) {
        if (this->m_in_intro_cutscene != 0) {
            if (g_map_intro_zooming != 0) {
                this->m_inv_scale -= DMAP_INTRO_ZOOM_STEP;
                if (this->m_target_inv_scale > this->m_inv_scale) {
                    this->m_inv_scale = this->m_target_inv_scale;
                    g_map_intro_zooming = 0;
                    g_map_intro_rotating = 1;
                }
            }
        } else if (g_msg_box_open != 0) {
            if (this->m_inv_scale < DMAP_MSGBOX_INV_SCALE)
                this->m_inv_scale += DMAP_ZOOM_STEP;
        } else if (this->m_target_inv_scale > this->m_inv_scale) {
            this->m_inv_scale += DMAP_ZOOM_STEP;
            if (this->m_target_inv_scale < this->m_inv_scale)
                this->m_inv_scale = this->m_target_inv_scale;
        } else if (this->m_target_inv_scale < this->m_inv_scale) {
            this->m_inv_scale -= DMAP_ZOOM_STEP;
            if (this->m_target_inv_scale > this->m_inv_scale)
                this->m_inv_scale = this->m_target_inv_scale;
        }

        this->m_current_scale = FX_Div(this->m_scale, this->m_inv_scale);
        {
            fx32 cs = FX_CosIdx((u16)this->m_angle >> 4);
            this->m_bg_matrix_a = FX_MUL(cs, this->m_inv_scale);
        }
        {
            fx32 sn = FX_SinIdx((u16)this->m_angle >> 4);
            this->m_bg_matrix_b = FX_MUL(sn, this->m_inv_scale);
        }
        this->m_bg_matrix_c = -this->m_bg_matrix_b;
        this->m_bg_matrix_d = this->m_bg_matrix_a;
        this->m_map_center_world = this->m_map_origin;
        this->m_map_center_x = this->m_map_center_offset
                + ((FX_MUL(this->m_map_center_world.x, this->m_scale) + FX32_CONST(0.5)) >> 12);
        this->m_map_center_y = this->m_map_center_offset
                + ((FX_MUL(this->m_map_center_world.z, this->m_scale) + FX32_CONST(0.5)) >> 12);

        focus_pos_src = &focus->m_pos;
        focus_pos = *focus_pos_src;
        fix_thi_painting_room_pos(focus_pos);
        get_pos_on_minimap(
                &focus_pos, &this->m_map_center_world, this->m_current_scale, this->m_angle, &mini_pos
        );
        {
            s32 p = g_local_player_id;
            this->m_player_icon_x[p] = (mini_pos.x + FX32_CONST(0.5)) >> 12;
            this->m_player_icon_y[p] = (mini_pos.z + FX32_CONST(0.5)) >> 12;

            if ((sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
                 && (g_current_sublevel != SUBLEVEL_MAIN_CASTLE
                     || (g_current_sublevel != SUBLEVEL_VS_MAIN && g_current_sublevel != SUBLEVEL_MAIN_GARDEN)
                 ))
                || (sublevel_to_level(g_current_sublevel) == COURSE_EX_LUIGI
                    && g_current_sublevel == SUBLEVEL_EX_L_MAP)) {
                if (this->m_player_icon_x[p] < DMAP_SMALL_BOX_LEFT) {
                    mini_pos.x = FX32_CONST(DMAP_SMALL_BOX_LEFT);
                } else if (this->m_player_icon_x[p] > DMAP_SMALL_BOX_RIGHT) {
                    mini_pos.x = FX32_CONST(DMAP_SMALL_BOX_RIGHT);
                }
                if (this->m_player_icon_y[p] < DMAP_SMALL_BOX_TOP) {
                    mini_pos.z = FX32_CONST(DMAP_SMALL_BOX_TOP);
                } else if (this->m_player_icon_y[p] > DMAP_SMALL_BOX_BOTTOM) {
                    mini_pos.z = FX32_CONST(DMAP_SMALL_BOX_BOTTOM);
                }
            } else {
                if (this->m_player_icon_x[p] < DMAP_BOX_LEFT) {
                    mini_pos.x = FX32_CONST(DMAP_BOX_LEFT);
                } else if (this->m_player_icon_x[p] > DMAP_BOX_RIGHT) {
                    mini_pos.x = FX32_CONST(DMAP_BOX_RIGHT);
                }
                if (this->m_player_icon_y[p] < DMAP_BOX_TOP) {
                    mini_pos.z = FX32_CONST(DMAP_BOX_TOP);
                } else if (this->m_player_icon_y[p] > DMAP_BOX_BOTTOM) {
                    mini_pos.z = FX32_CONST(DMAP_BOX_BOTTOM);
                }
            }
        }

        get_pos_from_minimap_pos(
                mini_pos, this->m_map_center_world, this->m_current_scale, this->m_angle, clamped_world
        );
        vec3_sub(&scroll_delta, &focus_pos, &clamped_world);
        VEC_Add(&this->m_map_center_world, &scroll_delta, &this->m_map_center_world);
        this->m_map_center_x = this->m_map_center_offset
                + ((FX_MUL(this->m_map_center_world.x, this->m_scale) + FX32_CONST(0.5)) >> 12);
        this->m_map_center_y = this->m_map_center_offset
                + ((FX_MUL(this->m_map_center_world.z, this->m_scale) + FX32_CONST(0.5)) >> 12);

        for (i = 0; i < DMAP_PLAYERS; i++) {
            daPly_c* o = g_players[i];
            if (o != 0) {
                player_pos = *(FxVec3*)((int)&o->m_pos);
                fix_thi_painting_room_pos(player_pos);
                get_pos_on_minimap(
                        &player_pos,
                        &this->m_map_center_world,
                        this->m_current_scale,
                        this->m_angle,
                        &mini_pos
                );
                this->m_player_icon_x[i] = (mini_pos.x + FX32_CONST(0.5)) >> 12;
                this->m_player_icon_y[i] = (mini_pos.z + FX32_CONST(0.5)) >> 12;
                if (i != g_local_player_id)
                    this->m_player_map_i_ds[i] = get_minimap_id(o, -1);
                else
                    this->m_player_map_i_ds[i] = get_minimap_id(o, g_current_minimap_id);
            } else {
                this->m_player_map_i_ds[i] = -1;
            }
        }

        for (i = 0; i < DMAP_STARS_SHOWN; i++) {
            dActor_c* o = g_star_markers[i];
            if (o != 0) {
                get_pos_on_minimap(
                        &o->m_pos, &this->m_map_center_world, this->m_current_scale, this->m_angle, &mini_pos
                );
                this->m_star_icon_x[i] = (mini_pos.x + FX32_CONST(0.5)) >> 12;
                this->m_star_icon_y[i] = (mini_pos.z + FX32_CONST(0.5)) >> 12;
                if (g_star_marker_types[i] != DMAP_STAR_MARKER_RED_COIN)
                    this->m_star_map_i_ds[i] = get_minimap_id(o, -1);
                else
                    this->m_star_map_i_ds[i] = 1;
            } else {
                this->m_star_map_i_ds[i] = -1;
            }
        }

        for (i = 0; i < DMAP_CAP_ICONS; i++) {
            dActor_c* o = (dActor_c*)g_map_cap_icon_owners[i];
            if (o != 0) {
                get_pos_on_minimap(
                        &o->m_pos, &this->m_map_center_world, this->m_current_scale, this->m_angle, &mini_pos
                );
                this->m_cap_icon_x[i] = (mini_pos.x + FX32_CONST(0.5)) >> 12;
                this->m_cap_icon_y[i] = (mini_pos.z + FX32_CONST(0.5)) >> 12;
                this->m_cap_map_i_ds[i] = get_minimap_id(o, -1);
            } else {
                this->m_cap_map_i_ds[i] = -1;
            }
        }

        if (!(g_save_block.file.file_flags & FILE_FLAG_RABBIT_7_KEY_TAKEN)
            && (g_save_block.file.event_flags & FILE_EVENT_LAKITU_TALK_DONE)) {
            dActor_c* o = g_castle_key_rabbit;
            if (o == 0) {
                this->m_star_key_map_id = -1;
            } else {
                get_pos_on_minimap(
                        &o->m_pos, &this->m_map_center_world, this->m_current_scale, this->m_angle, &mini_pos
                );
                this->m_star_key_icon_x = (mini_pos.x + FX32_CONST(0.5)) >> 12;
                this->m_star_key_icon_y = (mini_pos.z + FX32_CONST(0.5)) >> 12;
                this->m_star_key_map_id = 1;
            }
        }

        for (i = 0; i < DMAP_SPIKE_BOMBS; i++) {
            dActor_c* o = g_spike_bombs[i];
            if (o != 0) {
                get_pos_on_minimap(
                        &o->m_pos, &this->m_map_center_world, this->m_current_scale, this->m_angle, &mini_pos
                );
                this->m_spike_bomb_icon_x[i] = (mini_pos.x + FX32_CONST(0.5)) >> 12;
                this->m_spike_bomb_icon_y[i] = (mini_pos.z + FX32_CONST(0.5)) >> 12;
                this->m_spike_bomb_map_i_ds[i] = o->m_area_id;
            } else {
                this->m_spike_bomb_map_i_ds[i] = -1;
            }
        }
    }

    {
        s32 id = get_minimap_id(focus, g_current_minimap_id);
        if (id != g_current_minimap_id && id < 0x10) {
            if (id >= 0) {
                if ((sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
                     && g_current_sublevel != SUBLEVEL_MAIN_CASTLE && g_current_sublevel != SUBLEVEL_VS_MAIN
                     && g_current_sublevel != SUBLEVEL_MAIN_GARDEN)
                    || sublevel_to_level(g_current_sublevel) == COURSE_TERESA_HOUSE
                    || (sublevel_to_level(g_current_sublevel) == COURSE_EX_LUIGI
                        && g_current_sublevel == SUBLEVEL_EX_L_MAP)
                    || sublevel_to_level(g_current_sublevel) == -1)
                    REG_DB_BG3CNT = ((DMAP_MAP_SCREEN_BASE_BLOCKS - id) << 8)
                            | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP)
                               | (DMAP_BG3CNT_EXT_PLTT | DMAP_BG3CNT_CHAR_BASE));
                else
                    REG_DB_BG3CNT = ((DMAP_MAP_SCREEN_BASE_BLOCKS - id) << 8)
                            | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | DMAP_BG3CNT_CHAR_BASE);
                g_sub_screen_layers |= DISPLAY_LAYER_BG3;
            } else {
                g_sub_screen_layers &= ~DISPLAY_LAYER_BG3;
            }
            GXS_SetVisiblePlane(g_sub_screen_layers);
            g_current_minimap_id = id;
            this->m_target_inv_scale = get_minimap_scale(id);
        }
    }

    update_minimap(
            (MinimapDesc*)&this->m_bg_matrix_a,
            this->m_map_center_x,
            this->m_map_center_y,
            this->m_map_center_x - 0x80,
            this->m_map_center_y - 0x60
    );
    return 1;
}

int get_minimap_tiles_file(void);
extern "C" {
void* load_file(int handle);
void decompress_lz16(void* src, void* dst);
}

extern "C" void deallocate(void* ptr);
int get_minimap_palette_file(void);

int get_level_minimap_scale(void);
extern "C" {
extern u8 g_num_minimap_tile_objs;
extern u16* g_minimap_tile_objs;
extern s32 g_running_kuppa_script;
}

static inline int is_kuppa_script_running()
{
    return g_running_kuppa_script != 0;
}

int dMap_c::init_resources()
{
    u16* p;
    s32 i;

    G2S_SetBG3Priority(DMAP_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf800, GX_BG_CHARBASE_0x10000
    );
    G2S_BG3Mosaic(0);

    {
        int id1 = get_minimap_tiles_file();
        if (id1 != 0) {
            void* f1 = load_file(id1);
            decompress_lz16(f1, G2S_GetBG3CharPtr());
            deallocate(f1);
        }
    }

    {
        int id2 = get_minimap_palette_file();
        if (id2 != 0) {
            void* f2 = load_file(id2);
            GXS_BeginLoadBGExtPltt();
            GXS_LoadBGExtPltt(f2, DMAP_BG_EXT_PLTT_SLOT3, DMAP_BG_PLTT_BYTES);
            GXS_EndLoadBGExtPltt();
            GXS_LoadBGPltt(f2, 0, DMAP_BACKDROP_COLOR_BYTES);
            deallocate(f2);
        }
    }

    p = g_minimap_tile_objs;
    for (i = 0; i < g_num_minimap_tile_objs; i++) {
        if (*p != 0) {
            void* f3 = load_file(*p);

            decompress_lz16(
                    f3,
                    (char*)G2S_GetBG3ScrPtr()
                            - i * sizeof(u16[DMAP_SCREEN_BLOCK_SIDE][DMAP_SCREEN_BLOCK_SIDE])
            );
            deallocate(f3);
        }
        p++;
    }

    {
        if (!IsVsMode()) {
            update_level_specific();
        }
    }

    g_current_minimap_id = get_minimap_id(g_players[g_local_player_id], -1);

    if (g_current_minimap_id >= 0) {
        if ((sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
             && g_current_sublevel != SUBLEVEL_MAIN_CASTLE && g_current_sublevel != SUBLEVEL_VS_MAIN
             && g_current_sublevel != SUBLEVEL_MAIN_GARDEN)
            || sublevel_to_level(g_current_sublevel) == COURSE_TERESA_HOUSE
            || (sublevel_to_level(g_current_sublevel) == COURSE_EX_LUIGI
                && g_current_sublevel == SUBLEVEL_EX_L_MAP)
            || sublevel_to_level(g_current_sublevel) == -1) {
            REG_DB_BG3CNT
                    = (((DMAP_MAP_SCREEN_BASE_BLOCKS - g_current_minimap_id) << 8)
                       | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | (DMAP_BG3CNT_EXT_PLTT | DMAP_BG3CNT_CHAR_BASE))
                    );
            m_map_width = DMAP_BIG_MAP_WIDTH;
            m_map_center_offset = DMAP_BIG_MAP_WIDTH / 2;

            if (sublevel_to_level(g_current_sublevel) == COURSE_TERESA_HOUSE) {
                m_map_origin.x = FX32_CONST(600);
                m_map_origin.y = 0;
                m_map_origin.z = FX32_CONST(100);
            } else if (sublevel_to_level(g_current_sublevel) == COURSE_CASTLE
                       && g_current_sublevel != SUBLEVEL_MAIN_CASTLE && g_current_sublevel != SUBLEVEL_VS_MAIN
                       && g_current_sublevel != SUBLEVEL_MAIN_GARDEN) {
                m_map_origin.x = -FX32_CONST(700);
                m_map_origin.y = 0;
                m_map_origin.z = -FX32_CONST(700);
            } else {
                sublevel_to_level(g_current_sublevel);
                m_map_origin.x = 0;
                m_map_origin.y = 0;
                m_map_origin.z = 0;
            }
            m_arrow_type = DMAP_ARROW_FIXED_MAP;
        } else {
            REG_DB_BG3CNT
                    = (((DMAP_MAP_SCREEN_BASE_BLOCKS - g_current_minimap_id) << 8)
                       | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | DMAP_BG3CNT_CHAR_BASE));
            m_map_width = DMAP_SMALL_MAP_WIDTH;
            m_map_center_offset = DMAP_SMALL_MAP_WIDTH / 2;
            m_map_origin.x = 0;
            m_map_origin.y = 0;
            m_map_origin.z = 0;
            m_arrow_type = DMAP_ARROW_ROTATING_MAP;
        }
        g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    } else {
        g_sub_screen_layers &= ~DISPLAY_LAYER_BG3;
    }

    m_target_inv_scale = get_minimap_scale(g_current_minimap_id);

    if (is_game_mode(0) && (g_save_block.file.event_flags & FILE_EVENT_INTRO_DONE) == 0
        && !is_kuppa_script_running()) {
        m_inv_scale = m_target_inv_scale << 1;
        m_angle = 0;
        m_in_intro_cutscene = 1;
    } else {
        m_inv_scale = m_target_inv_scale;
        m_in_intro_cutscene = 0;
    }

    g_vs_exiting_course = 0;
    m_bg_matrix_a = FX32_ONE;
    m_bg_matrix_b = 0;
    m_bg_matrix_c = 0;
    m_bg_matrix_d = FX32_ONE;
    m_arrow_matrix_a = FX32_ONE;
    m_arrow_matrix_b = 0;
    m_arrow_matrix_c = 0;
    m_arrow_matrix_d = FX32_ONE;
    m_unused_map_word = 0;
    m_arrow_scale = FX32_CONST(1.0);
    m_unused_word0 = 0;
    m_unused_word1 = 0;
    m_unused_word2 = 0;
    m_unused_word3 = 0;

    m_scale = get_level_minimap_scale();
    m_scale = ((m_map_width) << 12) / (m_scale) / DMAP_SCALE_DIVISOR;

    return 1;
}

void dMap_c::get_pos_from_minimap_pos(
        FxVec3& minimap_pos, FxVec3& center, fx32 scale, short angle, FxVec3& out
)
{
    FxVec3 offset;
    vec3_sub(&offset, &minimap_pos, &s_map_screen_center);
    vec3_div_scalar_in_place(&offset, scale);
    vec3_rotate_y_and_translate(&out, &center, angle, &offset);
}

void dMap_c::get_pos_on_minimap(FxVec3* pos, FxVec3* center, fx32 scale, short angle, FxVec3* out)
{
    FxVec3 offset;
    vec3_sub(&offset, pos, center);
    vec3_mul_scalar_in_place(&offset, scale);
    vec3_rotate_y_and_translate(out, &s_map_screen_center, -angle, &offset);
}

dMap_c* d_map_c_class_init()
{
    return new dMap_c();
}

extern "C" BaseSpawnInfo<dMap_c> g_profile_map = {
    d_map_c_class_init,
    0x014f,
    0x014f,
};

OamEntry* g_oam::g_mm_player_icons[17] = {
    &g_oam::g_mm_mario_icon,       g_oam::g_mm_mario_l_cap_icon,  g_oam::g_mm_mario_w_cap_icon,
    g_oam::g_mm_mario_no_cap_icon, g_oam::g_mm_luigi_m_cap_icon,  &g_oam::g_mm_luigi_icon,
    g_oam::g_mm_luigi_w_cap_icon,  g_oam::g_mm_luigi_no_cap_icon, g_oam::g_mm_wario_m_cap_icon,
    g_oam::g_mm_wario_l_cap_icon,  &g_oam::g_mm_wario_icon,       g_oam::g_mm_wario_no_cap_icon,
    g_oam::g_mm_yoshi_m_cap_icon,  g_oam::g_mm_yoshi_l_cap_icon,  g_oam::g_mm_yoshi_w_cap_icon,
    &g_oam::g_mm_yoshi_icon,       &g_oam::g_mm_luigi_icon,
};
