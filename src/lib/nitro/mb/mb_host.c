#include "base_types.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/mb/mb_host_state.h"
#include "nitro/mb/mb_child_block_header.h"
#include "nitro/mb/mb_shared.h"
#include "nitro/mb/mb_callbacks.h"
#include "nitro/wm/wm_internal_views.h"
#include "nitro/wm/wm_functions.h"

#define MB_AID_LIMIT      16
#define MB_MSG_LEN_NONE   0xffff
#define MB_CHILD_REQ_HEADER_SIZE 2

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define WM_NUM_MAX_CHILD 15
#define MB_MAX_FILE 16
#define MB_GAMEINFO_CHILD_FLAG(__child_aid__) (1 << (__child_aid__))

#define MB_SEND_THRESHOLD 2

typedef struct {
    u8 type;
    u8 pad1[1];
    u16 file_no;
    u16 seq_number;
} MBCommParentBlockHeader;

extern u8* MBi_SetRecvBufferFromChild(u8* src, u8* dst);
extern u8* MBi_MakeParentSendBuffer(MBCommParentBlockHeader* hdr, u8* buf);
extern int MBi_ReceiveRequestDataPiece(u8* hdr, int aid);
extern void MB_SendGameInfoBeacon(void);
extern void MB_UpdateGameInfoMember(char* self, void* src, u32 flags, int s);
extern int MBi_GetParentMaxSize(void);

static void MBi_CommChangeParentState(u16 child_entry, int state, void* argument);
static void MBi_CommChangeParentStateCallbackOnly(u16 child_entry, int state, void* argument);
static void MBi_CommParentRecvDataPerChild(void* argument, u16 child_entry);
static void MBi_CommParentRecvData(void* argument);
static int MBi_CommParentSendMsg(u8 type, u16 pollbmp);
static int MBi_CommParentSendDLFileInfo(void);
static int MBi_CommParentSendBlock(void);
static int MBi_CommParentSendData(void);
static void MBi_calc_sendblock(u8 file_id);
static u16 MBi_calc_nextsendblock(u16 next_block, u16 next_req);

static inline u16 max(u16 a, u16 b);
static BOOL is_child_aid_valid(u16 child_aid);
static void MBi_CommCallParentError(u16 aid, u16 errcode);

void MB_CommSetParentStateCallback(MBCommPStateCallback callback)
{
    OSIntrMode saved_irq;

    saved_irq = OS_DisableInterrupts();
    pPwork->parent_callback = callback;

    OS_RestoreInterrupts(saved_irq);
}

int MB_CommGetParentState(u16 child_aid)
{
    if (pPwork && is_child_aid_valid(child_aid)) {
        return pPwork->p_comm_state[child_aid - 1];
    }

    return 0;
}

const MBUserInfo* MB_CommGetChildUser(u16 child_aid)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();

    if (pPwork && is_child_aid_valid(child_aid)) {
        MI_CpuCopy8(&pPwork->childUser[child_aid - 1], &pPwork->childUserBuf, sizeof(MBUserInfo));
        OS_RestoreInterrupts(saved_irq);
        return &pPwork->childUserBuf;
    }

    OS_RestoreInterrupts(saved_irq);
    return NULL;
}

u8 MB_CommGetChildrenNumber(void)
{
    if (pPwork) {
        return pPwork->child_num;
    }

    return 0;
}

BOOL MB_CommIsBootable(u16 child_aid)
{
    if (pPwork && is_child_aid_valid(child_aid)) {
        if (pPwork->p_comm_state[child_aid - 1] == MB_COMM_PSTATE_SEND_COMPLETE) {
            return TRUE;
        }
    }

    return FALSE;
}

BOOL MB_CommResponseRequest(u16 child_aid, MBCommResponseRequestType ack_type)
{
    u16 req;
    int state;
    OSIntrMode saved_irq;

    saved_irq = OS_DisableInterrupts();

    switch (ack_type) {
        case MB_COMM_RESPONSE_REQUEST_KICK:
            state = MB_COMM_PSTATE_REQUESTED;
            req = MB_COMM_USER_REQ_KICK;
            break;
        case MB_COMM_RESPONSE_REQUEST_ACCEPT:
            state = MB_COMM_PSTATE_REQUESTED;
            req = MB_COMM_USER_REQ_ACCEPT;
            break;
        case MB_COMM_RESPONSE_REQUEST_DOWNLOAD:
            state = MB_COMM_PSTATE_WAIT_TO_SEND;
            req = MB_COMM_USER_REQ_SEND_START;
            break;
        case MB_COMM_RESPONSE_REQUEST_BOOT:
            state = MB_COMM_PSTATE_SEND_COMPLETE;
            req = MB_COMM_USER_REQ_BOOT;
            break;
        default:
            OS_RestoreInterrupts(saved_irq);
            return FALSE;
    }

    if (pPwork && is_child_aid_valid(child_aid)) {
        if (pPwork->p_comm_state[child_aid - 1] == state) {
            pPwork->req2child[child_aid - 1] = req;
            OS_RestoreInterrupts(saved_irq);
            return TRUE;
        }
    }

    OS_RestoreInterrupts(saved_irq);
    return FALSE;
}

