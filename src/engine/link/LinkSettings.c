#include "LinkSettings.h"
#include "private/watchdog_alarm.h"

extern unsigned char gLinkStarted;
extern unsigned char gLinkedPlayerCount;
extern void Link_Step(void);
extern int Link_GetPresentPlayerCount(void);

u8 IsPlayerWarping(int player) {
    return (GetLinkByte(player, LINK_BYTE_PLAYER) & LINK_PLAYER_WARP_MASK) >>
           LINK_PLAYER_WARP_SHIFT;
}

void WarpPlayer(int player, int destination) {
    int v;
    if (player != GetLocalPlayerId())
        return;
    v = GetLinkByte(player, LINK_BYTE_PLAYER);
    SetLinkByte(LINK_BYTE_PLAYER,
                (u8)((v & ~LINK_PLAYER_WARP_MASK) | (destination << LINK_PLAYER_WARP_SHIFT)));
}

void ClearPlayerWarp(int player) {
    int v;
    if (player != GetLocalPlayerId())
        return;
    v = GetLinkByte(player, LINK_BYTE_PLAYER);
    SetLinkByte(LINK_BYTE_PLAYER, (u8)(v & ~LINK_PLAYER_WARP_MASK));
}

u8 IsPlayerReady(int player) {
    return GetLinkByte(player, LINK_BYTE_PLAYER) & LINK_PLAYER_READY;
}

void SetLocalPlayerReady(void) {
    int v = GetLinkByte(GetLocalPlayerId(), LINK_BYTE_PLAYER);
    SetLinkByte(LINK_BYTE_PLAYER, (u8)(v | LINK_PLAYER_READY));
}

void ClearLocalPlayerReady(void) {
    int v = GetLinkByte(GetLocalPlayerId(), LINK_BYTE_PLAYER);
    SetLinkByte(LINK_BYTE_PLAYER, (u8)(v & ~LINK_PLAYER_READY));
}

u8 GetParentCourseIndex(void) {
    return GetLinkByte(0, LINK_BYTE_COURSE) & LINK_COURSE_INDEX_MASK;
}

void SetParentCourseIndex(u32 course) {
    int v;
    if (GetLocalPlayerId() != 0)
        return;
    v = GetLinkByte(0, LINK_BYTE_COURSE);
    SetLinkByte(LINK_BYTE_COURSE, (u8)(course | (v & ~LINK_COURSE_INDEX_MASK)));
}

u8 IsPlayerInSession(int player) {
    return (GetSessionPlayerMask() >> player) & 1;
}

u8 GetSessionPlayerMask(void) {
    return GetLinkByte(0, LINK_BYTE_SESSION) & LINK_SESSION_PLAYER_MASK;
}

void SetSessionPlayerMask(u32 mask) {
    int v;
    if (GetLocalPlayerId() != 0)
        return;
    v = GetLinkByte(0, LINK_BYTE_SESSION);
    SetLinkByte(LINK_BYTE_SESSION, (u8)(mask | (v & ~LINK_SESSION_PLAYER_MASK)));
}

u8 IsPlayerReadyForRematch(int player) {
    return GetLinkByte(player, LINK_BYTE_SESSION) & LINK_SESSION_REMATCH_READY;
}

void SetLocalPlayerReadyForRematch(void) {
    int v = GetLinkByte(GetLocalPlayerId(), LINK_BYTE_SESSION);
    SetLinkByte(LINK_BYTE_SESSION, (u8)(v | LINK_SESSION_REMATCH_READY));
}

void ClearLocalPlayerReadyForRematch(void) {
    int v = GetLinkByte(GetLocalPlayerId(), LINK_BYTE_SESSION);
    SetLinkByte(LINK_BYTE_SESSION, (u8)(v & ~LINK_SESSION_REMATCH_READY));
}

u8 IsGoSignalRaised(void) {
    return GetLinkByte(0, LINK_BYTE_SESSION) & LINK_SESSION_GO;
}

void RaiseGoSignal(void) {
    int v;
    if (GetLocalPlayerId() != 0)
        return;
    v = GetLinkByte(0, LINK_BYTE_SESSION);
    SetLinkByte(LINK_BYTE_SESSION, (u8)(v | LINK_SESSION_GO));
}

void ClearGoSignal(void) {
    int v;
    if (GetLocalPlayerId() != 0)
        return;
    v = GetLinkByte(0, LINK_BYTE_SESSION);
    SetLinkByte(LINK_BYTE_SESSION, (u8)(v & ~LINK_SESSION_GO));
}

u8 GetCourseSelectAction(void) {
    return GetLinkByte(0, LINK_BYTE_COURSE_ACTION) & LINK_COURSE_ACTION_MASK;
}

void SetCourseSelectAction(u32 action) {
    int v;
    if (GetLocalPlayerId() != 0)
        return;
    v = GetLinkByte(0, LINK_BYTE_COURSE_ACTION);
    SetLinkByte(LINK_BYTE_COURSE_ACTION, (u8)(action | (v & ~LINK_COURSE_ACTION_MASK)));
}

u8 GetControllerMode(int player) {
    return GetLinkByte(player, LINK_BYTE_CONTROLLER) & LINK_CONTROLLER_MODE_MASK;
}

void PostControllerMode(int player, u8 mode) {
    int v = GetLinkByte(player, LINK_BYTE_CONTROLLER);
    SetLinkByte(LINK_BYTE_CONTROLLER, (u8)(mode | (v & ~LINK_CONTROLLER_MODE_MASK)));
}

void Link_RunFrame(void) {
    unsigned char saved;
    if (gLinkStarted == 0)
        return;
    saved = Watchdog_Suspend(&gWatchdog);
    Link_Step();
    gLinkedPlayerCount = Link_GetPresentPlayerCount();
    Watchdog_ResetBase(&gWatchdog);
    Watchdog_SetSuspended(&gWatchdog, saved);
}
