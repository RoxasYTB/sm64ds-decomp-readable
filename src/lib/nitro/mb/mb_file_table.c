#include "base_types.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nitro/card/card_rom_read.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_archives.h"
#include "nitro/card/card_rom_header.h"
#include "nitro/mb/mb_internal_views.h"
#include "nitro/mb/mb_host_state.h"

#define MB_OWN_BINARY_MAX_SIZE (16 * 1024 * 1024)
#define MB_ROM_ARCHIVE_NAME_LEN 3
#define ROMHDR_CARD_CONTROL     0x60
#define MB_ROM_CTRL_BITS        0x00406000
#define MB_FILE_ID_NONE         0xff

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define ROM_HEADER_BYTES 0x160
#define MB_AUTHCODE_SIZE 136
#define MB_DL_SEGMENT_NUM 3
#define MB_MAX_FILE 16
#define MB_GAMEINFO_PARENT_FLAG 0x0001

#define HW_WRAM 0x037f8000

#define MB_LOAD_AREA_LO (HW_MAIN_MEM)
#define MB_LOAD_AREA_HI (HW_MAIN_MEM + 0x002c0000)
#define MB_ARM7_STATIC_RECV_BUFFER MB_LOAD_AREA_HI
#define MB_ARM7_STATIC_RECV_BUFFER_END (HW_MAIN_MEM + 0x00300000)
#define MB_ARM7_STATIC_RECV_BUFFER_SIZE (MB_ARM7_STATIC_RECV_BUFFER_END - MB_LOAD_AREA_HI)
#define MB_ARM7_STATIC_LOAD_AREA_HI (MB_LOAD_AREA_HI + MB_ARM7_STATIC_RECV_BUFFER_SIZE)
#define MB_ARM7_STATIC_LOAD_WRAM_MAX_SIZE (0x18000 - 0x1000)
#define MB_BSSDESC_ADDRESS (HW_MAIN_MEM + 0x003fe800)
#define MB_ROM_HEADER_ADDRESS HW_ROM_HEADER_BUF

#define MI_PROCESSOR_ARM9 0
#define MI_PROCESSOR_ARM7 1

typedef enum MbSegment {
    MB_SEG_ARM9STATIC = 0,
    MB_SEG_ARM7STATIC,
    MB_SEG_ROMHEADER
} MbSegment;

extern u8 gGameInfoSeqNoFixed;

extern BOOL MBi_IsStarted(void);
extern void MBi_MakeGameInfo(char* dest, MBGameRegistry* src, const void* parent);
extern void MB_AddGameInfo(MBGameInfo* new_game_info);

static inline u32 FS_GetPosition(FSFile* file_ptr)
{
    return file_ptr->prop.file.pos - file_ptr->prop.file.top;
}

const MbSegment MBi_defaultLoadSegList[MB_DL_SEGMENT_NUM] = {
    MB_SEG_ROMHEADER,
    MB_SEG_ARM9STATIC,
    MB_SEG_ARM7STATIC,
};

#define MB_SEGMENT_HEADER_MIN 0x4000
#define MB_SEGMENT_HEADER_MAX 0x8000

static const CARDRomRegion s_seg_header_default[] = {
    { 0x4000, 0x1000 },
    { 0x7000, 0x1000 },
    { 0, 0 },
};

static const CARDRomRegion* s_seg_header = s_seg_header_default;

typedef struct MBiSegmentHeaderInfo {
    u32 rom_source;
    u32 src_addr;
    u32 dst_addr;
    u32 len;
} MBiSegmentHeaderInfo;

static void
MBi_MakeDownloadFileInfo(MbDownloadInfoHeader* mbdl_file_infop, const void* buffer, const void* auth_code);
static void MBi_SetSegmentInfo(
        const RomHeaderImage* mb_rom_headerp,
        const MbSegment* load_seg_listp,
        MbSegmentDesc* segment,
        u32* child_recv_buff_addr
);
static void MBi_ReadSegmentHeader(const MBiSegmentHeaderInfo* p, u32 top, u32 bottom, BOOL is_clean);
static BOOL can_load_file(u8 segment_no, u32 recv_addr_value, u32 size);
BOOL MBi_MakeBlockInfoTable(MB_BlockInfoTable*, MbDownloadInfoHeader*);

