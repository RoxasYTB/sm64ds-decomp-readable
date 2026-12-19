#ifndef LINK_H
#define LINK_H

#include "base_types.h"

#define WIRELESS_IDLE     0
#define WIRELESS_ERROR    1
#define WIRELESS_STARTING 2
#define WIRELESS_PARENT   3
#define WIRELESS_CHILD    4

#define LINK_MODE_LOCAL                0
#define LINK_MODE_PARENT               1
#define LINK_MODE_CHILD                2
#define LINK_MODE_DOWNLOAD_PLAY_PARENT 3

#define SESSION_NONE                0
#define SESSION_SEAT_POSTED_PLAYERS 1
#define SESSION_RANK_PLAYERS        3
#define SESSION_WATCH_PEERS         4
#define SESSION_SYNC_HOST_MASK      5
#define SESSION_CONNECTION_ERROR    6
#define SESSION_DISCONNECT_PLAYER_0     0x01
#define SESSION_DISCONNECT_ALL_PLAYERS  0x0f
#define SESSION_DISCONNECT_COUNT_CHANGED 0x10
#define SESSION_DISCONNECT_LOST         0x20
#define SESSION_DISCONNECT_LOST_MASK    0x30
#define SESSION_DISCONNECT_ABORTED      0x40

#define LINK_STATUS_FAILED          0x0001
#define LINK_STATUS_FRAME_MISMATCH  0x0002
#define LINK_STATUS_PLAYERS_CHANGED 0x0004
#define LINK_STATUS_POSITION_DESYNC 0x0008
#define LINK_STATUS_WINGS_DESYNC    0x0010
#define LINK_STATUS_FILE_READ_FAILED 0x0080
#define LINK_STATUS_ERRORS          0x009d
#define LINK_STATUS_CHANNEL_MASK    0x0f00
#define LINK_STATUS_BUSY            0x2000
#define LINK_STATUS_RECEIVED        0x4000
#define LINK_STATUS_SHARING         0x8000

struct TPData;

#ifdef __cplusplus
extern "C" {
#endif

u16 GetLinkStatus(u16);
void ClearLinkErrors(void);

void Link_Step(void);
int Link_GetMode(void);
int Link_GetPresentPlayerCount(void);
unsigned short Link_GetPlayerKeys(int);
struct TPData *Link_GetPlayerTouch(int);
void Link_SetLocalInputYaw(int);
int Link_IsLoadSignalRaised(void);
void Link_DropLoadRequest(void);
int Link_CheckFileResult(int);
int Link_HasFileReadFailed(void);
#ifdef __cplusplus
}
#endif

#endif
