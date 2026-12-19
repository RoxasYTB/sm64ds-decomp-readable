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
    static int GetBit(unsigned int bit);
};

#define ICON_X_VISIBLE(x) ((u16)((x) + 0x10) < 0x120)
#define ICON_Y_VISIBLE(y) ((u16)((y) + 0x10) < 0xe0)

extern "C" {
extern signed char gCurrentSublevel;
extern u8 gCurrentStarId;
}

extern "C" int SublevelToLevel(int i);
int IsStarCollected(int level, int star);
extern "C" {
extern u8 gLevelClearScreenActive;
extern u8 gGamePaused;
extern u8 gVsExitScreenActive;
extern u8 gLocalPlayerId;
extern u8 gLevelClearStep;
extern u8 gGameMode;
extern daPly_c *gPlayers[];
extern s8 gCurrentMinimapID;
extern u8 gStarMarkerTypes[];
extern int gFrameStep;

extern u8 gShowRedCoinMarkers;

extern u8 gMapCapIconShown[];
extern u8 gMapCapIconCharacters[];
extern u8 gMsgBoxOpen;
extern s32 gGlobalTimer;
extern dFdBrightness_c *gSceneFader;
extern dCamera_c *gCamera;
extern u32 gNextActorUpdateMask;
extern u8 gCameraPressState[];
extern s8 gNextSublevel;
extern u8 gGameOverScreenActive;
extern u8 gVsExitingCourse;
extern ControllerInput gControllerInputs[];
extern u8 gSubScreenLayers;
extern u8 gMapIntroRotating;
extern u8 gMapIntroZooming;
extern dActor_c *STAR_MARKERS[12];
extern int gMapCapIconOwners[];
extern dActor_c *gSpikeBombs[];
extern dActor_c *gCastleKeyRabbit;
extern void SetSubBg2Offset(s32 a, s32 b);
}

static inline int IsGameMode(int mode) {
    return gGameMode == mode;
}

extern s32 GetMinimapID(dActor_c *actor, s32 arg);
extern s32 GetMinimapScale(s32 idx);
struct MinimapDesc;
extern void UpdateMinimap(MinimapDesc *a, u32 b, u32 c, u32 d, u32 e);
Vector3 *Vec3_DivScalarInPlace(Vector3 *v, int s);

static Vector3 sMapScreenCenter(0x80000, 0, 0x60000);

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

dMap_c::~dMap_c() {}

void dMap_c::FixTHIPaintingRoomPos(Vector3 &v_) {
    struct Vector3 *v = &v_;
    struct Vector3 p0, p1, out, out2;

    p0.x = DMAP_THI_FAR_ANCHOR_X;
    p0.y = 0;
    p0.z = DMAP_THI_FAR_ANCHOR_Z;
    p1.x = -FX32_CONST(5184);
    p1.y = 0;
    p1.z = DMAP_THI_NEAR_ANCHOR_Z;

    if (SublevelToLevel(gCurrentSublevel) != COURSE_CASTLE)
        return;
    if (gCurrentSublevel != SUBLEVEL_CASTLE_2F)
        return;
    if (gCurrentMinimapID != DMAP_THI_ROOM_MINIMAP_ID)
        return;

    if (v->z <= p0.z) {
        int factor;
        Vec3_Sub(&out, v, &p0);
        factor = FX32_CONST(0.75) - (FX_Div(out.z, DMAP_THI_FAR_DEPTH_DIV) >> 12);
        v->x = p0.x + FX_MUL(out.x, factor);
        v->z = p0.z + FX_MUL(out.z, DMAP_THI_FAR_Z_SCALE);
    } else {
        if (v->x > p1.x)
            return;
        Vec3_Sub(&out2, v, &p1);
        v->x = p1.x + FX_MUL(out2.x, DMAP_THI_NEAR_X_SCALE);
        v->z = p1.z + FX_MUL(out2.z, DMAP_THI_NEAR_Z_SCALE);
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

void dMap_c::UpdateLevelSpecific() {
    int sublevel = gCurrentSublevel;
    switch (sublevel) {
    case SUBLEVEL_BATTAN_KING_MAP: {
        u16 *p;
        u16 tile;
        int i;
        if (!IsStarCollected(SublevelToLevel(sublevel), 1))
            return;
        if (gCurrentStarId < DMAP_MIN_STAR_ID)
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_BATTAN_KING_BACK);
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
        u16 *p;
        if (!IsStarCollected(SublevelToLevel(sublevel), 1))
            return;
        if (gCurrentStarId < DMAP_MIN_STAR_ID)
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_KAIZOKU_IRIE_BACK);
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
        u16 *p;
        if (!(gSaveBlock.file.flags1 & 0x204))
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_WATER_LAND_BACK);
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
        u16 *p;
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED))
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_MAIN_CASTLE_BACK);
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
        u16 *p;
        if (!(gSaveBlock.file.flags2 & FILE_FLAGS2_BASEMENT_WATER_DRAINED))
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_CASTLE_B1_BACK);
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
        u16 *p;
        if (!Event::GetBit(DMAP_EVENT_WATER_GONE))
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_DESERT_LAND_BACK);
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
        u16 *p;
        if (!Event::GetBit(DMAP_EVENT_WATER_GONE))
            return;
        p = (u16 *)((char *)G2S_GetBG3CharPtr() - DMAP_TIBI_DEKA_D_BACK);
        tile = DMAP_TIBI_DEKA_D_TILE;
        for (i = 0; i < DMAP_TIBI_DEKA_D_ROWS; i++) {
            DMAP_ROW_2(p, tile);
            p += DMAP_PATCH_ROW_ENTRIES;
            tile += DMAP_TILE_SHEET_ROW;
        }
        break;
    }
    case SUBLEVEL_TIBI_DEKA_T: {
        u16 *p;
        if (!Event::GetBit(DMAP_EVENT_WATER_GONE))
            return;
        p = (u16 *)((int)G2S_GetBG3CharPtr() - DMAP_TIBI_DEKA_T_BACK);
        DMAP_ROW_2(p, DMAP_TIBI_DEKA_T_TILE);
        break;
    }
    }
}

