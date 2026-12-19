#include "base_types.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"

#define MPS_SUB_BG3_RESULTS_CHAR_OFFSET   0x6000
#define MPS_SUB_BG3_RESULTS_BG2_OFFSET    0x3000
#define MPS_SUB_BG2_NO_SAVE_OFFSET        0x800
#define MPS_SUB_BG2_LINKING_ERROR_OFFSET  0x2000
#define MPS_SUB_BG2_WAITING_OFFSET        0x2800
#define MPS_MAIN_BG2_MODE_B_OFFSET        0x800
#define MPS_MAIN_BG2_MODE_C_OFFSET        0x1000
#define MPS_MAIN_OBJ_ICON_CHAR_OFFSET     0x2000
#define MPS_MAIN_OBJ_ICON_PLTT_OFFSET     0x120
#define MPS_MAIN_OBJ_ICON_PLTT_SIZE       0xe0
#define MPS_SUB_OBJ_PLAYER_CHAR_OFFSET    0x800
#define MPS_SUB_OBJ_PLTT_SIZE             0x200
#define OS_LANGUAGE_FRENCH  2
#define OS_LANGUAGE_GERMAN  3
#define OS_LANGUAGE_ITALIAN 4
#define OS_LANGUAGE_SPANISH 5
#define MPS_LANG_INDEX_FRENCH  1
#define MPS_LANG_INDEX_GERMAN  2
#define MPS_LANG_INDEX_ITALIAN 3
#define MPS_LANG_INDEX_SPANISH 4

extern "C" {
s32 get_owner_language(void);
s32 get_language_index(void);
u32 load_compressed_file_at(int fileID, void* target);
void* load_file(int fileID);
void deallocate(void* ptr);
void session_seat_local_players(int n);

extern u8 s_language_obj_graphics_en[], s_language_obj_graphics_fr[], s_language_obj_graphics_de[],
        s_language_obj_graphics_it[], s_language_obj_graphics_es[];
struct OamEntry;
extern struct OamEntry s_language_obj_sprites_en[], s_language_obj_sprites_fr[], s_language_obj_sprites_de[],
        s_language_obj_sprites_it[], s_language_obj_sprites_es[];

enum MultiplayerScreensFile {
    ASSET_D_2D_BATTLE_BTM_COURSE_PLAYER_SELECT_NCL_BIN = 0x8400,
    ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG2_NCG_BIN = 0x8405,
    ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN = 0x8407,
    ASSET_D_2D_BATTLE_FRAMEWORK_WAITING_MIDDLE_NSC_BIN = 0x8408,
    ASSET_D_2D_BATTLE_FRAMEWORK_LINKING_ERROR_NSC_BIN = 0x9800,
    ASSET_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    ASSET_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN = 0x9808,
    ASSET_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN = 0x9809,
    ASSET_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN = 0x980a,
    ASSET_D_2D_UPR_ICON_P_NCL_BIN = 0x980f,
};

unsigned char g_match_player_count = 1;

void* g_language_obj_graphics[5] = {
    s_language_obj_graphics_en, s_language_obj_graphics_fr, s_language_obj_graphics_de,
    s_language_obj_graphics_it, s_language_obj_graphics_es,
};
struct OamEntry* g_language_obj_sprites[5] = {
    s_language_obj_sprites_en, s_language_obj_sprites_fr, s_language_obj_sprites_de,
    s_language_obj_sprites_it, s_language_obj_sprites_es,
};

u32 g_touch_select_char_files[5] = { 0xa00d, 0xa40d, 0xa80d, 0xac0d, 0xb00d };
u32 g_battle_player_select_char_files[5] = { 0xa000, 0xa400, 0xa800, 0xac00, 0xb000 };
u32 g_battle_results_bg_char_files[5] = { 0xa004, 0xa404, 0xa804, 0xac04, 0xb004 };
u32 g_play_mode_select_char_files[5] = { 0xa00f, 0xa40f, 0xa80f, 0xac0f, 0xb00f };
u32 g_top_screen_icon_char_files[5] = { 0xa00e, 0xa40e, 0xa80e, 0xac0e, 0xb00e };

void display_init_hook_stub(void)
{ }

void frame_start_hook_stub(void)
{ }

void set_num_players(int n)
{
    g_match_player_count = n;
    session_seat_local_players(n);
}

void multiplayer_screens_set_up_display(void)
{
    Gfx::disable_all_banks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0123_E);
    GX_SetBankForBG(GX_VRAM_BG_128_C);
    GX_SetBankForOBJ(GX_VRAM_OBJ_32_FG);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_48_HI);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x10000
    );
    G2_BG3Mosaic(0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800, GX_BG_CHARBASE_0x08000
    );
    G2_BG2Mosaic(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG0Mosaic(0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800, GX_BG_CHARBASE_0x04000
    );
    G2S_BG2Mosaic(0);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800, GX_BG_CHARBASE_0x04000
    );
    G2S_BG3Mosaic(0);
}

