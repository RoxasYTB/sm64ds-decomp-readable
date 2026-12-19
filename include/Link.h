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

#ifdef __cplusplus
extern "C" {
#endif

u16 GetLinkStatus(u16); /* (mask) the bits of gLinkStatusFlags mask selects */
void ClearLinkErrors(void);

#ifdef __cplusplus
}
#endif

#endif