s32 dMap_c::CleanupResources() {
    return 1;
}

void dMap_c::OnPendingDestroy() {}

static inline int IsVsMode(void) {
    return gGameMode == 1;
}

int dMap_c::Render() {
    u8 flag20c = gLevelClearScreenActive;
    u8 flag2c4 = gGamePaused;
    u8 flag294 = gVsExitScreenActive;
    int i;
    int j;
    u8 idx = gLocalPlayerId;

    if ((u8)(flag294 | (flag2c4 | flag20c)) == 0 ||
        !(gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) ||
        (flag20c != 0 && gLevelClearStep < DMAP_LEVEL_CLEAR_STEP_MENU)) {
        daPly_c *player = gPlayers[idx];
        if (IsVsMode()) {
            OAM::RenderSub(OAM::MM_VS_PLAYER_ICONS[player->param1 + idx * 4],
                           this->mPlayerIconX[idx], this->mPlayerIconY[idx], -1, DMAP_ICON_PRIORITY);
            {
                u16 ang = this->mAngle + (DMAP_ARROW_ANGLE(player->mAngle.y));
                s16 cs = FX_CosIdx((u16)(s16)ang >> 4);
                this->mArrowMatrixA = (s16)FX_MUL(cs, this->mArrowScale);
                s16 sn = FX_SinIdx((u16)(s16)ang >> 4);
                this->mArrowMatrixB = (s16)FX_MUL(sn, this->mArrowScale);
                this->mArrowMatrixC = -this->mArrowMatrixB;
                this->mArrowMatrixD = this->mArrowMatrixA;
                OAM::Render(1, &OAM::MM_ARROW, this->mPlayerIconX[idx], this->mPlayerIconY[idx], -1,
                            DMAP_ICON_PRIORITY, this->mArrowScale, ang);
            }
            {
                for (i = 0, j = 0; i < DMAP_PLAYERS; i++, j += DMAP_PLAYERS) {
                    if (i != idx) {
                        int y = this->mPlayerIconY[i];
                        if (ICON_Y_VISIBLE(y)) {
                            int x = this->mPlayerIconX[i];
                            if (ICON_X_VISIBLE(x)) {
                                if (gCurrentMinimapID == this->mPlayerMapIDs[i]) {
                                    OAM::RenderSub(
                                        OAM::MM_VS_PLAYER_ICONS_S[j + gPlayers[i]->param1], x, y,
                                        -1, DMAP_ICON_PRIORITY);
                                }
                            }
                        }
                    }
                }
            }
        } else {
            u16 flickerTimer = player->mTeleportTimer;

            if (flickerTimer == 0 || ((flickerTimer / DMAP_FLICKER_SPAN) & 1) == 0) {
                if (this->mInIntroCutscene == 0) {
                    int icon;
                    if (player->HasNoCap() != 0)
                        icon = player->mCharacter * DMAP_ICONS_PER_CHARACTER + DMAP_ICON_NO_CAP;
                    else
                        icon = player->param1 + player->mCharacter * DMAP_ICONS_PER_CHARACTER;
                    OAM::RenderSub(OAM::MM_PLAYER_ICONS[icon], this->mPlayerIconX[idx],
                                   this->mPlayerIconY[idx], -1, DMAP_ICON_PRIORITY);
                }
                if (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) {
                    u8 s = this->mArrowType;
                    if (s != 0) {
                        u16 ang;
                        if (s == DMAP_ARROW_FIXED_MAP)
                            ang = DMAP_ARROW_ANGLE(player->mAngle.y);
                        else
                            ang = this->mAngle + (DMAP_ARROW_ANGLE(player->mAngle.y));
                        {
                            s16 cs = FX_CosIdx((u16)(s16)ang >> 4);
                            this->mArrowMatrixA = (s16)FX_MUL(cs, this->mArrowScale);
                            s16 sn = FX_SinIdx((u16)(s16)ang >> 4);
                            this->mArrowMatrixB = (s16)FX_MUL(sn, this->mArrowScale);
                            this->mArrowMatrixC = -this->mArrowMatrixB;
                            this->mArrowMatrixD = this->mArrowMatrixA;
                            OAM::Render(1, &OAM::MM_ARROW, this->mPlayerIconX[idx],
                                        this->mPlayerIconY[idx], -1, DMAP_ICON_PRIORITY, this->mArrowScale, ang);
                        }
                    }
                }
            }
        }

        {
            u8 *p = gStarMarkerTypes;
            for (i = 0; i < DMAP_STARS_SHOWN; p++, i++) {
                s8 lvl = this->mStarMapIDs[i];
                if (lvl >= 0) {
                    if (*p != DMAP_STAR_MARKER_RED_COIN) {
                        if (gCurrentMinimapID == lvl) {
                            this->mStarIconAnimFrame[i] += gFrameStep;
                            if (this->mStarIconAnimFrame[i] >= DMAP_STAR_ANIM_FRAMES)
                                this->mStarIconAnimFrame[i] = 0;
                            {
                                int flag = 0;
                                u8 k = *p;
                                if (k != DMAP_STAR_MARKER_NO_BLINK) {
                                    if (this->mStarIconAnimFrame[i] % DMAP_STAR_ANIM_FRAMES > 4)
                                        flag = 1;
                                }
                                int icon = flag + k * 2;
                                {
                                    int y = this->mStarIconY[i];
                                    if (ICON_Y_VISIBLE(y)) {
                                        int x = this->mStarIconX[i];
                                        if (ICON_X_VISIBLE(x)) {
                                            OAM::RenderSub(OAM::MM_STAR_MARKERS[icon], x, y, -1, DMAP_ICON_PRIORITY);
                                        }
                                    }
                                }
                            }
                        } else {
                            this->mStarIconAnimFrame[i] = 0;
                        }
                    } else {
                        if (gShowRedCoinMarkers != 0) {
                            OAM::Render(true, &OAM::MM_RED_COIN, this->mStarIconX[i],
                                        this->mStarIconY[i], -1, DMAP_ICON_PRIORITY, 0);
                        }
                    }
                } else {
                    this->mStarIconAnimFrame[i] = 0;
                }
            }
        }

        {
            u8 *p1 = gMapCapIconShown;
            u8 *p2 = gMapCapIconCharacters;
            OamAttr **tbl = IsVsMode() ? OAM::MM_VS_CAP_ICONS : OAM::MM_CAP_ICONS;
            for (i = 0; i < DMAP_CAP_ICONS; i++, p1++, p2++) {
                if (*p1 != 0) {
                    if (gCurrentMinimapID == this->mCapMapIDs[i]) {
                        int y = this->mCapIconY[i];
                        if (ICON_Y_VISIBLE(y)) {
                            int x = this->mCapIconX[i];
                            if (ICON_X_VISIBLE(x)) {
                                OAM::Render(true, tbl[*p2], x, y, -1, DMAP_ICON_PRIORITY, 0);
                            }
                        }
                    }
                }
            }
        }

        if (!(gSaveBlock.file.flags1 & FILE_FLAGS1_RABBIT_7_KEY_TAKEN) && (gSaveBlock.file.flags2 & FILE_FLAGS2_LAKITU_TALK_DONE)) {
            this->mStarKeyBlinkTimer += 1;
            if (this->mStarKeyBlinkTimer >= DMAP_STAR_KEY_BLINK_FRAMES)
                this->mStarKeyBlinkTimer = 0;
            if (this->mStarKeyMapID >= 0) {
                if (gMsgBoxOpen == 0 || !(gGlobalTimer & DMAP_MSGBOX_BLINK_BIT)) {
                    int sel = this->mStarKeyBlinkTimer < DMAP_STAR_KEY_LIT_FRAMES;
                    OAM::Render(true, OAM::MM_STAR_KEYS[sel], this->mStarKeyIconX,
                                this->mStarKeyIconY, -1, DMAP_ICON_PRIORITY, 0);
                }
            }
        }

        for (i = 0; i < DMAP_SPIKE_BOMBS; i++) {
            if (gCurrentMinimapID == this->mSpikeBombMapIDs[i]) {
                int y = this->mSpikeBombIconY[i];
                if (ICON_Y_VISIBLE(y)) {
                    int x = this->mSpikeBombIconX[i];
                    if (ICON_X_VISIBLE(x)) {
                        OAM::Render(true, &OAM::MM_SPIKE_BOMB, x, y, -1, DMAP_ICON_PRIORITY, 0);
                    }
                }
            }
        }
    }

    return 1;
}