static void MBi_CommChangeParentState(u16 child_entry, int state, void* argument)
{
    if (is_child_aid_valid(child_entry)) {
        pPwork->p_comm_state[child_entry - 1] = state;
    }

    MBi_CommChangeParentStateCallbackOnly(child_entry, state, argument);
}

static void MBi_CommChangeParentStateCallbackOnly(u16 child_entry, int state, void* argument)
{
    if (pPwork->parent_callback) {
        (*pPwork->parent_callback)(child_entry, state, argument);
    }
}

void MBi_CommParentCallback(u16 type, void* argument)
{
    switch (type) {
        case MB_CALLBACK_INIT_COMPLETE:
            MBi_CommChangeParentState(0, MB_COMM_PSTATE_INIT_COMPLETE, argument);
            break;
        case MB_CALLBACK_END_COMPLETE:
            MBi_CommChangeParentState(0, MB_COMM_PSTATE_END, NULL);
            break;
        case MB_CALLBACK_CHILD_CONNECTED: {
            WmParentStartedArg* sparg = argument;

            if (sparg->aid == 0)
                break;

            if (sparg->aid >= MB_AID_LIMIT) {
                break;
            }

            MBi_CommChangeParentState(sparg->aid, MB_COMM_PSTATE_CONNECTED, argument);
        } break;
        case MB_CALLBACK_CHILD_DISCONNECTED: {
            WmParentStartedArg* sparg = argument;

            if (sparg->aid == 0)
                break;

            if (sparg->aid >= MB_AID_LIMIT) {
                break;
            }

            pPwork->childversion[sparg->aid - 1] = 0;
            MI_CpuClear8(&pPwork->childggid[sparg->aid - 1], sizeof(u32));
            MI_CpuClear8(&pPwork->childUser[sparg->aid - 1], sizeof(MBUserInfo));

            MI_CpuClear8(
                    pPwork->req_data_buf.data_buf[sparg->aid - 1],
                    (MBi_GetParentMaxSize() - MB_CHILD_REQ_HEADER_SIZE) * (MB_COMM_REQ_DATA_SIZE + 1)
                            / (MBi_GetParentMaxSize() - MB_CHILD_REQ_HEADER_SIZE)
            );
            pPwork->req_data_buf.data_bmp[sparg->aid - 1] = 0;

            if (pPwork->fileid_of_child[sparg->aid - 1] != -1) {
                u8 fileID = pPwork->fileid_of_child[sparg->aid - 1];
                u16 child_entry = sparg->aid;

                pPwork->fileinfo[fileID].gameinfo_child_bmp &= ~(MB_GAMEINFO_CHILD_FLAG(child_entry));
                pPwork->fileinfo[fileID].gameinfo_changed_bmp |= MB_GAMEINFO_CHILD_FLAG(child_entry);
                pPwork->fileid_of_child[child_entry - 1] = -1;
                pPwork->fileinfo[fileID].pollbmp &= ~(0x0001 << (child_entry));
            }

            if (pPwork->child_entry_bmp & (0x0001 << (sparg->aid))) {
                pPwork->child_num--;
                pPwork->child_entry_bmp &= ~(0x0001 << (sparg->aid));
            }

            if (pPwork->p_comm_state[sparg->aid - 1] == MB_COMM_PSTATE_BOOT_REQUEST) {
                MBi_CommChangeParentState(sparg->aid, MB_COMM_PSTATE_BOOT_STARTABLE, NULL);
            }

            MBi_CommChangeParentState(sparg->aid, MB_COMM_PSTATE_DISCONNECTED, argument);
            pPwork->p_comm_state[sparg->aid - 1] = MB_COMM_PSTATE_NONE;
        } break;
        case MB_CALLBACK_MP_PARENT_RECV:
            MBi_CommParentRecvData(argument);
            break;
        case MB_CALLBACK_MP_SEND_ENABLE:
            MBi_CommParentSendData();
            break;
        case MB_CALLBACK_BEACON_SENT: {
            u8 index;

            for (index = 0; index < MB_MAX_FILE; index++) {
                if (pPwork->fileinfo[index].active && pPwork->fileinfo[index].gameinfo_changed_bmp) {
                    MB_UpdateGameInfoMember(
                            (char*)&pPwork->fileinfo[index].game_info,
                            &pPwork->childUser[0],
                            pPwork->fileinfo[index].gameinfo_child_bmp,
                            pPwork->fileinfo[index].gameinfo_changed_bmp
                    );

                    pPwork->fileinfo[index].gameinfo_changed_bmp = 0;
                }
            }
        }

            MB_SendGameInfoBeacon();
            break;

        case MB_CALLBACK_API_ERROR: {
            u16 apiid, errcode;

            apiid = ((u16*)argument)[0];
            errcode = ((u16*)argument)[1];

            switch (errcode) {
                case WM_ERRCODE_INVALID_PARAM:
                case WM_ERRCODE_FAILED:
                case WM_ERRCODE_WM_DISABLE:
                case WM_ERRCODE_NO_DATASET:
                case WM_ERRCODE_FIFO_ERROR:
                case WM_ERRCODE_TIMEOUT:
                    MBi_CommCallParentError(0, MB_ERRCODE_FATAL);
                    break;
                case WM_ERRCODE_OPERATING:
                case WM_ERRCODE_ILLEGAL_STATE:
                case WM_ERRCODE_NO_CHILD:
                case WM_ERRCODE_OVER_MAX_ENTRY:
                case WM_ERRCODE_NO_ENTRY:
                case WM_ERRCODE_INVALID_POLLBITMAP:
                case WM_ERRCODE_NO_DATA:
                case WM_ERRCODE_SEND_QUEUE_FULL:
                case WM_ERRCODE_SEND_FAILED:
                default:
                    MBi_CommCallParentError(0, MB_ERRCODE_WM_FAILURE);
                    break;
            }
        } break;
        case MB_CALLBACK_ERROR: {
            WMCallback* p_wmcb = argument;
            switch (p_wmcb->apiid) {
                case WM_APIID_INITIALIZE:
                case WM_APIID_SET_LIFETIME:
                case WM_APIID_SET_P_PARAM:
                case WM_APIID_SET_BEACON_IND:
                case WM_APIID_START_PARENT:
                case WM_APIID_START_MP:
                case WM_APIID_SET_MP_DATA:
                case WM_APIID_START_DCF:
                case WM_APIID_SET_DCF_DATA:
                case WM_APIID_DISCONNECT:
                case WM_APIID_START_KS:
                    MBi_CommCallParentError(0, MB_ERRCODE_FATAL);
                    break;
                case WM_APIID_RESET:
                case WM_APIID_END:
                default:
                    MBi_CommCallParentError(0, MB_ERRCODE_WM_FAILURE);
                    break;
            }
        } break;
    }

    if (type == MB_CALLBACK_END_COMPLETE) {
        volatile u32 fill = 0;
        MI_CpuFillFast(pPwork, fill, sizeof(MB_CommPWork));
        pPwork = NULL;
    }
}

