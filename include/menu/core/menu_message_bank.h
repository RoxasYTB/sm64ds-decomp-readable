#ifndef DSMT_MESSAGE_BANK_H
#define DSMT_MESSAGE_BANK_H

#include "base_types.h"

typedef struct MessageBank {
    u32 opaque[3];
    u32 sectionCount;
} MessageBank;

int MessageBank_GetText(int unused, unsigned int messageIndex);
void MessageBank_Bind(int unused, MessageBank *bank, const char *name);
void MessageBank_Unbind(void);

#endif
