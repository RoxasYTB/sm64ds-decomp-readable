#include "base_types.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/mb/mb_host_state.h"
#include "nitro/mb/mb_shared.h"
#include "nitro/mb/mb_child_block_header.h"

#define MB_BYTE_MASK         0xff
#define MB_HIGH_BYTE_MASK    0xff00
#define MB_PIECE_HEADER_SIZE 3
#define MB_REQ_HEADER_SIZE   2
#define MB_U16_HEADER_SIZE   3

typedef struct MBCommParentBlockHeader {
    u8 type;
    u8 pad1[1];
    u16 file_no;
    u16 seq_number;
} MBCommParentBlockHeader;

u8* MBi_SetRecvBufferFromChild(u8* source, u8* dst);
u8* MBi_MakeParentSendBuffer(MBCommParentBlockHeader* source, u8* dst);
int MBi_ReceiveRequestDataPiece(u8* a0, int idx);

int MBi_ReceiveRequestDataPiece(u8* a0, int idx)
{
    MB_CommPWork* g = pPwork;
    int piece = a0[2];
    int i = idx - 1;
    int count = g->common.req_data_piece_num;
    char* row = (char*)g->req_data_buf.data_buf;
    {
        int too_big = piece > count;
        row = row + (i << 5);
        if (too_big) {
            return 0;
        }
    }
    {
        int stride = g->common.req_data_piece_size;
        MI_CpuCopy8(a0 + MB_PIECE_HEADER_SIZE, row + (piece * stride), stride);
    }
    (g->req_data_buf.data_bmp)[i] |= 1u << piece;
    {
        int j;
        int found = 0;
        j = found;
        MB_CommPWork* g2 = pPwork;
        int n = g2->common.req_data_piece_num;
        if (n > 0) {
            u32 bits = g->req_data_buf.data_bmp[i];
            do {
                if ((1u << j) & bits) {
                    found++;
                    found &= MB_BYTE_MASK;
                }
                j = (j + 1) & MB_BYTE_MASK;
            } while (j < ((volatile MB_CommPWork*)g2)->common.req_data_piece_num);
        }
        return found == n;
    }
}

u8* MBi_MakeParentSendBuffer(MBCommParentBlockHeader* source, u8* dst)
{
    u8* pointer = dst;
    *pointer++ = source->type;
    switch (source->type) {
        case MB_COMM_TYPE_PARENT_DATA:
            *pointer++ = source->file_no;
            *pointer++ = (source->file_no & MB_HIGH_BYTE_MASK) >> 8;
            *pointer++ = source->seq_number;
            *pointer++ = (source->seq_number & MB_HIGH_BYTE_MASK) >> 8;
            break;
        case MB_COMM_TYPE_PARENT_SENDSTART:
        case MB_COMM_TYPE_PARENT_KICKREQ:
        case MB_COMM_TYPE_PARENT_DL_FILEINFO:
        case MB_COMM_TYPE_PARENT_BOOTREQ:
        case MB_COMM_TYPE_PARENT_MEMBER_FULL:
            break;
        default:
            return 0;
    }
    return pointer;
}

u8* MBi_SetRecvBufferFromChild(u8* source, u8* dst)
{
    MBCommChildBlockHeader* hd = (MBCommChildBlockHeader*)dst;
    u8* pointer;
    hd->type = source[0];
    switch (hd->type) {
        case MB_COMM_TYPE_CHILD_FILEREQ:
            pointer = source + MB_REQ_HEADER_SIZE;
            hd->u.req_data.piece = source[1];
            {
                MB_CommPWork* g = pPwork;
                if (hd->u.req_data.piece > g->common.req_data_piece_num) {
                    return 0;
                }
                MI_CpuCopy8(pointer, hd->u.req_data.data, g->common.req_data_piece_size);
                pointer = pointer + pPwork->common.req_data_piece_size;
            }
            break;

        case MB_COMM_TYPE_CHILD_ACCEPT_FILEINFO: {
            int low_bound = source[1];
            u16* p = (u16*)((int)&hd->u.data.req);
            pointer = source + MB_U16_HEADER_SIZE;
            hd->u.data.req = low_bound & MB_BYTE_MASK;
            *((u16*)((int)&hd->u.data.req)) = (*p) | ((source[2] << 8) & MB_HIGH_BYTE_MASK);
        } break;

        case MB_COMM_TYPE_CHILD_CONTINUE: {
            int low_bound = source[1];
            u16* p = &hd->u.data.req;
            hd->u.data.req = low_bound & MB_BYTE_MASK;
            {
                int hi = source[2];
                pointer = source + MB_U16_HEADER_SIZE;
                *p = (*p) | ((hi << 8) & MB_HIGH_BYTE_MASK);
            }
            MI_CpuCopy8(pointer, hd->u.data.reserved, pPwork->common.req_data_piece_size);
            pointer = pointer + pPwork->common.req_data_piece_size;
        } break;

        default:
            return 0;
    }

    return pointer;
}
