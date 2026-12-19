//cpp
#include "types.h"
#include "Sound.h"
#include "LinkSettings.h"
#include "Link.h"
#include "OAM.h"
#include "OamAttr.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "GX.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/g2.h"
#include "sound_data.h"

#define SESSION_MAX_PLAYERS      4   /* consoles in a session */
#define SESSION_ICON_X           8   /* x of the link icon, px */
#define SESSION_ICON_Y           184 /* y of the link icon, px (8 above the bottom edge of the 192-row screen) */
#define SESSION_ERROR_PLTT_SIZE  0x40 /* bytes of sConnectionErrorPalette: 32 colors */

extern "C" {

/* The link session's state block: present slots, re-ranked slots, player count,
   disconnect bits, a second state word and the session state machine the
   per-frame dispatcher Session_Update calls through gSessionStateHandlers. */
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

/* The per-frame session check RunMainLoop runs. In states 1..4 a link
   error (gLinkStatusFlags bits 0x9d, GetLinkStatus) ends the session
   (Session_EndOnError). It sets disconnect bit 0x10 for error 4, 0x20 for
   error 0x80, else all four player bits, plus 0x20 before state 4. In
   states 3 and 4, losing the parent (slot 0) or the gSessionAbortRequested flag
   d_s_entry_methods.cpp raises ends it too: player bit 0, 0x20 before
   state 4, 0x40 for the flag. Then the current state's handler from
   gSessionStateHandlers runs. Always 1. */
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

/* Session state 1's per-frame handler (gSessionStateHandlers[1]): seat the
   players the parent posts (Link_GetPostedPlayerCount) in order, as Session_SeatLocalPlayers
   does for a local game. */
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

/* Session state 3's per-frame handler (gSessionStateHandlers[3]): mark the first
   gLinkedPlayerCount slots present if the link reports them (Link_IsPlayerPresent).
   An absent one clears slot 1, not its own slot, as the ROM does. Then
   rank the present slots, and once their count matches the player count
   the parent posts (Link_GetPostedPlayerCount) move to state 4 and post their mask
   (SetSessionPlayerMask). */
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

/* Session state 4's per-frame handler (gSessionStateHandlers[4]): a peer slot
   (1..3) that is seated but no longer present on the link (Link_IsPlayerPresent)
   gets its disconnect bit in gSessionDisconnectBits and ends the session
   (Session_EndOnError). */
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

/* Session state 5's per-frame handler (gSessionStateHandlers[5]). On the host
   (Link_IsHost), post a slot mask of the players present on the link
   (Link_IsPlayerPresent) through SetSessionPlayerMask. A present slot whose bit the
   posted mask (IsPlayerInSession) no longer has is dropped and gets its
   disconnect bit in gSessionDisconnectBits. If slot 0 is still present but this
   console's own slot (GetLocalPlayerId) is not, flag all four and end the
   session (Session_EndOnError). */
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

/* Start a session in link mode arg (Link_SetMode; d_s_entry_methods.cpp
   passes 0, 1 and 3, d_s_mb.cpp 2) and clear the link error bits
   (ClearLinkErrors). No slot is present yet and no disconnect bit is set.
   The session state gSessionState starts at 1 for mode 3 and at 3
   otherwise; gSessionStateHandlers holds the per-frame handler for each state,
   Session_Update calls it. The skip flag gSoftResetDisabled is raised. */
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

/* Leave the session: local link mode (Link_SetMode(LINK_MODE_LOCAL)) and session state
   0. dScEntry_c and dScStage_c call it once a disconnect is handled. */
void Session_Leave(void) {
    Link_SetMode(LINK_MODE_LOCAL);
    gSessionState = SESSION_NONE;
}

/* Link_ReleaseDownloadPlayWait_Veneer -- tail-call veneer to Link_ReleaseDownloadPlayWait:
 * ldr ip, [pc]; bx ip; then the target's address.
 */
void Link_ReleaseDownloadPlayWait_Veneer(void) {
    Link_ReleaseDownloadPlayWait();
}

/* Ask the mode-3 link step to wind down (Link_RequestDownloadPlayStop sets
   gDownloadPlayStopRequest, which Link_StepDownloadPlayParent reads), then
   clear the session state gSessionState and the skip flag gSoftResetDisabled. */
void Session_Stop(void) {
    Link_RequestDownloadPlayStop();
    gSessionState = SESSION_NONE;
    gSoftResetDisabled = 0;
}

/* Re-rank the present slots once a session is running: each present slot
   (gSessionSlotPresent) gets the next rank in gSessionSlotRank, an absent one -1.
   The count goes to gSessionPlayerCount, the disconnect bits gSessionDisconnectBits are
   cleared, and the session state gSessionState moves to 4. dScEntry_c
   calls it when the players are settled. */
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

/* The slot whose rank (gSessionSlotRank) is val, or -1. dScEntry_c uses it to
   map a player to its seat for the palette and score tables. */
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

/* Seat n players for a local game (SetNumPlayers): slots 0..n-1 are
   present (gSessionSlotPresent) and ranked in order (gSessionSlotRank), the rest
   absent with rank -1, and gSessionPlayerCount holds the count. */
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

/* Arm the link handshake: clear the passed latch gLinkHandshakePassed
   (Link_ClearHandshakeLatch), then raise flag 0x1000 in this console's input record
   (Link_RaiseHandshakeFlag), which every console sees in its copy of the four
   records. Session_IsHandshakeDone polls it. */
void Session_ArmHandshake(void) {
    Link_ClearHandshakeLatch();
    Link_RaiseHandshakeFlag();
}

/* Poll the link handshake Session_ArmHandshake armed (Link_PollHandshake): 1 once
   Link_StepWireless has seen flag 0x1000 in every present player's record. */
int Session_IsHandshakeDone(void) {
    return Link_PollHandshake();
}

/* If gSessionState is non-null, looks up an OamAttr* in a table indexed by
   Link_GetSignalLevel(), then calls OAM::Render(false, oam, 8, 0xb8, ...).
   Always calls empty stub Session_DrawStub at end. */
void Session_DrawLinkIcon(void) {
    if (gSessionState != SESSION_NONE) {
        struct OamAttr *oam = gLinkIconOamTable[Link_GetSignalLevel()];
        OAM::Render(false, oam, SESSION_ICON_X, SESSION_ICON_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
    }
    Session_DrawStub();
}

/* Empty. Session_DrawLinkIcon calls it after drawing the link icon, and
   RunLinkErrorLoop calls it too. */
void Session_DrawStub(void) {}
}

extern s32 GetLanguageIndexVS(void);
void ShowConnectionErrorScreen(void);

/* End the VS session on an error: session state gSessionState becomes SESSION_CONNECTION_ERROR (6),
   which dScEntry_c::HandlePlayerDisconnect reads as a connection error. If
   a session was running (gSessionActive, which d_s_entry_methods.cpp sets),
   drop to local link mode (Link_SetMode(LINK_MODE_LOCAL)), put the BG1 picture up on
   both screens (ShowConnectionErrorScreen), and with the link started (gLinkStarted)
   and gSoundInitialized set, play sound 0x123 and stop the loaded music.
   Link_RunFrame then runs one more link step with the watchdog held, and
   RunLinkErrorLoop follows. The state handlers Session_SyncHostPlayerMask
   and Session_CheckPeersPresent and the error checks in Session_Update call it after
   setting their disconnect bits in gSessionDisconnectBits. */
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

/* Put up the same language-indexed BG1 picture on both screens: hide every
   plane, map the VRAM banks, set engine A to graphics mode 1, load the
   characters, palette and one of two screen maps (gSessionDisconnectBits bits 4-5
   choose) on both engines, then show BG1 alone. */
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