static void MBi_CommParentRecvDataPerChild(void* argument, u16 child_entry)
{
    MBCommChildBlockHeader hd;
    int state;

    MBi_SetRecvBufferFromChild((u8*)&((WMMpRecvData*)argument)->cdata[0], (u8*)&hd);

    if (child_entry == 0 || child_entry > WM_NUM_MAX_CHILD) {
        return;
    }

    state = pPwork->p_comm_state[child_entry - 1];

    switch (hd.type) {
        case MB_COMM_TYPE_CHILD_FILEREQ: {
            if (state == MB_COMM_PSTATE_CONNECTED) {
                MBCommRequestData req_data;

                if (MBi_ReceiveRequestDataPiece((u8*)&hd, child_entry) == TRUE) {
                    MI_CpuCopy8(pPwork->req_data_buf.data_buf[child_entry - 1], &req_data, MB_COMM_REQ_DATA_SIZE);

                    pPwork->childggid[child_entry - 1] = req_data.ggid;
                    pPwork->childversion[child_entry - 1] = req_data.version;

                    MI_CpuCopy8(&req_data.userinfo, &pPwork->childUser[child_entry - 1], sizeof(MBUserInfo));

                    pPwork->childUser[child_entry - 1].player_no = child_entry;
                    MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_REQUESTED, &req_data.userinfo);
                }
            }

            if (state == MB_COMM_PSTATE_REQUESTED) {
                u8 index, entry_num = 0;
                u8 fileid = ((MBCommRequestData*)pPwork->req_data_buf.data_buf[child_entry - 1])->fileid;

                if (fileid >= MB_MAX_FILE || pPwork->fileinfo[fileid].active == 0
                    || pPwork->childggid[child_entry - 1] != pPwork->fileinfo[fileid].game_reg->ggid) {
                    pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_KICK;
                } else {
                    for (index = 0; index < WM_NUM_MAX_CHILD + 1; index++) {
                        if (pPwork->fileinfo[fileid].gameinfo_child_bmp & (0x0001 << index)) {
                            entry_num++;
                        }
                    }

                    if (entry_num >= pPwork->fileinfo[fileid].game_reg->maxPlayerNum) {
                        pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_NONE;
                        MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_MEMBER_FULL, NULL);
                        break;
                    }
                }

                switch (pPwork->req2child[child_entry - 1]) {
                    case MB_COMM_USER_REQ_ACCEPT: {
                        if (0 == (pPwork->child_entry_bmp & (0x0001 << (child_entry)))) {
                            pPwork->child_num++;
                            pPwork->child_entry_bmp |= (0x0001 << (child_entry));
                            pPwork->fileid_of_child[child_entry - 1] = fileid;

                            pPwork->fileinfo[fileid].gameinfo_child_bmp |= MB_GAMEINFO_CHILD_FLAG(child_entry);
                            pPwork->fileinfo[fileid].gameinfo_changed_bmp |= MB_GAMEINFO_CHILD_FLAG(child_entry);

                            pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_NONE;
                            MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_REQ_ACCEPTED, NULL);
                        }
                    } break;
                    case MB_COMM_USER_REQ_KICK:
                        pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_NONE;
                        MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_KICKED, NULL);
                        break;
                }
            }
        } break;
        case MB_COMM_TYPE_CHILD_ACCEPT_FILEINFO:
            if (state == MB_COMM_PSTATE_REQ_ACCEPTED) {
                MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_WAIT_TO_SEND, NULL);
            } else if (state == MB_COMM_PSTATE_WAIT_TO_SEND) {
                if (pPwork->req2child[child_entry - 1] == MB_COMM_USER_REQ_SEND_START) {
                    u8 file_no = pPwork->fileid_of_child[child_entry - 1];
                    pPwork->fileinfo[file_no].pollbmp |= (0x0001 << (child_entry));
                    pPwork->fileinfo[file_no].currentb = 0;
                    pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_NONE;
                    MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_SEND_PROCEED, NULL);
                }
            }
            break;
        case MB_COMM_TYPE_CHILD_CONTINUE:
            if (state == MB_COMM_PSTATE_SEND_PROCEED) {
                u8 fileid = pPwork->fileid_of_child[child_entry - 1];

                if (fileid == (u8)-1)
                    break;

                pPwork->fileinfo[fileid].nextb
                        = MBi_calc_nextsendblock(pPwork->fileinfo[fileid].nextb, hd.u.data.req);
            }
            break;
        case MB_COMM_TYPE_CHILD_STOPREQ:
            if (state == MB_COMM_PSTATE_SEND_PROCEED) {
                u8 fileid = pPwork->fileid_of_child[child_entry - 1];

                if (fileid == (u8)-1)
                    break;

                pPwork->fileinfo[fileid].pollbmp &= ~(0x0001 << (child_entry));

                MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_SEND_COMPLETE, NULL);
            } else if (state == MB_COMM_PSTATE_SEND_COMPLETE) {
                if (pPwork->req2child[child_entry - 1] == MB_COMM_USER_REQ_BOOT) {
                    pPwork->req2child[child_entry - 1] = MB_COMM_USER_REQ_NONE;
                    MBi_CommChangeParentState(child_entry, MB_COMM_PSTATE_BOOT_REQUEST, NULL);
                    break;
                }
            }
            break;
        case MB_COMM_TYPE_CHILD_BOOTREQ_ACCEPTED:
            if (state == MB_COMM_PSTATE_BOOT_REQUEST) {
                break;
            }
            break;
        default:
            break;
    }
}

