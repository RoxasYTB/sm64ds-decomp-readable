#ifndef LINK_SETTINGS_H
#define LINK_SETTINGS_H

#include "base_types.h"

#define LINK_BYTE_PLAYER        0x00
#define LINK_BYTE_COURSE        0x01
#define LINK_BYTE_SESSION       0x02
#define LINK_BYTE_COURSE_ACTION 0x03
#define LINK_BYTE_CONTROLLER    0x04

#define LINK_PLAYER_READY      0x08
#define LINK_PLAYER_WARP_MASK  0x70
#define LINK_PLAYER_WARP_SHIFT 4

#define LINK_COURSE_INDEX_MASK 0x07

#define LINK_SESSION_PLAYER_MASK   0x0f
#define LINK_SESSION_REMATCH_READY 0x10
#define LINK_SESSION_GO            0x20

#define LINK_COURSE_ACTION_MASK 0x03

#define LINK_CONTROLLER_MODE_MASK 0x03

#define LINK_BYTE_SYNC_POSITION 0x10
#define LINK_BYTE_SYNC_WINGS    0x10

#ifdef __cplusplus
extern "C" {
#endif

u8 GetLinkByte(int, int);
void SetLinkByte(int, int);
int GetLocalPlayerId(void);

u8 IsPlayerWarping(int);
void WarpPlayer(int, int);
void ClearPlayerWarp(int);
u8 IsPlayerReady(int);
void SetLocalPlayerReady(void);
void ClearLocalPlayerReady(void);

u8 GetParentCourseIndex(void);
void SetParentCourseIndex(u32);

u8 IsPlayerInSession(int);
u8 GetSessionPlayerMask(void);
void SetSessionPlayerMask(u32);
u8 IsPlayerReadyForRematch(int);
void SetLocalPlayerReadyForRematch(void);
void ClearLocalPlayerReadyForRematch(void);
u8 IsGoSignalRaised(void);
void RaiseGoSignal(void);
void ClearGoSignal(void);

u8 GetCourseSelectAction(void);
void SetCourseSelectAction(u32);

u8 GetControllerMode(int);
void PostControllerMode(int, u8);

void Link_RunFrame(void);
#ifdef __cplusplus
}
#endif

#endif