u32 MB_GetSegmentLength(FSFile* file)
{
    enum {
        ROM_HEADER_SIZE_SMALL = 0x60
    };

    u8 rom[ROM_HEADER_SIZE_SMALL];
    const RomHeaderImage* p = NULL;

    if (file) {
        const u32 bak_pos = FS_GetPosition(file);

        if (FS_ReadFile(file, &rom, sizeof(rom)) >= sizeof(rom)) {
            p = (const RomHeaderImage*)rom;
        }

        FS_SeekFile(file, (int)bak_pos, FS_SEEK_SET);
    } else {
        p = (const RomHeaderImage*)HW_ROM_HEADER_BUF;
    }

    if (p) {
        return ROM_HEADER_BYTES + MB_AUTHCODE_SIZE + p->main.size + p->sub.size;
    }
    return 0;
}

BOOL MB_ReadSegment(FSFile* file, void* buffer, u32 len)
{
    BOOL result = FALSE;

    if (len >= ROM_HEADER_BYTES) {
        BOOL is_own_binary = FALSE;
        u32 rest = len;
        u8* dest = (u8*)buffer;
        u32 bak_pos;
        const RomHeaderImage* rom_ptr = (const RomHeaderImage*)buffer;
        FSFile own_bin[1];

        if (file) {
            bak_pos = FS_GetPosition(file);

            if (FS_ReadFile(file, buffer, ROM_HEADER_BYTES) < ROM_HEADER_BYTES)
                rest = 0;
        } else {
            RomHeaderImage* mem_rom = (RomHeaderImage*)HW_ROM_HEADER_BUF;

            is_own_binary = TRUE;
            rom_ptr = mem_rom;

            if (!mem_rom->own_size)
                mem_rom->own_size = MB_OWN_BINARY_MAX_SIZE;

            FS_InitFile(own_bin);
            FS_OpenFileDirect(
                    own_bin,
                    FS_FindArchive("rom", MB_ROM_ARCHIVE_NAME_LEN),
                    0,
                    (u32)(mem_rom->own_size + MB_AUTHCODE_SIZE),
                    (u32)~0
            );
            file = own_bin;
            bak_pos = FS_GetPosition(file);

            MI_CpuCopy8(mem_rom, dest, ROM_HEADER_BYTES);

            *(u32*)((u32)dest + ROMHDR_CARD_CONTROL) |= MB_ROM_CTRL_BITS;
        }

        if (rest >= ROM_HEADER_BYTES + rom_ptr->main.size + rom_ptr->sub.size) {
            dest += ROM_HEADER_BYTES, rest -= ROM_HEADER_BYTES;
            FS_SeekFile(file, (int)(bak_pos + rom_ptr->main_rom_offset), FS_SEEK_SET);
            FS_ReadFile(file, dest, (int)rom_ptr->main.size);
            dest += rom_ptr->main.size, rest -= rom_ptr->main.size;

            FS_SeekFile(file, (int)(bak_pos + rom_ptr->sub_rom_offset), FS_SEEK_SET);
            FS_ReadFile(file, dest, (int)rom_ptr->sub.size);
            dest += rom_ptr->sub.size, rest -= rom_ptr->sub.size;
        }

        if (rest >= MB_AUTHCODE_SIZE) {
            FS_SeekFile(file, (int)(bak_pos + rom_ptr->own_size), FS_SEEK_SET);
            FS_ReadFile(file, dest, MB_AUTHCODE_SIZE);
            result = TRUE;
        }

        FS_SeekFile(file, (int)bak_pos, FS_SEEK_SET);

        if (is_own_binary) {
            FS_CloseFile(own_bin);

            if (result) {
                const CARDRomRegion* p_header;
                MBiSegmentHeaderInfo info;
                info.rom_source = rom_ptr->main_rom_offset;
                p_header = s_seg_header;
                info.src_addr = rom_ptr->main.ram_address - rom_ptr->main_rom_offset;
                info.dst_addr = ((u32)buffer + ROM_HEADER_BYTES) - rom_ptr->main_rom_offset;
                info.len = len;

                MBi_ReadSegmentHeader(&info, MB_SEGMENT_HEADER_MIN, MB_SEGMENT_HEADER_MAX, TRUE);

                for (; p_header->length != 0; ++p_header) {
                    MBi_ReadSegmentHeader(
                            &info, p_header->offset, (u32)(p_header->offset + p_header->length), FALSE
                    );
                }
            }
        }

        if (result) {
            DC_FlushRange(buffer, len);
        }
    }

    return result;
}