s32 dMap_c::Behavior() {
    dActor_c *focus;
    Vector3 miniPos, focusPos, clampedWorld, playerPos, scrollDelta;
    Vector3 *focusPosSrc;
    daPly_c *player;
    dCamera_c *cam;
    u32 flagsOr;
    s32 i;

    cam = gCamera;
    player = gPlayers[gLocalPlayerId];
    focus = 0;

    if (gSceneFader->IsAtStart() != 0 && !(gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAGE_ENDING) &&
        gTransitionFader == 0 && gCameraPressState[gLocalPlayerId] == 0 &&
        player->GetCameraZoomState() != 1) {
        u8 touching;

        if (this->mTouchCircleTimer != 0) {
            this->mTouchCircleTimer -= gFrameStep;
        }

        flagsOr = gGamePaused | gLevelClearScreenActive | gVsExitScreenActive;
        if (!(u8)flagsOr && gNextSublevel < 0 && gGameOverScreenActive == 0 && gVsExitingCourse == 0 &&
            gMsgBoxOpen == 0 &&
            ((touching = gControllerInputs[gActivePlayerSlot].touching) != 0 ||
             this->mTouchCircleTimer != 0)) {
            gSubScreenLayers |= DISPLAY_LAYER_BG2;
            if (touching != 0) {
                this->mTouchCircleTimer = DMAP_TOUCH_CIRCLE_FRAMES;
                SetSubBg2Offset(DMAP_CIRCLE_CENTER_X - gControllerInputs[gActivePlayerSlot].tx,
                                DMAP_CIRCLE_CENTER_Y - gControllerInputs[gActivePlayerSlot].ty);
            }
            G2S_SetBlendAlpha(GX_PLANEMASK_BG2, GX_PLANEMASK_BG3 | DMAP_PLANEMASK_BACKDROP, DMAP_CIRCLE_BLEND_EV1, DMAP_CIRCLE_BLEND_EV2);
            if (gControllerInputs[gActivePlayerSlot].mode != CONTROLLER_MODE_DUAL_HAND)
                G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16,
                                      GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x00000);
            else
                G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16,
                                      GX_BG_SCRBASE_0xa800, GX_BG_CHARBASE_0x00000);
        } else {
            if (IsVsMode() || (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE)) {
                gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
                if (!(u8)flagsOr) {
                    GXS_SetVisiblePlane(gSubScreenLayers);
                    G2S_BlendNone();
                }
                this->mTouchCircleTimer = 0;
            }
        }
    } else {
        if ((gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) || gTransitionFader != 0)
            gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
    }

    if (cam != 0) {
        if ((SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE && gCurrentSublevel != SUBLEVEL_MAIN_CASTLE &&
             gCurrentSublevel != SUBLEVEL_VS_MAIN && gCurrentSublevel != SUBLEVEL_MAIN_GARDEN) ||
            SublevelToLevel(gCurrentSublevel) == COURSE_TERESA_HOUSE ||
            (SublevelToLevel(gCurrentSublevel) == COURSE_EX_LUIGI && gCurrentSublevel == SUBLEVEL_EX_L_MAP) ||
            (IsGameMode(0) && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 &&
             this->mInIntroCutscene == 0)) {
            this->mAngle = 0;
        } else if (this->mInIntroCutscene != 0) {
            if (gMapIntroRotating != 0) {
                this->mAngle += DEG(0.3515625);
                if ((u16)this->mAngle >= DEG(180))
                    gMapIntroRotating = 0;
            }
        } else if (gMsgBoxOpen == 0 && !(cam->mFlags & (CAMERA_FLAG_TALK_RESTORE | CAMERA_FLAG_TALK_SAVED)) && !(cam->mFlags & CAMERA_FLAG_SCRIPT_HOLD)) {
            this->mAngle = (cam->mAngleY & 0xffe0);
        }
        focus = cam->mTargetPlayer;
    }

    if (focus != 0) {
        if (this->mInIntroCutscene != 0) {
            if (gMapIntroZooming != 0) {
                this->mInvScale -= DMAP_INTRO_ZOOM_STEP;
                if (this->mTargetInvScale > this->mInvScale) {
                    this->mInvScale = this->mTargetInvScale;
                    gMapIntroZooming = 0;
                    gMapIntroRotating = 1;
                }
            }
        } else if (gMsgBoxOpen != 0) {
            if (this->mInvScale < DMAP_MSGBOX_INV_SCALE)
                this->mInvScale += DMAP_ZOOM_STEP;
        } else if (this->mTargetInvScale > this->mInvScale) {
            this->mInvScale += DMAP_ZOOM_STEP;
            if (this->mTargetInvScale < this->mInvScale)
                this->mInvScale = this->mTargetInvScale;
        } else if (this->mTargetInvScale < this->mInvScale) {
            this->mInvScale -= DMAP_ZOOM_STEP;
            if (this->mTargetInvScale > this->mInvScale)
                this->mInvScale = this->mTargetInvScale;
        }

        this->mCurrentScale = FX_Div(this->mScale, this->mInvScale);
        {
            fx32 cs = FX_CosIdx((u16)this->mAngle >> 4);
            this->mBgMatrixA = FX_MUL(cs, this->mInvScale);
        }
        {
            fx32 sn = FX_SinIdx((u16)this->mAngle >> 4);
            this->mBgMatrixB = FX_MUL(sn, this->mInvScale);
        }
        this->mBgMatrixC = -this->mBgMatrixB;
        this->mBgMatrixD = this->mBgMatrixA;
        this->mMapCenterWorld = this->mMapOrigin;
        this->mMapCenterX = this->mMapCenterOffset +
                            ((FX_MUL(this->mMapCenterWorld.x, this->mScale) + FX32_CONST(0.5)) >> 12);
        this->mMapCenterY = this->mMapCenterOffset +
                            ((FX_MUL(this->mMapCenterWorld.z, this->mScale) + FX32_CONST(0.5)) >> 12);

        focusPosSrc = &focus->mPos;
        focusPos = *focusPosSrc;
        FixTHIPaintingRoomPos(focusPos);
        GetPosOnMinimap(&focusPos, &this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                        &miniPos);
        {
            s32 p = gLocalPlayerId;
            this->mPlayerIconX[p] = (miniPos.x + FX32_CONST(0.5)) >> 12;
            this->mPlayerIconY[p] = (miniPos.z + FX32_CONST(0.5)) >> 12;

            if ((SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE &&
                 (gCurrentSublevel != SUBLEVEL_MAIN_CASTLE || (gCurrentSublevel != SUBLEVEL_VS_MAIN && gCurrentSublevel != SUBLEVEL_MAIN_GARDEN))) ||
                (SublevelToLevel(gCurrentSublevel) == COURSE_EX_LUIGI && gCurrentSublevel == SUBLEVEL_EX_L_MAP)) {
                if (this->mPlayerIconX[p] < DMAP_SMALL_BOX_LEFT) {
                    miniPos.x = FX32_CONST(DMAP_SMALL_BOX_LEFT);
                } else if (this->mPlayerIconX[p] > DMAP_SMALL_BOX_RIGHT) {
                    miniPos.x = FX32_CONST(DMAP_SMALL_BOX_RIGHT);
                }
                if (this->mPlayerIconY[p] < DMAP_SMALL_BOX_TOP) {
                    miniPos.z = FX32_CONST(DMAP_SMALL_BOX_TOP);
                } else if (this->mPlayerIconY[p] > DMAP_SMALL_BOX_BOTTOM) {
                    miniPos.z = FX32_CONST(DMAP_SMALL_BOX_BOTTOM);
                }
            } else {
                if (this->mPlayerIconX[p] < DMAP_BOX_LEFT) {
                    miniPos.x = FX32_CONST(DMAP_BOX_LEFT);
                } else if (this->mPlayerIconX[p] > DMAP_BOX_RIGHT) {
                    miniPos.x = FX32_CONST(DMAP_BOX_RIGHT);
                }
                if (this->mPlayerIconY[p] < DMAP_BOX_TOP) {
                    miniPos.z = FX32_CONST(DMAP_BOX_TOP);
                } else if (this->mPlayerIconY[p] > DMAP_BOX_BOTTOM) {
                    miniPos.z = FX32_CONST(DMAP_BOX_BOTTOM);
                }
            }
        }

        GetPosFromMinimapPos(miniPos, this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                             clampedWorld);
        Vec3_Sub(&scrollDelta, &focusPos, &clampedWorld);
        VEC_Add(&this->mMapCenterWorld, &scrollDelta, &this->mMapCenterWorld);
        this->mMapCenterX = this->mMapCenterOffset +
                            ((FX_MUL(this->mMapCenterWorld.x, this->mScale) + FX32_CONST(0.5)) >> 12);
        this->mMapCenterY = this->mMapCenterOffset +
                            ((FX_MUL(this->mMapCenterWorld.z, this->mScale) + FX32_CONST(0.5)) >> 12);

        for (i = 0; i < DMAP_PLAYERS; i++) {
            daPly_c *o = gPlayers[i];
            if (o != 0) {
                playerPos = *(Vector3 *)((int)&o->mPos);
                FixTHIPaintingRoomPos(playerPos);
                GetPosOnMinimap(&playerPos, &this->mMapCenterWorld, this->mCurrentScale,
                                this->mAngle, &miniPos);
                this->mPlayerIconX[i] = (miniPos.x + FX32_CONST(0.5)) >> 12;
                this->mPlayerIconY[i] = (miniPos.z + FX32_CONST(0.5)) >> 12;
                if (i != gLocalPlayerId)
                    this->mPlayerMapIDs[i] = GetMinimapID(o, -1);
                else
                    this->mPlayerMapIDs[i] = GetMinimapID(o, gCurrentMinimapID);
            } else {
                this->mPlayerMapIDs[i] = -1;
            }
        }

        for (i = 0; i < DMAP_STARS_SHOWN; i++) {
            dActor_c *o = STAR_MARKERS[i];
            if (o != 0) {
                GetPosOnMinimap(&o->mPos, &this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                                &miniPos);
                this->mStarIconX[i] = (miniPos.x + FX32_CONST(0.5)) >> 12;
                this->mStarIconY[i] = (miniPos.z + FX32_CONST(0.5)) >> 12;
                if (gStarMarkerTypes[i] != DMAP_STAR_MARKER_RED_COIN)
                    this->mStarMapIDs[i] = GetMinimapID(o, -1);
                else
                    this->mStarMapIDs[i] = 1;
            } else {
                this->mStarMapIDs[i] = -1;
            }
        }

        for (i = 0; i < DMAP_CAP_ICONS; i++) {
            dActor_c *o = (dActor_c *)gMapCapIconOwners[i];
            if (o != 0) {
                GetPosOnMinimap(&o->mPos, &this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                                &miniPos);
                this->mCapIconX[i] = (miniPos.x + FX32_CONST(0.5)) >> 12;
                this->mCapIconY[i] = (miniPos.z + FX32_CONST(0.5)) >> 12;
                this->mCapMapIDs[i] = GetMinimapID(o, -1);
            } else {
                this->mCapMapIDs[i] = -1;
            }
        }

        if (!(gSaveBlock.file.flags1 & FILE_FLAGS1_RABBIT_7_KEY_TAKEN) && (gSaveBlock.file.flags2 & FILE_FLAGS2_LAKITU_TALK_DONE)) {
            dActor_c *o = gCastleKeyRabbit;
            if (o == 0) {
                this->mStarKeyMapID = -1;
            } else {
                GetPosOnMinimap(&o->mPos, &this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                                &miniPos);
                this->mStarKeyIconX = (miniPos.x + FX32_CONST(0.5)) >> 12;
                this->mStarKeyIconY = (miniPos.z + FX32_CONST(0.5)) >> 12;
                this->mStarKeyMapID = 1;
            }
        }

        for (i = 0; i < DMAP_SPIKE_BOMBS; i++) {
            dActor_c *o = gSpikeBombs[i];
            if (o != 0) {
                GetPosOnMinimap(&o->mPos, &this->mMapCenterWorld, this->mCurrentScale, this->mAngle,
                                &miniPos);
                this->mSpikeBombIconX[i] = (miniPos.x + FX32_CONST(0.5)) >> 12;
                this->mSpikeBombIconY[i] = (miniPos.z + FX32_CONST(0.5)) >> 12;
                this->mSpikeBombMapIDs[i] = o->mAreaId;
            } else {
                this->mSpikeBombMapIDs[i] = -1;
            }
        }
    }

    {
        s32 id = GetMinimapID(focus, gCurrentMinimapID);
        if (id != gCurrentMinimapID && id < 0x10)  {
            if (id >= 0) {
                if ((SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE && gCurrentSublevel != SUBLEVEL_MAIN_CASTLE &&
                     gCurrentSublevel != SUBLEVEL_VS_MAIN && gCurrentSublevel != SUBLEVEL_MAIN_GARDEN) ||
                    SublevelToLevel(gCurrentSublevel) == COURSE_TERESA_HOUSE ||
                    (SublevelToLevel(gCurrentSublevel) == COURSE_EX_LUIGI && gCurrentSublevel == SUBLEVEL_EX_L_MAP) ||
                    SublevelToLevel(gCurrentSublevel) == -1)
                    REG_DB_BG3CNT = ((DMAP_MAP_SCREEN_BASE_BLOCKS - id) << 8) | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | (DMAP_BG3CNT_EXT_PLTT | DMAP_BG3CNT_CHAR_BASE));
                else
                    REG_DB_BG3CNT = ((DMAP_MAP_SCREEN_BASE_BLOCKS - id) << 8) | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | DMAP_BG3CNT_CHAR_BASE);
                gSubScreenLayers |= DISPLAY_LAYER_BG3;
            } else {
                gSubScreenLayers &= ~DISPLAY_LAYER_BG3;
            }
            GXS_SetVisiblePlane(gSubScreenLayers);
            gCurrentMinimapID = id;
            this->mTargetInvScale = GetMinimapScale(id);
        }
    }

    UpdateMinimap((MinimapDesc *)&this->mBgMatrixA, this->mMapCenterX, this->mMapCenterY,
                  this->mMapCenterX - 0x80, this->mMapCenterY - 0x60);
    return 1;
}

