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

#ifdef __cplusplus
extern "C" {
#endif

u16 GetLinkStatus(u16); /* (mask) the bits of gLinkStatusFlags mask selects */
void ClearLinkErrors(void);

#ifdef __cplusplus
}
#endif

#endif
