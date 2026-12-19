//cpp
/* dsmt_message_bank -- ov007 unit: 3 functions, .text only.
 *
 * The menu's message bank. ov007 is the title and file-select menu program
 * that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or vtable, so
 * no class name is claimed and the file is named after its module.
 *
 * What the code does. MessageBank_Bind binds a message bank (a BMG-style
 * file: section count at +0x0c, sections from +0x20, each led by a tag and
 * its size) and keeps pointers to its INF1 and DAT1 sections;
 * MessageBank_GetText turns a message index into the address of the
 * message's text; MessageBank_Unbind forgets the bank. The bank itself
 * belongs to the caller: nothing here allocates or frees it.
 *
 * Edges: the bss block gMessageInfoEntries is referenced by these three
 * functions and nothing else in the overlay. Neither neighbour,
 * PaletteBuf_Create before or BgLayer_CreateFromFile after, touches it.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "types.h"

/* The bank's file header; only the section count is read. */
typedef struct MessageBank {
    u32 opaque[3];
    u32 sectionCount; /* 0x0c */
} MessageBank;

/* The tag and size every section starts with. */
typedef struct MessageSection {
    u32 tag;
    u32 size;
} MessageSection;

/* The INF1 section header; the entries follow at +0x10. */
typedef struct MessageInfo {
    MessageSection section;
    u16 entryCount;
    /* the lookup scales the index by it and takes the result in bits */
    u16 entryStrideBits; /* 0x0a */
} MessageInfo;

/* Section tags, as the words the code compares. */
enum MessageSectionTag {
    MESSAGE_INFO = 0x494e4631,
    MESSAGE_FLOW = 0x464c5731,
    MESSAGE_DATA = 0x44415431,
    MESSAGE_STRINGS = 0x53545231,
    MESSAGE_FLOW_INDEX = 0x464c4931
};

char *gMessageInfoEntries;        /* INF1 entries */
MessageInfo *gMessageInfo; /* INF1 header */
MessageBank *gMessageBank; /* the bound bank */
char *gMessageData;        /* DAT1 payload */

/* BMG layout: a 0x20-byte file header, then sections of an 8-byte header
 * (tag, size) each; INF1 keeps 8 more bytes of header before its entries. */
#define MESSAGE_FILE_HEADER_SIZE      0x20
#define MESSAGE_INFO_ENTRIES_OFFSET   0x10 /* INF1 section start to its entry table */
#define MESSAGE_DATA_PAYLOAD_OFFSET   8    /* DAT1 section start to its payload */
#define MESSAGE_INDEX_MASK            0xffff

/* Every section but INF1 and DAT1 is skipped. name is the bank's
 * diagnostic name (MenuText_Init loads it into r2); retail never reads
 * it. Sections the bank lacks keep their previous pointers. */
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

/* Forgets the bound bank and its sections. */
void MessageBank_Unbind(void) {
    gMessageBank = 0;
    gMessageInfo = 0;
    gMessageInfoEntries = 0;
    gMessageData = 0;
}

/* Each INF1 entry starts with the message's offset into DAT1. The index is
 * narrowed to 16 bits before the multiply; the first argument is unused but
 * every caller passes it. */
int MessageBank_GetText(int unused, unsigned int messageIndex) {
    unsigned short entryStrideBits = gMessageInfo->entryStrideBits;
    unsigned int entryBitOffset = entryStrideBits * (messageIndex & MESSAGE_INDEX_MASK);
    return (int)(gMessageData + *(int *)(gMessageInfoEntries + (entryBitOffset >> 3)));
}
