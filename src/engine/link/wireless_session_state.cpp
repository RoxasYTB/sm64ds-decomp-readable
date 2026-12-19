#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/link/wireless_settings.h"
#include "engine/link/wireless_session.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_2d.h"
#include "audio/sound_ids.h"

#define SESSION_MAX_PLAYERS      4
#define SESSION_ICON_X           8
#define SESSION_ICON_Y           184
#define SESSION_ERROR_PLTT_SIZE  0x40

extern "C" {
u8 gSessionPlayerCount;
u8 gSessionAbortRequested;
u8 gSessionDisconnectBits;
u8 gSessionSlotPresent[4];
int sSessionUnusedWord;
s8 gSessionSlotRank[4];
int gSessionState;

extern void Link_SetMode(int v);
extern u8 gSoftResetDisabled;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern void *sConnectionErrorChars[];
extern void *sConnectionErrorScreens[];
extern void *sConnectionLostScreens[];
extern u8 sConnectionErrorPalette;
extern u8 gSessionActive;
extern int gSessionUnusedFlag;
extern u8 gLinkStarted;
extern u8 gSoundInitialized;
extern u8 gLinkedPlayerCount;
extern struct OamAttr *gLinkIconOamTable[];
extern void (*gSessionStateHandlers[])(void);

extern void Disable3dEngines(void);
extern void DecompressLZ16(const void *src, void *dst);
extern void SetBg1Offset(int a, int b);
extern void SetSubBg1Offset(int a, int b);
extern void TurnScreensBackOn(void);
extern void Sound_Update(void);
extern void Link_RunFrame(void);
extern void RunLinkErrorLoop(void);
extern int Link_PollHandshake(void);
extern void Link_ClearHandshakeLatch(void);
extern void Link_RaiseHandshakeFlag(void);
extern void Link_RequestDownloadPlayStop(void);
extern void Link_ReleaseDownloadPlayWait(void);
extern int Link_IsHost(void);
extern int Link_IsPlayerPresent(int i);
extern int Link_GetPostedPlayerCount(void);
extern s32 Link_GetSignalLevel(void);
extern void Session_EndOnError(void);
extern void Session_DrawStub(void);

int Session_Update(void) {
    void (*fn)(void);
    if (gSessionState != SESSION_NONE && gSessionState < SESSION_SYNC_HOST_MASK && GetLinkStatus(LINK_STATUS_ERRORS)) {
        if (GetLinkStatus(LINK_STATUS_PLAYERS_CHANGED)) {
            gSessionDisconnectBits |= SESSION_DISCONNECT_COUNT_CHANGED;
        } else if (GetLinkStatus(LINK_STATUS_FILE_READ_FAILED)) {
            gSessionDisconnectBits |= SESSION_DISCONNECT_LOST;
        } else {
            gSessionDisconnectBits |= SESSION_DISCONNECT_ALL_PLAYERS;
            if (gSessionState < SESSION_WATCH_PEERS)
                gSessionDisconnectBits |= SESSION_DISCONNECT_LOST;
        }
        Session_EndOnError();
    } else if (gSessionState >= SESSION_RANK_PLAYERS && gSessionState < SESSION_SYNC_HOST_MASK) {
        if (Link_IsPlayerPresent(0) == 0 || gSessionAbortRequested != 0) {
            gSessionDisconnectBits |= SESSION_DISCONNECT_PLAYER_0;
            if (gSessionState < SESSION_WATCH_PEERS)
                gSessionDisconnectBits |= SESSION_DISCONNECT_LOST;
            if (gSessionAbortRequested != 0)
                gSessionDisconnectBits |= SESSION_DISCONNECT_ABORTED;
            Session_EndOnError();
        }
    }
    fn = gSessionStateHandlers[gSessionState];
    if (fn != 0)
        fn();
    return 1;
}

void Session_SeatPostedPlayers(void) {
    int n = Link_GetPostedPlayerCount();
    int i;
    int j;
    for (i = 0; i < n; i++) {
        gSessionSlotPresent[i] = 1;
        gSessionSlotRank[i] = i;
    }
    for (j = n; j < SESSION_MAX_PLAYERS; j++) {
        gSessionSlotPresent[j] = 0;
        gSessionSlotRank[j] = -1;
    }
    gSessionPlayerCount = n;
}

void Session_GatherPresentPlayers(void) {
    int count;
    int i;
    signed char cnt;
    int k;
    unsigned char mask;

    GetLocalPlayerId();
    count = gLinkedPlayerCount;
    for (i = 0; i < count; i++) {
        if (Link_IsPlayerPresent(i))
            gSessionSlotPresent[i] = 1;
        else
            gSessionSlotPresent[1] = 0;
    }

    cnt = 0;
    mask = 0;
    for (k = 0; k < SESSION_MAX_PLAYERS; k++) {
        if (gSessionSlotPresent[k] != 0) {
            gSessionSlotRank[k] = cnt;
            cnt = cnt + 1;
            mask |= (1 << k);
        } else {
            gSessionSlotRank[k] = -1;
        }
    }

    gSessionPlayerCount = cnt;
    if (gSessionPlayerCount != Link_GetPostedPlayerCount())
        return;
    if (gSessionState != SESSION_NONE)
        gSessionState = SESSION_WATCH_PEERS;
    SetSessionPlayerMask(mask);
}

void Session_CheckPeersPresent(void) {
    int i;
    unsigned char *p = gSessionSlotPresent + 1;
    for (i = 1; i < SESSION_MAX_PLAYERS; i++) {
        if (*p != 0 && Link_IsPlayerPresent(i) == 0) {
            gSessionDisconnectBits |= 1 << i;
            Session_EndOnError();
        }
        p++;
    }
}

void Session_SyncHostPlayerMask(void) {
    if (Link_IsHost() != 0) {
        u8 flags = 0;
        int j;
        for (j = 0; j < SESSION_MAX_PLAYERS; j++) {
            if (Link_IsPlayerPresent(j) != 0)
                flags = (u8)(flags | (1 << j));
        }
        SetSessionPlayerMask(flags);
    }
    int i;
    for (i = 0; i < SESSION_MAX_PLAYERS; i++) {
        if (gSessionSlotPresent[i] != 0) {
            if (IsPlayerInSession(i) == 0) {
                gSessionDisconnectBits = (u8)(gSessionDisconnectBits | (1 << i));
                gSessionSlotPresent[i] = 0;
            }
        }
    }
    if (gSessionSlotPresent[0] == 0)
        return;
    if (gSessionSlotPresent[GetLocalPlayerId()] != 0)
        return;
    gSessionDisconnectBits |= SESSION_DISCONNECT_ALL_PLAYERS;
    Session_EndOnError();
}

void Session_Start(int arg) {
    int i;
    Link_SetMode(arg);
    ClearLinkErrors();
    for (i = 0; i < SESSION_MAX_PLAYERS; i++) {
        gSessionSlotPresent[i] = 0;
        gSessionSlotRank[i] = -1;
    }
    gSessionPlayerCount = 0;
    gSessionDisconnectBits = 0;
    if (arg == LINK_MODE_DOWNLOAD_PLAY_PARENT)
        gSessionState = SESSION_SEAT_POSTED_PLAYERS;
    else
        gSessionState = SESSION_RANK_PLAYERS;
    sSessionUnusedWord = 0;
    gSessionAbortRequested = 0;
    gSoftResetDisabled = 1;
}

void Session_Leave(void) {
    Link_SetMode(LINK_MODE_LOCAL);
    gSessionState = SESSION_NONE;
}

void Link_ReleaseDownloadPlayWait_Veneer(void) {
    Link_ReleaseDownloadPlayWait();
}

void Session_Stop(void) {
    Link_RequestDownloadPlayStop();
    gSessionState = SESSION_NONE;
    gSoftResetDisabled = 0;
}

void Session_RankPresentPlayers(void) {
    signed char acc;
    int i;
    unsigned char *src;
    signed char *dst;
    if (gSessionState == SESSION_NONE)
        return;
    acc = 0;
    src = gSessionSlotPresent;
    dst = gSessionSlotRank;
    i = 0;
    do {
        unsigned char b = *src;
        i++;
        src++;
        if (b != 0) {
            *dst = acc;
            acc = (acc + 1);
        } else {
            *dst = -1;
        }
        dst++;
    } while (i < SESSION_MAX_PLAYERS);
    gSessionPlayerCount = acc;
    gSessionDisconnectBits = 0;
    gSessionState = SESSION_WATCH_PEERS;
}

int Session_GetSlotOfRank(int val) {
    signed char i = 0;
    signed char *p = gSessionSlotRank;
    do {
        if (val == *p)
            return i;
        i = i + 1;
        p = p + 1;
    } while (i < SESSION_MAX_PLAYERS);
    return -1;
}

void Session_SeatLocalPlayers(int n) {
    int i;
    gSessionPlayerCount = n;
    for (i = 0; i < n; i++) {
        gSessionSlotRank[i] = i;
        gSessionSlotPresent[i] = 1;
    }
    for (i = n; i < SESSION_MAX_PLAYERS; i++) {
        gSessionSlotRank[i] = -1;
        gSessionSlotPresent[i] = 0;
    }
}

void Session_ArmHandshake(void) {
    Link_ClearHandshakeLatch();
    Link_RaiseHandshakeFlag();
}

int Session_IsHandshakeDone(void) {
    return Link_PollHandshake();
}

void Session_DrawLinkIcon(void) {
    if (gSessionState != SESSION_NONE) {
        struct OamAttr *oam = gLinkIconOamTable[Link_GetSignalLevel()];
        OAM::Render(false, oam, SESSION_ICON_X, SESSION_ICON_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    }
    Session_DrawStub();
}

void Session_DrawStub(void) {}
}

extern s32 GetLanguageIndexVS(void);
void ShowConnectionErrorScreen(void);

extern "C" void Session_EndOnError(void) {
    gSessionState = SESSION_CONNECTION_ERROR;
    if (gSessionActive == 0)
        return;
    Link_SetMode(LINK_MODE_LOCAL);
    ShowConnectionErrorScreen();
    gSessionUnusedFlag = 0;
    TurnScreensBackOn();
    if (gLinkStarted != 0 && gSoundInitialized != 0) {
        Sound_PlayBank2_2D(NCS_SE_BTL_CONNECT_ERROR);
        Sound::StopLoadedMusic_Layer1(4);
        Sound_Update();
    }
    Link_RunFrame();
    RunLinkErrorLoop();
}

void ShowConnectionErrorScreen(void) {
    void *p;

    gMainScreenLayers = 0;
    gSubScreenLayers = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);

    Disable3dEngines();
    GX::DisableAllBanks();
    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                     GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_BG1Mosaic(0);

    DecompressLZ16(sConnectionErrorChars[GetLanguageIndexVS()], G2_GetBG1CharPtr());
    DecompressLZ16(sConnectionErrorChars[GetLanguageIndexVS()], G2S_GetBG1CharPtr());

    GX_LoadBGPltt(&sConnectionErrorPalette, 0, SESSION_ERROR_PLTT_SIZE);
    GXS_LoadBGPltt(&sConnectionErrorPalette, 0, SESSION_ERROR_PLTT_SIZE);

    if (gSessionDisconnectBits & SESSION_DISCONNECT_LOST_MASK) {
        p = sConnectionLostScreens[GetLanguageIndexVS()];
    } else {
        p = sConnectionErrorScreens[GetLanguageIndexVS()];
    }
    DecompressLZ16(p, G2_GetBG1ScrPtr());
    DecompressLZ16(p, G2S_GetBG1ScrPtr());

    G2_SetBG1Priority(0);
    G2S_SetBG1Priority(0);
    SetBg1Offset(0, 0);
    SetSubBg1Offset(0, 0);

    gMainScreenLayers = DISPLAY_LAYER_BG1;
    gSubScreenLayers = DISPLAY_LAYER_BG1;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG1);
    GXS_SetVisiblePlane(DISPLAY_LAYER_BG1);
}
