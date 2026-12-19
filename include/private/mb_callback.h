#ifndef MB_CALLBACK_H
#define MB_CALLBACK_H

/* mb_private.h: the codes MB_WmBase.c hands to WmWork.userCallback (callback(code, arg)) for a
 * WM event: MBi_ParentCallback and MBi_ChildCallback translate the WM api id and state code
 * into one of these. The parent side is MBi_CommParentCallback (MB_Parent.c). */
#define MB_CALLBACK_CHILD_CONNECTED 0
#define MB_CALLBACK_CHILD_DISCONNECTED 1
#define MB_CALLBACK_MP_PARENT_SENT 2        /* the parent's SET_MP_DATA succeeded */
#define MB_CALLBACK_MP_PARENT_RECV 3
#define MB_CALLBACK_PARENT_FOUND 4          /* a scan found a parent */
#define MB_CALLBACK_PARENT_NOT_FOUND 5
#define MB_CALLBACK_CONNECTED_TO_PARENT 6
#define MB_CALLBACK_MP_CHILD_SENT 8         /* the child's SET_MP_DATA succeeded */
#define MB_CALLBACK_MP_CHILD_RECV 9         /* a PORT_RECV */
#define MB_CALLBACK_DISCONNECTED_FROM_PARENT 0xa
#define MB_CALLBACK_CONNECT_FAILED 0xb
#define MB_CALLBACK_END_COMPLETE 0x11
#define MB_CALLBACK_MP_CHILD_SEND_FAILED 0x12   /* the child's SET_MP_DATA failed, not by a timeout */
#define MB_CALLBACK_MP_PARENT_SEND_FAILED 0x13  /* the parent's SET_MP_DATA failed, queue not full */
#define MB_CALLBACK_INIT_COMPLETE 0x15
#define MB_CALLBACK_MP_SEND_ENABLE 0x19         /* the next MP send may start */
#define MB_CALLBACK_BEACON_SENT 0x1c
#define MB_CALLBACK_BEACON_RECV 0x1d
#define MB_CALLBACK_DISASSOCIATED 0x1f
#define MB_CALLBACK_REASSOCIATED 0x20
#define MB_CALLBACK_AUTHENTICATED 0x21
#define MB_CALLBACK_MP_CHILD_SEND_TIMEOUT 0x29  /* the child's SET_MP_DATA timed out */
#define MB_CALLBACK_MP_PARENT_QUEUE_FULL 0x2a   /* the parent's send queue was full */
#define MB_CALLBACK_API_ERROR 0xff              /* {apiid, errcode} of a failed WM call (MBi_CheckWmErrcode) */
#define MB_CALLBACK_ERROR 0x100

#endif
