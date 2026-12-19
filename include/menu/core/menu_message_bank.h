#ifndef DSMT_MESSAGE_BANK_H
#define DSMT_MESSAGE_BANK_H

#include "base_types.h"

typedef struct MessageBank {
    u32 opaque[3];
    u32 section_count;
} MessageBank;

int message_bank_get_text(int unused, unsigned int message_index);
void message_bank_bind(int unused, MessageBank* bank, const char* name);
void message_bank_unbind(void);

#endif