static void MBi_ReadSegmentHeader(const MBiSegmentHeaderInfo* p, u32 top, u32 bottom, BOOL is_clean)
{
    if (top < MB_SEGMENT_HEADER_MIN)
        top = MB_SEGMENT_HEADER_MIN;

    if (bottom > MB_SEGMENT_HEADER_MAX)
        bottom = MB_SEGMENT_HEADER_MAX;

    if (top < p->rom_source)
        top = p->rom_source;

    if (bottom > p->rom_source + p->len)
        bottom = p->rom_source + p->len;

    if (top < bottom) {
        if (is_clean) {
            MI_CpuClear8((void*)(p->dst_addr + top), (u32)(bottom - top));
        } else {
            MI_CpuCopy8((const void*)(p->src_addr + top), (void*)(p->dst_addr + top), (u32)(bottom - top));
        }
    }
}

BOOL MB_RegisterFile(MBGameRegistry* game_reg, const void* buffer)
{
    MbDownloadInfoHeader* mdfi;
    u8 fileID;
    const u8* auth_code;
    OSIntrMode saved_irq;
    u8 index;

    auth_code = (const u8*)buffer + ROM_HEADER_BYTES + ((const RomHeaderImage*)buffer)->main.size
            + ((const RomHeaderImage*)buffer)->sub.size;
    fileID = MB_FILE_ID_NONE;

    saved_irq = OS_DisableInterrupts();

    if (!MBi_IsStarted()) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    if (pPwork->file_num + 1 > MB_MAX_FILE) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    for (index = 0; index < MB_MAX_FILE; index++) {
        if (pPwork->fileinfo[index].game_reg == game_reg) {
            OS_RestoreInterrupts(saved_irq);
            return FALSE;
        }
        if (pPwork->fileinfo[index].active == 0) {
            fileID = index;
            break;
        }
    }

    if (index == MB_MAX_FILE) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    pPwork->fileinfo[fileID].game_reg = game_reg;

    mdfi = &pPwork->fileinfo[fileID].dl_fileinfo.header;

    MBi_MakeDownloadFileInfo(mdfi, buffer, auth_code);

    if (FALSE == MBi_MakeBlockInfoTable(&pPwork->fileinfo[fileID].blockinfo_table, mdfi)) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    MBi_MakeGameInfo((char*)&pPwork->fileinfo[fileID].game_info, game_reg, &s_mb_context->user);
    pPwork->fileinfo[fileID].game_info.fileNo = fileID;

    MB_AddGameInfo(&pPwork->fileinfo[fileID].game_info);
    pPwork->fileinfo[fileID].game_info.seqNoFixed = gGameInfoSeqNoFixed++;
    pPwork->fileinfo[fileID].gameinfo_child_bmp = MB_GAMEINFO_PARENT_FLAG;
    pPwork->fileinfo[fileID].src_adr = (u32*)buffer;

    pPwork->fileinfo[fileID].active = 1;
    pPwork->file_num++;

    OS_RestoreInterrupts(saved_irq);

    return TRUE;
}

static void
MBi_MakeDownloadFileInfo(MbDownloadInfoHeader* mbdl_file_infop, const void* buffer, const void* auth_code)
{
    const RomHeaderImage* mb_rom_headerp;
    const MbSegment* load_seg_listp;
    MbSegmentDesc* segment;
    int seg_num;
    u32 child_recv_buff_addr = MB_ARM7_STATIC_RECV_BUFFER;

    mb_rom_headerp = (const RomHeaderImage*)buffer;

    mbdl_file_infop->arm9EntryAddr = mb_rom_headerp->main_entry_address;
    mbdl_file_infop->arm7EntryAddr = mb_rom_headerp->sub_entry_address;
    segment = mbdl_file_infop->seg;
    load_seg_listp = MBi_defaultLoadSegList;

    for (seg_num = 0; seg_num < MB_DL_SEGMENT_NUM; seg_num++) {
        MBi_SetSegmentInfo(mb_rom_headerp, load_seg_listp, segment, &child_recv_buff_addr);
        segment++;
        load_seg_listp++;
    }

    {
        MBDownloadFileInfo* p_mdfi = (MBDownloadFileInfo*)mbdl_file_infop;
        MI_CpuCopy8(auth_code, &p_mdfi->auth_code[0], MB_AUTHCODE_SIZE);
    }
}