static void MBi_CommParentRecvData(void* argument)
{
    WMMpRecvHeader* mp_header = argument;
    u16 index;
    WMMpRecvData* datap;

    for (index = 0; index < MB_MAX_FILE; index++) {
        if (pPwork->fileinfo[index].active)
            pPwork->fileinfo[index].nextb = 0;
    }

    for (index = 1; index <= WM_NUM_MAX_CHILD; ++index) {
        datap = WM_ReadMPData(mp_header, index);

        if (datap != NULL) {
            if (datap->length == MB_MSG_LEN_NONE) {
            } else if (datap->length != 0) {
                MBi_CommParentRecvDataPerChild(datap, index);
            }
        }
    }
}

static int MBi_CommParentSendMsg(u8 type, u16 pollbmp)
{
    MBCommParentBlockHeader hd;

    hd.type = type;

    MBi_MakeParentSendBuffer(&hd, (u8*)pPwork->common.sendbuf);
    return MBi_BlockHeaderEnd(MB_COMM_PARENT_HEADER_SIZE, pollbmp, pPwork->common.sendbuf);
}

static int MBi_CommParentSendDLFileInfo(void)
{
    MBCommParentBlockHeader hd;
    u8* databuf = ((u8*)pPwork->common.sendbuf) + MB_COMM_PARENT_HEADER_SIZE;
    u16 child_entry;
    u8 index, file_no;
    s8 candidate_file = -1;
    static s8 prev_fid = -1;
    u8 file_req_num[MB_MAX_FILE];
    u16 pollbmp = 0;

    MI_CpuClear8(&file_req_num[0], sizeof(u8) * MB_MAX_FILE);

    for (child_entry = 1; child_entry <= WM_NUM_MAX_CHILD; child_entry++) {
        if (pPwork->p_comm_state[child_entry - 1] == MB_COMM_PSTATE_REQ_ACCEPTED) {
            ++(file_req_num[pPwork->fileid_of_child[child_entry - 1]]);
        }
    }

    file_no = prev_fid;

    for (index = 0; index < MB_MAX_FILE; index++) {
        file_no = ((file_no + 1) % MB_MAX_FILE);

        if (pPwork->fileinfo[file_no].active && file_req_num[file_no] > 0) {
            candidate_file = file_no;
            break;
        }
    }

    if (candidate_file == -1)
        return MB_SENDFUNC_STATE_ERR;

    prev_fid = candidate_file;

    for (child_entry = 1; child_entry <= WM_NUM_MAX_CHILD; child_entry++) {
        if (pPwork->p_comm_state[child_entry - 1] == MB_COMM_PSTATE_REQ_ACCEPTED
            && pPwork->fileid_of_child[child_entry - 1] == candidate_file) {
            pollbmp |= (1 << child_entry);
        }
    }

    hd.type = MB_COMM_TYPE_PARENT_DL_FILEINFO;
    hd.file_no = candidate_file;

    databuf = MBi_MakeParentSendBuffer(&hd, (u8*)pPwork->common.sendbuf);
    if (databuf) {
        MI_CpuCopy8(&pPwork->fileinfo[candidate_file].dl_fileinfo, databuf, sizeof(MBDownloadFileInfo));
    }

    return MBi_BlockHeaderEnd(
            sizeof(MBDownloadFileInfo) + MB_COMM_PARENT_HEADER_SIZE, pollbmp, pPwork->common.sendbuf
    );
}