void multiplayer_screens_load_sub_graphics(void)
{
    s32 idx;
    idx = get_language_index();
    load_compressed_file_at(g_touch_select_char_files[idx], G2S_GetBG2CharPtr());
    idx = get_language_index();
    load_compressed_file_at(
            g_battle_results_bg_char_files[idx], (char*)G2S_GetBG3CharPtr() + MPS_SUB_BG3_RESULTS_CHAR_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG2_NCG_BIN,
            (char*)G2S_GetBG3CharPtr() + MPS_SUB_BG3_RESULTS_BG2_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN, (char*)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_NO_SAVE_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_BATTLE_FRAMEWORK_LINKING_ERROR_NSC_BIN,
            (char*)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_LINKING_ERROR_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_BATTLE_FRAMEWORK_WAITING_MIDDLE_NSC_BIN,
            (char*)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_WAITING_OFFSET
    );
    load_compressed_file_at(ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN, G2S_GetBG3ScrPtr());
}

void multiplayer_screens_load_main_graphics(void)
{
    s32 i = get_language_index();
    load_compressed_file_at(g_play_mode_select_char_files[i], G2_GetBG2CharPtr());
    load_compressed_file_at(ASSET_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN, G2_GetBG2ScrPtr());
    load_compressed_file_at(
            ASSET_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN, (char*)G2_GetBG2ScrPtr() + MPS_MAIN_BG2_MODE_B_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN, (char*)G2_GetBG2ScrPtr() + MPS_MAIN_BG2_MODE_C_OFFSET
    );
    load_compressed_file_at(
            g_top_screen_icon_char_files[get_language_index()],
            (u8*)G2_GetOBJCharPtr() + MPS_MAIN_OBJ_ICON_CHAR_OFFSET
    );
    void* p = load_file(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
    GX_LoadOBJPltt(p, MPS_MAIN_OBJ_ICON_PLTT_OFFSET, MPS_MAIN_OBJ_ICON_PLTT_SIZE);
    deallocate(p);
    load_compressed_file_at(
            g_battle_player_select_char_files[get_language_index()],
            (u8*)G2S_GetOBJCharPtr() + MPS_SUB_OBJ_PLAYER_CHAR_OFFSET
    );
    void* q = load_file(ASSET_D_2D_BATTLE_BTM_COURSE_PLAYER_SELECT_NCL_BIN);
    GXS_LoadOBJPltt(q, 0, MPS_SUB_OBJ_PLTT_SIZE);
    deallocate(q);
}

s32 get_language_index(void)
{
    s32 lang = get_owner_language();
    switch (lang) {
        case OS_LANGUAGE_FRENCH:
            return MPS_LANG_INDEX_FRENCH;
        case OS_LANGUAGE_GERMAN:
            return MPS_LANG_INDEX_GERMAN;
        case OS_LANGUAGE_ITALIAN:
            return MPS_LANG_INDEX_ITALIAN;
        case OS_LANGUAGE_SPANISH:
            return MPS_LANG_INDEX_SPANISH;
        default:
            return 0;
    }
}
}
