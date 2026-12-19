#include "types.h"

typedef struct MessageBank {
    u32 opaque[3];
    u32 sectionCount;
} MessageBank;

typedef struct MessageSection {
    u32 tag;
    u32 size;
} MessageSection;

typedef struct MessageInfo {
    MessageSection section;
    u16 entryCount;
    u16 entryStrideBits;
} MessageInfo;

enum MessageSectionTag {
    MESSAGE_INFO = 0x494e4631,
    MESSAGE_FLOW = 0x464c5731,
    MESSAGE_DATA = 0x44415431,
    MESSAGE_STRINGS = 0x53545231,
    MESSAGE_FLOW_INDEX = 0x464c4931
};

char *gMessageInfoEntries;
MessageInfo *gMessageInfo;
MessageBank *gMessageBank;
char *gMessageData;

#define MESSAGE_FILE_HEADER_SIZE      0x20
#define MESSAGE_INFO_ENTRIES_OFFSET   0x10
#define MESSAGE_DATA_PAYLOAD_OFFSET   8
#define MESSAGE_INDEX_MASK            0xffff

void MessageBank_Bind(int unused, MessageBank *bank, const char *name) {
    u32 sectionIndex;
    char *section = (char *)bank;
    gMessageBank = bank;
    section += MESSAGE_FILE_HEADER_SIZE;
    for (sectionIndex = 0; sectionIndex < bank->sectionCount; sectionIndex++) {
        switch (((MessageSection *)section)->tag) {
        case MESSAGE_INFO:
            gMessageInfo = (MessageInfo *)section;
            gMessageInfoEntries = section + MESSAGE_INFO_ENTRIES_OFFSET;
            break;
        case MESSAGE_FLOW:
            break;
        case MESSAGE_DATA:
            gMessageData = section + MESSAGE_DATA_PAYLOAD_OFFSET;
            break;
        case MESSAGE_STRINGS:
            break;
        case MESSAGE_FLOW_INDEX:
            break;
        }
        section += ((MessageSection *)section)->size;
    }
}

void MessageBank_Unbind(void) {
    gMessageBank = 0;
    gMessageInfo = 0;
    gMessageInfoEntries = 0;
    gMessageData = 0;
}

int MessageBank_GetText(int unused, unsigned int messageIndex) {
    unsigned short entryStrideBits = gMessageInfo->entryStrideBits;
    unsigned int entryBitOffset = entryStrideBits * (messageIndex & MESSAGE_INDEX_MASK);
    return (int)(gMessageData + *(int *)(gMessageInfoEntries + (entryBitOffset >> 3)));
}
