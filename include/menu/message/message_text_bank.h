#ifndef MESSAGE_BANK_H
#define MESSAGE_BANK_H

#include "base_types.h"

typedef struct MessageBankHeader {
    char magic[8];
    u32 file_size;
    u32 section_count;
    u32 encoding;
    u8 reserved_14[0x0c];
} MessageBankHeader;

typedef struct MessageInfoSection {
    char magic[4];
    u32 section_size;
    u16 message_count;
    u16 entry_size;
    u32 group_info;
} MessageInfoSection;

typedef struct MessageEntry {
    u32 text_offset;
    u16 width;
    u8 line_count;
    u8 pad_07;
} MessageEntry;

typedef struct MessageDataSection {
    char magic[4];
    u32 section_size;
} MessageDataSection;

typedef char MessageBankHeaderSizeIs20[sizeof(MessageBankHeader) == 0x20 ? 1 : -1];
typedef char MessageInfoSectionSizeIs10[sizeof(MessageInfoSection) == 0x10 ? 1 : -1];
typedef char MessageEntrySizeIs8[sizeof(MessageEntry) == 8 ? 1 : -1];
typedef char MessageDataSectionSizeIs8[sizeof(MessageDataSection) == 8 ? 1 : -1];

#define MESSAGE_BANK_ENG_ASSET   0x0431
#define MESSAGE_BANK_FRN_ASSET   0x0432
#define MESSAGE_BANK_GMN_ASSET   0x0433
#define MESSAGE_BANK_ITL_ASSET   0x0434
#define MESSAGE_BANK_SPN_ASSET   0x0435

#endif
