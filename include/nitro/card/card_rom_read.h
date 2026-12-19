#ifndef NITRO_CARD_ROM_H
#define NITRO_CARD_ROM_H

#include "nitro/card/card_core.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/mi/mi_external_memory.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CARD_ROM_PAGE_SIZE 0x200

#define MROMOP_G_READ_PAGE 0xB7000000

typedef struct CARDRomRegion {
    u32 offset;
    u32 length;
} CARDRomRegion;

typedef struct CARDRomHeader {
    char game_name[12];
    u32 game_code;
    u16 maker_code;
    u8 unit_code;
    u8 encryption_seed_select;
    u8 device_capacity;
    u8 reserved_15[7];
    u8 reserved_1c;
    u8 nds_region;
    u8 rom_version;
    u8 autostart;
    u32 main_rom_offset;
    u32 main_entry_address;
    u32 main_ram_address;
    u32 main_size;
    u32 sub_rom_offset;
    u32 sub_entry_address;
    u32 sub_ram_address;
    u32 sub_size;
    CARDRomRegion fnt;
    CARDRomRegion fat;
    CARDRomRegion main_ovt;
    CARDRomRegion sub_ovt;
    u32 normal_command_ctrl;
    u32 key1_command_ctrl;
    u32 banner_offset;
    u16 secure_crc;
    u16 secure_delay;
    u32 main_autoload_done;
    u32 sub_autoload_done;
    u8 secure_area_disable[8];
    u32 rom_size;
    u32 header_size;
    u8 reserved_88[0x38];
    u8 logo_data[0x9c];
    u16 logo_crc;
    u16 header_crc;
} CARDRomHeader;

typedef char CARDRomHeader_size_must_be_0x160[sizeof(CARDRomHeader) == 0x160 ? 1 : -1];

#define CARD_ROM_HEADER_OFFSET(field) ((u32)&((CARDRomHeader *)0)->field)

static inline const CARDRomRegion *CARD_GetRomRegionFNT(void) {
    return (const CARDRomRegion *)((const u8 *)HW_ROM_HEADER_BUF + CARD_ROM_HEADER_OFFSET(fnt));
}

static inline const CARDRomRegion *CARD_GetRomRegionFAT(void) {
    return (const CARDRomRegion *)((const u8 *)HW_ROM_HEADER_BUF + CARD_ROM_HEADER_OFFSET(fat));
}

static inline const CARDRomRegion *CARD_GetRomRegionOVT(MIProcessor target) {
    return (target == MI_PROCESSOR_ARM9) ? (const CARDRomRegion *)((const u8 *)HW_ROM_HEADER_BUF +
                                                                   CARD_ROM_HEADER_OFFSET(main_ovt))
                                         : (const CARDRomRegion *)((const u8 *)HW_ROM_HEADER_BUF +
                                                                   CARD_ROM_HEADER_OFFSET(sub_ovt));
}

typedef struct CARDRomStat {
    void (*read_func)(struct CARDRomStat *);
    u32 ctrl;
    u8 *cache_page;
    u32 dummy[5];
    u8 cache_buf[CARD_ROM_PAGE_SIZE];
} CARDRomStat;

extern CARDRomStat rom_stat;

int CARDi_TryReadCardDma(CARDRomStat *);
void CARDi_ReadCard(CARDRomStat *);
void CARDi_ReadRom(u32, const void *, void *, u32, MIDmaCallback, void *, int);
void CARD_WaitRomAsync(void);

#ifdef __cplusplus
}
#endif

#endif
