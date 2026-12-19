#include "base_types.h"
#include "menu/core/menu_message_bank.h"

typedef struct MessageSection {
    u32 tag;
    u32 size;
} MessageSection;

typedef struct MessageInfo {
    MessageSection section;
    u16 entry_count;
    u16 entry_stride_bits;
} MessageInfo;

enum MsgSectionTag {
    MSG_SECTION_INFO = 0x494e4631,
    MSG_SECTION_FLOW = 0x464c5731,
    MSG_SECTION_DATA = 0x44415431,
    MSG_SECTION_STRINGS = 0x53545231,
    MSG_SECTION_FLOW_INDEX = 0x464c4931
};

char* g_message_info_entries;
MessageInfo* g_message_info;
MessageBank* g_message_bank;
char* g_message_data;

#define MESSAGE_FILE_HEADER_SIZE      0x20
#define MESSAGE_INFO_ENTRIES_OFFSET   0x10
#define MESSAGE_DATA_PAYLOAD_OFFSET   8
#define MESSAGE_INDEX_MASK            0xffff

void message_bank_bind(int unused, MessageBank* bank, const char* name)
{
    u32 section_index;
    char* section = (char*)bank;
    g_message_bank = bank;
    section += MESSAGE_FILE_HEADER_SIZE;
    for (section_index = 0; section_index < bank->section_count; section_index++) {
        switch (((MessageSection*)section)->tag) {
            case MSG_SECTION_INFO:
                g_message_info = (MessageInfo*)section;
                g_message_info_entries = section + MESSAGE_INFO_ENTRIES_OFFSET;
                break;
            case MSG_SECTION_FLOW:
                break;
            case MSG_SECTION_DATA:
                g_message_data = section + MESSAGE_DATA_PAYLOAD_OFFSET;
                break;
            case MSG_SECTION_STRINGS:
                break;
            case MSG_SECTION_FLOW_INDEX:
                break;
        }
        section += ((MessageSection*)section)->size;
    }
}

void message_bank_unbind(void)
{
    g_message_bank = 0;
    g_message_info = 0;
    g_message_info_entries = 0;
    g_message_data = 0;
}

int message_bank_get_text(int unused, unsigned int message_index)
{
    unsigned short entry_stride_bits = g_message_info->entry_stride_bits;
    unsigned int entry_bit_offset = entry_stride_bits * (message_index & MESSAGE_INDEX_MASK);
    return (int)(g_message_data + *(int*)(g_message_info_entries + (entry_bit_offset >> 3)));
}
