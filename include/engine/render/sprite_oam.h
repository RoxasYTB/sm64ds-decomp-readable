#ifndef OAM_H
#define OAM_H
#include "base_types.h"
struct OamAttr;
struct Matrix2x2; 
struct OamTmp;    
union GXOamAttr;  

struct OAM {
    u8  pad_000[0xa8];
    s32 pad_0a8;
    u8  pad_0ac[0x45b4];
    u8  pad_4660;
    u8  pad_4661[0x23];
    u8  pad_4684;
    u8  pad_4685[0xb];
    u8  pad_4690;
    u8  pad_4691[0x23];
    s32 pad_46b4;
#ifdef __cplusplus

    static u8 get_obj_width(int shape, int size_bits);
    static u8 get_obj_height(int shape, int size_bits);
    static u32 enable_sub_oam(OamTmp *);
    static void Flush();
    static void Load();
    static void Reset();

    static int load_affine_params(OamAttr* attr, int* count, Matrix2x2* mtx);
    static void Render(bool draw, OamAttr* obj, int x, int y, int palette, int priority, Matrix2x2* mtx);
    static void Render(bool, OamAttr *, int, int, int, int, int, int, int, int);
    static OamAttr *Render(bool, OamAttr *, int, int, int, int, int, int);
    static void render_sub(OamAttr* data, s32 x, s32 y);
    static void render_sub(OamAttr* data, s32 x, s32 y, s32 palette, s32 priority);

    static int obj_count_main;
    static int cur_affine_set_main;
    static int cur_affine_set_sub;
    static int obj_count_sub;
    static GXOamAttr buffer_main[];
    static GXOamAttr buffer_sub[];

    static OamAttr *LIFE_ICONS[];
    static OamAttr *NUMBERS[];
    static OamAttr *VS_YELLOW_NUMBERS[];
    static OamAttr *CONTROLLER_MODE_TEXTS[];
    static OamAttr TOUCH_MODE_TEXT[];
    static OamAttr STANDARD_MODE_TEXT[];
    static OamAttr DUAL_HAND_MODE_TEXT[];
    static OamAttr *MM_PLAYER_ICONS[];
    static OamAttr *MM_VS_PLAYER_ICONS[];
    static OamAttr *MM_VS_PLAYER_ICONS_S[];
    static OamAttr *MM_STAR_MARKERS[];
    static OamAttr *MM_STAR_KEYS[];
    static OamAttr HEALTH_METER_0;
    static OamAttr HEALTH_METER_1;
    static OamAttr HEALTH_METER_2;
    static OamAttr HEALTH_METER_3;
    static OamAttr HEALTH_METER_4;
    static OamAttr HEALTH_METER_5;
    static OamAttr HEALTH_METER_6;
    static OamAttr HEALTH_METER_7;
    static OamAttr HEALTH_METER_8;
    static OamAttr *HEALTH_METERS[];

    static OamAttr *MM_CAP_ICONS[];
    static OamAttr *MM_VS_CAP_ICONS[];

    static OamAttr MM_MARIO_ICON;
    static OamAttr MM_MARIO_W_CAP_ICON[];
    static OamAttr MM_MARIO_L_CAP_ICON[];
    static OamAttr MM_MARIO_NO_CAP_ICON[];
    static OamAttr MM_LUIGI_ICON;
    static OamAttr MM_LUIGI_W_CAP_ICON[];
    static OamAttr MM_LUIGI_M_CAP_ICON[];
    static OamAttr MM_LUIGI_NO_CAP_ICON[];
    static OamAttr MM_WARIO_ICON;
    static OamAttr MM_WARIO_NO_CAP_ICON[];
    static OamAttr MM_WARIO_L_CAP_ICON[];
    static OamAttr MM_WARIO_M_CAP_ICON[];
    static OamAttr MM_YOSHI_ICON;
    static OamAttr MM_YOSHI_L_CAP_ICON[];
    static OamAttr MM_YOSHI_M_CAP_ICON[];
    static OamAttr MM_YOSHI_W_CAP_ICON[];
    static OamAttr TIMES;
    static OamAttr COIN;
    static OamAttr POWER_STAR;
    static OamAttr SMALL_STAR_EMPTY;
    static OamAttr TINY_STAR;
    static OamAttr BOUNCING_ARROW[];