static void MBi_SetSegmentInfo(
        const RomHeaderImage* mb_rom_headerp,
        const MbSegment* load_seg_listp,
        MbSegmentDesc* segment,
        u32* child_recv_buff_addr
)
{
    const RomStaticArea* rom_regp;

    switch (*load_seg_listp) {
        case MB_SEG_ARM9STATIC:
            rom_regp = &mb_rom_headerp->main;

            if ((rom_regp->ram_address >= MB_LOAD_AREA_LO) && (rom_regp->ram_address < MB_LOAD_AREA_HI)
                && ((rom_regp->ram_address + rom_regp->size) <= MB_LOAD_AREA_HI)) {
                segment->size = rom_regp->size;
                segment->load_addr = rom_regp->ram_address;

                segment->recv_addr = segment->load_addr;
                segment->target = MI_PROCESSOR_ARM9;
            } else {
                OS_Terminate();
            }
            break;

        case MB_SEG_ARM7STATIC: {
            BOOL has_error = FALSE;
            BOOL needs_reload = FALSE;
            u32 last_load_addr;

            rom_regp = &mb_rom_headerp->sub;
            last_load_addr = rom_regp->ram_address + rom_regp->size;

            if ((rom_regp->ram_address >= MB_LOAD_AREA_LO) && (rom_regp->ram_address < MB_BSSDESC_ADDRESS)) {
                if (last_load_addr <= MB_ARM7_STATIC_LOAD_AREA_HI) {
                } else if ((last_load_addr < MB_BSSDESC_ADDRESS)
                           && (rom_regp->size <= MB_ARM7_STATIC_RECV_BUFFER_SIZE)) {
                    needs_reload = TRUE;
                } else {
                    has_error = TRUE;
                }
            } else if ((rom_regp->ram_address >= HW_WRAM)
                       && (rom_regp->ram_address < HW_WRAM + MB_ARM7_STATIC_LOAD_WRAM_MAX_SIZE)) {
                if (last_load_addr <= (HW_WRAM + MB_ARM7_STATIC_LOAD_WRAM_MAX_SIZE)) {
                    needs_reload = TRUE;
                } else {
                    has_error = TRUE;
                }
            } else {
                has_error = TRUE;
            }

            if (has_error == TRUE) {
                OS_Terminate();
            }

            {
                segment->size = rom_regp->size;
                segment->load_addr = rom_regp->ram_address;

                if (!needs_reload) {
                    segment->recv_addr = segment->load_addr;
                } else {
                    segment->recv_addr = *child_recv_buff_addr;
                    *child_recv_buff_addr += segment->size;
                }
            }

            segment->target = MI_PROCESSOR_ARM7;
        } break;
        case MB_SEG_ROMHEADER:
            segment->size = ROM_HEADER_BYTES;
            segment->load_addr = (u32)MB_ROM_HEADER_ADDRESS;
            segment->recv_addr = segment->load_addr;
            segment->target = MI_PROCESSOR_ARM9;
            break;
    }
}

BOOL MBi_MakeBlockInfoTable(MB_BlockInfoTable* table, MbDownloadInfoHeader* mdfi)
{
    u16* seg_head_b = table->block_head;
    u32* seg_src = table->seg_head_offset;
    u8 index;
    u32 src_ofs = 0;

    if (!mdfi)
        return FALSE;

    for (index = 0; index < MB_DL_SEGMENT_NUM; ++index) {
        MbSegmentDesc* si = &mdfi->seg[index];
        seg_src[index] = src_ofs;
        src_ofs += si->size;
    }

    seg_head_b[0] = 0;

    for (index = 0; index < MB_DL_SEGMENT_NUM; ++index) {
        MbSegmentDesc* si = &mdfi->seg[index];
        u16 next_block_head
                = (u16)(seg_head_b[index] + (u16)((si->size + s_mb_context->block_size_max - 1) / s_mb_context->block_size_max));

        if (FALSE == can_load_file(index, si->load_addr, si->size)) {
            return FALSE;
        }

        if (index < MB_DL_SEGMENT_NUM - 1) {
            seg_head_b[index + 1] = next_block_head;
        } else {
            table->block_num = next_block_head;
        }
    }

    return TRUE;
}