static int MBi_CommParentSendBlock(void)
{
    MBCommParentBlockHeader hd;
    u8* databuf;
    u8 index;
    MB_BlockInfo bi;

    if (pPwork->file_num == 0)
        return MB_SENDFUNC_STATE_ERR;

    for (index = 0; index < MB_MAX_FILE; index++) {
        pPwork->cur_fileid = ((pPwork->cur_fileid + 1) % MB_MAX_FILE);
        if (pPwork->fileinfo[pPwork->cur_fileid].active && pPwork->fileinfo[pPwork->cur_fileid].pollbmp) {
            break;
        }
    }

    if (index == MB_MAX_FILE) {
        return MB_SENDFUNC_STATE_ERR;
    }

    MBi_calc_sendblock(pPwork->cur_fileid);

    if (!MBi_get_blockinfo(
                &bi,
                &pPwork->fileinfo[pPwork->cur_fileid].blockinfo_table,
                pPwork->fileinfo[pPwork->cur_fileid].currentb,
                &pPwork->fileinfo[pPwork->cur_fileid].dl_fileinfo.header
        )) {
        return MB_SENDFUNC_STATE_ERR;
    }

    bi.offset += (u32)pPwork->fileinfo[pPwork->cur_fileid].src_adr;

    hd.type = MB_COMM_TYPE_PARENT_DATA;
    hd.file_no = pPwork->cur_fileid;
    hd.seq_number = pPwork->fileinfo[pPwork->cur_fileid].currentb;

    databuf = MBi_MakeParentSendBuffer(&hd, (u8*)pPwork->common.sendbuf);
    MI_CpuCopy8((void*)bi.offset, databuf, bi.size);

    return MBi_BlockHeaderEnd(
            (bi.size + MB_COMM_PARENT_HEADER_SIZE),
            pPwork->fileinfo[pPwork->cur_fileid].pollbmp,
            pPwork->common.sendbuf
    );
}

