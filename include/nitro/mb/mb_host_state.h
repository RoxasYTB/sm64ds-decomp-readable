#ifndef ARM9_A9DB8_MB_PARENT_H
#define ARM9_A9DB8_MB_PARENT_H
#include "base_types.h"
#include "nitro/mb/mb_internal_views.h"
#include "nitro/mb/mb_api.h"

typedef struct MbSegmentDesc {
    u32 recv_addr;
    u32 load_addr;
    u32 size;
    u32 target : 1;
    u32 rsv : 31;
} MbSegmentDesc;

typedef struct MbDownloadInfoHeader {
    u32 arm9EntryAddr;
    u32 arm7EntryAddr;
    u32 padding;
    MbSegmentDesc seg[3];
} MbDownloadInfoHeader;

typedef struct MB_BlockInfoTable {
    u32 seg_head_offset[3];
    u16 block_head[3];
    u16 block_num;
} MB_BlockInfoTable;

typedef struct MB_BlockInfo {
    u32 child_address;
    u32 size;
    u32 offset;
    u8 segment_no;
    u8 pad[3];
} MB_BlockInfo;

typedef struct MBDownloadFileInfo {
    MbDownloadInfoHeader header;
    u8 auth_code[136];
    u8 reserved[0x20];
} MBDownloadFileInfo;

typedef struct MbParentImage {
    MBDownloadFileInfo dl_fileinfo;
    MBGameInfo game_info;
    MB_BlockInfoTable blockinfo_table;

    MBGameRegistry* game_reg;
    u32* src_adr;
    u16 currentb;

    u16 nextb;
    u16 pollbmp;

    u16 gameinfo_child_bmp;

    u16 gameinfo_changed_bmp;
    u8 active;
    u8 update;
} MbParentImage;

typedef char MbParentImageSizeMustBe0x5c4[sizeof(MbParentImage) == 0x5c4 ? 1 : -1];

typedef struct MBCommRequestData {
    u32 ggid;
    MBUserInfo userinfo;
    u16 version;
    u8 fileid;
    u8 pad[3];
} MBCommRequestData;

typedef char MBCommRequestDataSizeMustBe0x20[sizeof(MBCommRequestData) == 0x20 ? 1 : -1];

typedef struct MbPieceRequestBuffer {
    u32 data_buf[15][0x20 / sizeof(u32)];
    u32 data_bmp[15];
} MbPieceRequestBuffer;

typedef struct MB_CommCommonWork {
    u32 sendbuf[0x400 / sizeof(u32)] __attribute__((aligned(32)));
    u32 recvbuf[0xf00 / sizeof(u32)] __attribute__((aligned(32)));

    MBUserInfo user;

    u16 isMbInitialized;

    int block_size_max;

    int req_data_piece_size;

    int req_data_piece_num;

    int start_mp_busy;
    u8 padding[0x1340 - 0x1328];
} MB_CommCommonWork;

typedef struct MB_CommPWork {
    MB_CommCommonWork common;

    MBUserInfo childUser[15];
    u16 childversion[15];

    u32 childggid[15];

    MBCommPStateCallback parent_callback;

    int p_comm_state[15];

    u8 file_num;
    u8 cur_fileid;
    s8 fileid_of_child[15];

    u8 child_num;
    u16 child_entry_bmp;
    MbPieceRequestBuffer req_data_buf;

    u16 req2child[15];
    MBUserInfo childUserBuf;
    MbParentImage fileinfo[16];
} MB_CommPWork;

#ifdef __cplusplus
extern "C" {
#endif

extern MB_CommCommonWork* s_mb_context;

int MBi_get_blockinfo(MB_BlockInfo*, MB_BlockInfoTable*, u32, MbDownloadInfoHeader*);

void MBi_CommParentCallback(u16, void*);

#ifdef __cplusplus
}
#endif
#define pPwork ((MB_CommPWork *)s_mb_context)

#endif