int GetMinimapTilesFile(void);
extern "C" {
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
}

extern "C" void Deallocate(void *ptr);
int GetMinimapPaletteFile(void);

int GetLevelMinimapScale(void);
extern "C" {
extern u8 gNumMinimapTileObjs;
extern u16 *gMinimapTileObjs;
extern s32 gRunningKuppaScript;
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

int dMap_c::InitResources() {
    u16 *p;
    s32 i;

    G2S_SetBG3Priority(DMAP_BG3_PRIORITY);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf800,
                          GX_BG_CHARBASE_0x10000);
    G2S_BG3Mosaic(0);

    {
        int id1 = GetMinimapTilesFile();
        if (id1 != 0) {
            void *f1 = LoadFile(id1);
            DecompressLZ16(f1, G2S_GetBG3CharPtr());
            Deallocate(f1);
        }
    }

    {
        int id2 = GetMinimapPaletteFile();
        if (id2 != 0) {
            void *f2 = LoadFile(id2);
            GXS_BeginLoadBGExtPltt();
            GXS_LoadBGExtPltt(f2, DMAP_BG_EXT_PLTT_SLOT3, DMAP_BG_PLTT_BYTES);
            GXS_EndLoadBGExtPltt();
            GXS_LoadBGPltt(f2, 0, DMAP_BACKDROP_COLOR_BYTES);
            Deallocate(f2);
        }
    }

    p = gMinimapTileObjs;
    for (i = 0; i < gNumMinimapTileObjs; i++) {
        if (*p != 0) {
            void *f3 = LoadFile(*p);

            DecompressLZ16(f3, (char *)G2S_GetBG3ScrPtr() - i * sizeof(u16[DMAP_SCREEN_BLOCK_SIDE][DMAP_SCREEN_BLOCK_SIDE]));
            Deallocate(f3);
        }
        p++;
    }

    {
        if (!IsVsMode()) {
            UpdateLevelSpecific();
        }
    }

    gCurrentMinimapID = GetMinimapID(gPlayers[gLocalPlayerId], -1);

    if (gCurrentMinimapID >= 0) {
        if ((SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE && gCurrentSublevel != SUBLEVEL_MAIN_CASTLE &&
             gCurrentSublevel != SUBLEVEL_VS_MAIN && gCurrentSublevel != SUBLEVEL_MAIN_GARDEN) ||
            SublevelToLevel(gCurrentSublevel) == COURSE_TERESA_HOUSE ||
            (SublevelToLevel(gCurrentSublevel) == COURSE_EX_LUIGI && gCurrentSublevel == SUBLEVEL_EX_L_MAP) ||
            SublevelToLevel(gCurrentSublevel) == -1) {
            REG_DB_BG3CNT = (((DMAP_MAP_SCREEN_BASE_BLOCKS - gCurrentMinimapID) << 8) | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | (DMAP_BG3CNT_EXT_PLTT | DMAP_BG3CNT_CHAR_BASE)));
            mMapWidth = DMAP_BIG_MAP_WIDTH;
            mMapCenterOffset = DMAP_BIG_MAP_WIDTH / 2;

            if (SublevelToLevel(gCurrentSublevel) == COURSE_TERESA_HOUSE) {
                mMapOrigin.x = FX32_CONST(600);
                mMapOrigin.y = 0;
                mMapOrigin.z = FX32_CONST(100);
            } else if (SublevelToLevel(gCurrentSublevel) == COURSE_CASTLE && gCurrentSublevel != SUBLEVEL_MAIN_CASTLE &&
                       gCurrentSublevel != SUBLEVEL_VS_MAIN && gCurrentSublevel != SUBLEVEL_MAIN_GARDEN) {
                mMapOrigin.x = -FX32_CONST(700);
                mMapOrigin.y = 0;
                mMapOrigin.z = -FX32_CONST(700);
            } else {
                SublevelToLevel(gCurrentSublevel);
                mMapOrigin.x = 0;
                mMapOrigin.y = 0;
                mMapOrigin.z = 0;
            }
            mArrowType = DMAP_ARROW_FIXED_MAP;
        } else {
            REG_DB_BG3CNT = (((DMAP_MAP_SCREEN_BASE_BLOCKS - gCurrentMinimapID) << 8) | ((REG_DB_BG3CNT & DMAP_BG3CNT_KEEP) | DMAP_BG3CNT_CHAR_BASE));
            mMapWidth = DMAP_SMALL_MAP_WIDTH;
            mMapCenterOffset = DMAP_SMALL_MAP_WIDTH / 2;
            mMapOrigin.x = 0;
            mMapOrigin.y = 0;
            mMapOrigin.z = 0;
            mArrowType = DMAP_ARROW_ROTATING_MAP;
        }
        gSubScreenLayers |= DISPLAY_LAYER_BG3;
    } else {
        gSubScreenLayers &= ~DISPLAY_LAYER_BG3;
    }

    mTargetInvScale = GetMinimapScale(gCurrentMinimapID);

    if (IsGameMode(0) && (gSaveBlock.file.flags2 & FILE_FLAGS2_INTRO_DONE) == 0 &&
        !IsKuppaScriptRunning()) {
        mInvScale = mTargetInvScale << 1;
        mAngle = 0;
        mInIntroCutscene = 1;
    } else {
        mInvScale = mTargetInvScale;
        mInIntroCutscene = 0;
    }

    gVsExitingCourse = 0;
    mBgMatrixA = FX32_ONE;
    mBgMatrixB = 0;
    mBgMatrixC = 0;
    mBgMatrixD = FX32_ONE;
    mArrowMatrixA = FX32_ONE;
    mArrowMatrixB = 0;
    mArrowMatrixC = 0;
    mArrowMatrixD = FX32_ONE;
    mUnusedMapWord = 0;
    mArrowScale = FX32_CONST(1.0);
    mUnusedWord0 = 0;
    mUnusedWord1 = 0;
    mUnusedWord2 = 0;
    mUnusedWord3 = 0;

    mScale = GetLevelMinimapScale();
    mScale = ((mMapWidth) << 12) / (mScale) / DMAP_SCALE_DIVISOR;

    return 1;
}