static int MBi_CommParentSendData(void)
{
    struct bitmap {
        u16 connected_bits;
        u16 req;
        u16 kick_flag;
        u16 boot_flag;
        u16 memory_full;
    };
    struct bitmap block_bits;
    u16 child_entry;
    int errcode;

    {
        volatile u16 fill = 0;
        MI_CpuFill16(&block_bits, fill, sizeof(struct bitmap));
    }

    for (child_entry = 1; child_entry <= WM_NUM_MAX_CHILD; child_entry++) {
        switch (pPwork->p_comm_state[child_entry - 1]) {
            case MB_COMM_PSTATE_CONNECTED:
                block_bits.connected_bits |= (1 << child_entry);
                break;
            case MB_COMM_PSTATE_REQ_ACCEPTED:
                block_bits.req |= (1 << child_entry);
                break;
            case MB_COMM_PSTATE_KICKED:
                block_bits.kick_flag |= (1 << child_entry);
                break;
            case MB_COMM_PSTATE_SEND_PROCEED:
                break;
            case MB_COMM_PSTATE_BOOT_REQUEST:
                block_bits.boot_flag |= (1 << child_entry);
                break;
            case MB_COMM_PSTATE_MEMBER_FULL:
                block_bits.memory_full |= (1 << child_entry);
                break;
            default:
                break;
        }
    }

    if (block_bits.boot_flag) {
        errcode = MBi_CommParentSendMsg(MB_COMM_TYPE_PARENT_BOOTREQ, block_bits.boot_flag);
    } else if (block_bits.connected_bits) {
        errcode = MBi_CommParentSendMsg(MB_COMM_TYPE_PARENT_SENDSTART, block_bits.connected_bits);
    } else if (block_bits.memory_full) {
        errcode = MBi_CommParentSendMsg(MB_COMM_TYPE_PARENT_MEMBER_FULL, block_bits.memory_full);
    } else if (block_bits.kick_flag) {
        errcode = MBi_CommParentSendMsg(MB_COMM_TYPE_PARENT_KICKREQ, block_bits.kick_flag);
    } else if (block_bits.req) {
        errcode = MBi_CommParentSendDLFileInfo();
    } else {
        errcode = MBi_CommParentSendBlock();
    }

    if (MB_SENDFUNC_STATE_ERR == errcode) {
        errcode = MBi_CommParentSendMsg(MB_COMM_TYPE_DUMMY, MB_MSG_LEN_NONE);
    }

    return errcode;
}

static void MBi_calc_sendblock(u8 file_id)
{
    if (pPwork->fileinfo[file_id].active && pPwork->fileinfo[file_id].pollbmp) {
        if (pPwork->fileinfo[file_id].nextb <= pPwork->fileinfo[file_id].currentb
            && pPwork->fileinfo[file_id].currentb <= pPwork->fileinfo[file_id].nextb + MB_SEND_THRESHOLD) {
            pPwork->fileinfo[file_id].currentb++;
        } else {
            pPwork->fileinfo[file_id].currentb = pPwork->fileinfo[file_id].nextb;
        }
    }
}

static u16 MBi_calc_nextsendblock(u16 next_block, u16 next_req)
{
    return max(next_req, next_block);
}

static inline u16 max(u16 a, u16 b)
{
    return (a > b) ? a : b;
}

static BOOL is_child_aid_valid(u16 child_aid)
{
    return (child_aid >= 1 && child_aid <= WM_NUM_MAX_CHILD) ? TRUE : FALSE;
}

static void MBi_CommCallParentError(u16 aid, u16 errcode)
{
    MBErrorStatus e_stat;
    e_stat.errcode = errcode;

    MBi_CommChangeParentStateCallbackOnly(aid, MB_COMM_PSTATE_ERROR, &e_stat);
}