    static OamAttr PLAYER_SELECT_MARIO[];
    static OamAttr PLAYER_SELECT_LUIGI[];
    static OamAttr PLAYER_SELECT_WARIO[];
    static OamAttr PLAYER_SELECT_YOSHI[];
    static OamAttr POINTER_DOWN;
    static OamAttr POINTER_RIGHT;
    static OamAttr ARROW_POINTING_LEFT;
    static OamAttr ARROW_POINTING_RIGHT;
    static OamAttr SMALL_ARROW_POINTING_LEFT;
    static OamAttr SMALL_ARROW_POINTING_RIGHT;
    static OamAttr PAUSE;
    static OamAttr VS_PAUSE;
    static OamAttr VS_NEW_STAR_APPEARED;

    static OamAttr VS_NEW_STAR_APPEARED_FR;
    static OamAttr VS_NEW_STAR_APPEARED_DE;
    static OamAttr VS_NEW_STAR_APPEARED_IT;
    static OamAttr VS_NEW_STAR_APPEARED_ES;
    static OamAttr VS_TIME;
    static OamAttr VS_TIME_UP;

    static OamAttr VS_TIME_FR;
    static OamAttr VS_TIME_DE;
    static OamAttr VS_TIME_IT;
    static OamAttr VS_TIME_ES;
    static OamAttr VS_TIME_UP_FR;
    static OamAttr VS_TIME_UP_DE;
    static OamAttr VS_TIME_UP_IT;
    static OamAttr VS_TIME_UP_ES;

    static OamAttr *VS_RED_NUMBERS[];
    static OamAttr VS_GET_THE_STAR;
    static OamAttr VS_GO;
    static OamAttr VS_GET_THE_STAR_FR;
    static OamAttr VS_GET_THE_STAR_DE;
    static OamAttr VS_GET_THE_STAR_IT;
    static OamAttr VS_GET_THE_STAR_ES;
    static OamAttr VS_GO_FR;
    static OamAttr VS_GO_DE;
    static OamAttr VS_GO_IT;
    static OamAttr VS_GO_ES;

    static OamAttr LC_CONGRATULATIONS;
    static OamAttr LC_HIGH_SCORE;
    static OamAttr LC_CONGRATULATIONS_FR;
    static OamAttr LC_CONGRATULATIONS_DE;
    static OamAttr LC_CONGRATULATIONS_IT;
    static OamAttr LC_CONGRATULATIONS_ES;
    static OamAttr LC_HIGH_SCORE_FR;
    static OamAttr LC_HIGH_SCORE_DE;
    static OamAttr LC_HIGH_SCORE_IT;
    static OamAttr LC_HIGH_SCORE_ES;

    static OamAttr SILVER_STAR;
    static OamAttr TIME;

    static OamAttr TIME_FR_IT_ES;
    static OamAttr MINUTES;
    static OamAttr SECONDS;
    static OamAttr RED_COIN;
    static OamAttr HEALTH_METER_BG;

    static OamAttr *HEALTH_METERS_ES[];
    static OamAttr *HEALTH_METERS_FR_IT[];
    static OamAttr HEALTH_METER_BG_ES;
    static OamAttr HEALTH_METER_BG_FR_IT;
    static OamAttr MM_SMALL_STAR;
    static OamAttr MM_ARROW;
    static OamAttr MM_RED_COIN;
    static OamAttr MM_SPIKE_BOMB;
    static OamAttr CAM_BUTTON_L;
    static OamAttr CAM_BUTTON_L_PRESSED;
    static OamAttr CAM_BUTTON_R;
    static OamAttr CAM_BUTTON_R_PRESSED;
    static OamAttr S_CAM_BUTTON_L;
    static OamAttr S_CAM_BUTTON_L_PRESSED;
    static OamAttr S_CAM_BUTTON_R;
    static OamAttr S_CAM_BUTTON_R_PRESSED;
    static OamAttr CAM_ZOOM_BUTTON;
    static OamAttr CAM_ZOOM_BUTTON_PRESSED;
    static OamAttr S_CAM_ZOOM_BUTTON;
    static OamAttr S_CAM_ZOOM_BUTTON_PRESSED;
#endif
};

#endif