BOOL MBi_get_blockinfo(MB_BlockInfo* bi, MB_BlockInfoTable* table, u32 block, MbDownloadInfoHeader* mdfi)
{
    s8 index;
    u32 seg_block, block_adr_offset;

    if (block >= table->block_num) {
        return FALSE;
    }

    for (index = MB_DL_SEGMENT_NUM - 1; index >= 0; index--) {
        if (block >= table->block_head[index]) {
            break;
        }
    }

    if (index < 0)
        return FALSE;

    seg_block = block - table->block_head[index];
    block_adr_offset = seg_block * s_mb_context->block_size_max;

    {
        MbSegmentDesc* si = &mdfi->seg[index];
        bi->size = si->size - block_adr_offset;

        if (bi->size > s_mb_context->block_size_max)
            bi->size = (u32)s_mb_context->block_size_max;

        bi->offset = (u32)(block_adr_offset + table->seg_head_offset[index]);
        bi->child_address = (u32)(block_adr_offset + (si->recv_addr));
        bi->segment_no = (u8)index;
    }

    return TRUE;
}

BOOL MBi_IsAbleToRecv(u8 segment_no, u32 recv_addr_value, u32 size)
{
    MbSegment segment_type;

    segment_type = MBi_defaultLoadSegList[segment_no];

    switch (segment_type) {
        case MB_SEG_ROMHEADER:
            if (recv_addr_value >= MB_ROM_HEADER_ADDRESS
                && recv_addr_value + size <= MB_ROM_HEADER_ADDRESS + ROM_HEADER_BYTES) {
                return TRUE;
            }
            break;
        case MB_SEG_ARM9STATIC:
            if (recv_addr_value >= MB_LOAD_AREA_LO && recv_addr_value + size <= MB_LOAD_AREA_HI) {
                return TRUE;
            }
            break;
        case MB_SEG_ARM7STATIC:
            if (recv_addr_value >= MB_ARM7_STATIC_RECV_BUFFER && recv_addr_value + size <= MB_ARM7_STATIC_RECV_BUFFER_END) {
                return TRUE;
            } else if (recv_addr_value >= MB_LOAD_AREA_LO && recv_addr_value + size <= MB_ARM7_STATIC_RECV_BUFFER_END) {
                return TRUE;
            }
            break;
        default:
            return FALSE;
    }

    return FALSE;
}

static BOOL can_load_file(u8 segment_no, u32 recv_addr_value, u32 size)
{
    MbSegment segment_type;

    segment_type = MBi_defaultLoadSegList[segment_no];

    switch (segment_type) {
        case MB_SEG_ROMHEADER:
        case MB_SEG_ARM9STATIC:
            return MBi_IsAbleToRecv(segment_no, recv_addr_value, size);
        case MB_SEG_ARM7STATIC:
            if (recv_addr_value >= MB_LOAD_AREA_LO && recv_addr_value < MB_BSSDESC_ADDRESS) {
                u32 end_addr = recv_addr_value + size;

                if (MB_ARM7_STATIC_RECV_BUFFER_END > recv_addr_value && MB_ARM7_STATIC_RECV_BUFFER_END < end_addr) {
                    return FALSE;
                } else if (end_addr <= MB_ARM7_STATIC_LOAD_AREA_HI) {
                    return TRUE;
                } else if (end_addr < MB_BSSDESC_ADDRESS && size <= MB_ARM7_STATIC_RECV_BUFFER_SIZE) {
                    return TRUE;
                } else {
                    return FALSE;
                }
            } else if (recv_addr_value >= HW_WRAM && recv_addr_value < HW_WRAM + MB_ARM7_STATIC_LOAD_WRAM_MAX_SIZE) {
                u32 end_addr = recv_addr_value + size;
                if (end_addr <= (HW_WRAM + MB_ARM7_STATIC_LOAD_WRAM_MAX_SIZE)) {
                    return TRUE;
                } else {
                    return FALSE;
                }
            }
            break;
        default:
            return FALSE;
    }

    return FALSE;
}
