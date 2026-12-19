#ifndef ARM9_A1FC0_FILE_SHARE_H
#define ARM9_A1FC0_FILE_SHARE_H

#include "nitro/fs/fs_internal_views.h"

#include "nitro/wm/wm_types.h"
#include "nitro/wbt/wbt_interface.h"

enum { FILE_SHARE_NODE_SIZE = 0xcc0 };

typedef struct WFSiFileList {
    struct WFSiFileList *next;

    WBTBlockInfoList info;

    FSFile file;
    int stat;

    int ref;

    int req_bitmap;

    int own_id;

    int rom_src;
    int rom_len;

    int ack_seq;

    int busy_page;

    int last_page;

    int page[3];
    unsigned char pad_0ac[0x14];
    unsigned char cache[3][0x400];
} WFSiFileList;

typedef struct WFSiMessage {
    unsigned int type : 4;
    unsigned int pck_h : 4;
    unsigned int flag : 24;
    unsigned int arg;
    unsigned char pck_l;
} WFSiMessage;

typedef struct WFSParentContext {
    unsigned char recv_msg[0x10][0xc];
    WFSiFileList list[3];
    WFSiFileList *free_list;
    WFSiFileList *alive_list;
    WFSiFileList *busy_list;

    int ack_bitmap;

    int sync_bitmap;

    int msg_busy;

    int all_bitmap;

    int busy_bitmap;

    int is_changing;
    int busy_count;

    int deny_bitmap;
    int new_packet_size;
} WFSParentContext;

typedef struct WFSChildContext {
    void *block_info_table[0x10];

    void *recv_buf_table[0x10];

    void *recv_buf_packet_bmp_table[0x10];

    unsigned char block_info[0x10][0x28];

    WMStatus status;

    void *recv_pkt_bmp_buf;
    int max_file_size;

    int block_id;
} WFSChildContext;

typedef struct WFSWork {
    int is_parent;           

    int send_idle;           
    int is_running;
    int state;               
    void (*state_func)(int);
    void *(*alloc_func)(void *arg, unsigned int size,
                        void *ptr); 
    void *alloc_arg;
    struct FSFile *target_file;     
    void *table;                    
    unsigned int table_size;
    int parent_packet_size; 
    int child_packet_size;
    unsigned short port;    
    unsigned char padding1[0xe];

    unsigned char send_buf[0x400] __attribute__((aligned(32)));
    union {
        WFSParentContext parent __attribute__((aligned(32)));
        WFSChildContext child __attribute__((aligned(32)));
    } context;
} WFSWork;

typedef char WFSiFileList_size_must_be_0xcc0[sizeof(WFSiFileList) == FILE_SHARE_NODE_SIZE ? 1 : -1];
typedef char WFSParentContext_size_must_be_0x2730[sizeof(WFSParentContext) == 0x2730 ? 1 : -1];
typedef char WFSChildContext_size_must_be_0xc7c[sizeof(WFSChildContext) == 0xc7c ? 1 : -1];
typedef char WFSiMessage_size_must_be_0xc[sizeof(WFSiMessage) == 0xc ? 1 : -1];
typedef char WFSWork_size_must_be_0x2b80[sizeof(WFSWork) == 0x2b80 ? 1 : -1];

extern WFSWork gWfsWork;

#define FILE_SHARE_WORK ((WFSWork *)&gWfsWork)

#endif
