#ifndef LINK_H
#define LINK_H

#include "types.h"

/* The wireless link's status word, gLinkStatusFlags. Its low byte holds
 * the error bits: 0x9f is what ClearLinkErrors clears and 0x9d what
 * callers test for a failed link. Above them sit status bits, among them
 * 0x2000, held while a link step waits for the other consoles. The
 * settings bytes each console posts are LinkSettings.h's.
 *
 * The names are coined; parameters are unnamed as in LinkSettings.h. */
/* The wireless link's status (gWirelessStatus, Wireless_GetStatus) and the mode
 * it is heading for (gWirelessTargetMode): Wireless_OnStartMP copies the target
 * into the status once the link runs, so the parent and child values are shared. */
#define WIRELESS_IDLE     0
#define WIRELESS_ERROR    1
#define WIRELESS_STARTING 2
#define WIRELESS_PARENT   3
#define WIRELESS_CHILD    4

/* The link mode (gLinkMode, Link_GetMode/Link_SetMode): which step Link_Step runs. */
#define LINK_MODE_LOCAL                0 /* no link, this console alone */
#define LINK_MODE_PARENT               1 /* Link_StepWireless, as the parent */
#define LINK_MODE_CHILD                2 /* Link_StepWireless, as a child */
#define LINK_MODE_DOWNLOAD_PLAY_PARENT 3 /* Link_StepDownloadPlayParent */

/* The link session's state (gSessionState, src/system/link/Session.cpp): the
 * index of the per-frame handler Session_Update runs. Session_Start begins at
 * SESSION_SEAT_POSTED_PLAYERS for a download-play parent and at
 * SESSION_RANK_PLAYERS otherwise; 0 is no session. */
#define SESSION_NONE                0
#define SESSION_SEAT_POSTED_PLAYERS 1 /* seat the players the parent posts */
#define SESSION_RANK_PLAYERS        3 /* rank the present slots until all have joined */
#define SESSION_WATCH_PEERS         4 /* in play: a peer that drops ends the session */
#define SESSION_SYNC_HOST_MASK      5 /* the host posts who is present, the others follow */
#define SESSION_CONNECTION_ERROR    6 /* Session_EndOnError: the session ended on an error */
/* gSessionDisconnectBits: who dropped, and why. */
#define SESSION_DISCONNECT_PLAYER_0     0x01 /* one bit per player slot */
#define SESSION_DISCONNECT_ALL_PLAYERS  0x0f
#define SESSION_DISCONNECT_COUNT_CHANGED 0x10 /* LINK_STATUS_PLAYERS_CHANGED */
#define SESSION_DISCONNECT_LOST         0x20 /* lost before play began, or a file read failed */
#define SESSION_DISCONNECT_LOST_MASK    0x30 /* the connection-lost screen, not the error one */
#define SESSION_DISCONNECT_ABORTED      0x40 /* gSessionAbortRequested */

/* gLinkStatusFlags (GetLinkStatus). */
#define LINK_STATUS_FAILED          0x0001 /* the link step timed out: back to local play */
#define LINK_STATUS_FRAME_MISMATCH  0x0002 /* a present player's frame count differs */
#define LINK_STATUS_PLAYERS_CHANGED 0x0004 /* download play: the child count changed */
#define LINK_STATUS_POSITION_DESYNC 0x0008 /* a LINK_BYTE_SYNC_POSITION mismatch */
#define LINK_STATUS_WINGS_DESYNC    0x0010 /* a LINK_BYTE_SYNC_WINGS mismatch */
#define LINK_STATUS_FILE_READ_FAILED 0x0080 /* Link_CheckFileResult: a file read failed */
#define LINK_STATUS_ERRORS          0x009d /* the bits Session_Update and RunMainLoop end on */
#define LINK_STATUS_CHANNEL_MASK    0x0f00 /* gLinkChannel << 8 */
#define LINK_STATUS_BUSY            0x2000 /* a link step waits for the others (the watchdog spares it) */
#define LINK_STATUS_RECEIVED        0x4000 /* this step's shared data arrived */
#define LINK_STATUS_SHARING         0x8000 /* data sharing has delivered a frame */

#ifdef __cplusplus
extern "C" {
#endif

u16 GetLinkStatus(u16); /* (mask) the bits of gLinkStatusFlags mask selects */
void ClearLinkErrors(void);

#ifdef __cplusplus
}
#endif

#endif
