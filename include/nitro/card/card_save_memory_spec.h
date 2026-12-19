#ifndef PRIVATE_CARD_BACKUP_SPEC_H
#define PRIVATE_CARD_BACKUP_SPEC_H

struct CardBackupDesc {
    int type;
    int totalSize;
    char pad_08[0x6];
    unsigned short addrWidth;
    char pad_10[0x18];
};

typedef char CardBackupDescSizeMustBe0x28[sizeof(struct CardBackupDesc) == 0x28 ? 1 : -1];

#endif