void dMap_c::GetPosFromMinimapPos(Vector3 &minimapPos, Vector3 &center, fx32 scale, short angle,
                                  Vector3 &out) {
    Vector3 offset;
    Vec3_Sub(&offset, &minimapPos, &sMapScreenCenter);
    Vec3_DivScalarInPlace(&offset, scale);
    Vec3_RotateYAndTranslate(&out, &center, angle, &offset);
}

void dMap_c::GetPosOnMinimap(Vector3 *pos, Vector3 *center, fx32 scale, short angle, Vector3 *out) {
    Vector3 offset;
    Vec3_Sub(&offset, pos, center);
    Vec3_MulScalarInPlace(&offset, scale);
    Vec3_RotateYAndTranslate(out, &sMapScreenCenter, -angle, &offset);
}

dMap_c *dMap_c_classInit() {
    return new dMap_c();
}

extern "C" BaseSpawnInfo<dMap_c> g_profile_MAP = {
    dMap_c_classInit, 0x014f,
    0x014f,
};

OamAttr *OAM::MM_PLAYER_ICONS[17] = {
    &OAM::MM_MARIO_ICON,       OAM::MM_MARIO_L_CAP_ICON,  OAM::MM_MARIO_W_CAP_ICON,
    OAM::MM_MARIO_NO_CAP_ICON, OAM::MM_LUIGI_M_CAP_ICON,  &OAM::MM_LUIGI_ICON,
    OAM::MM_LUIGI_W_CAP_ICON,  OAM::MM_LUIGI_NO_CAP_ICON, OAM::MM_WARIO_M_CAP_ICON,
    OAM::MM_WARIO_L_CAP_ICON,  &OAM::MM_WARIO_ICON,       OAM::MM_WARIO_NO_CAP_ICON,
    OAM::MM_YOSHI_M_CAP_ICON,  OAM::MM_YOSHI_L_CAP_ICON,  OAM::MM_YOSHI_W_CAP_ICON,
    &OAM::MM_YOSHI_ICON,       &OAM::MM_LUIGI_ICON,
};
