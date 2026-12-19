#ifndef PRIVATE_CARD_BACKUP_SPEC_H
#define PRIVATE_CARD_BACKUP_SPEC_H

struct CardBackupSpec {
    int type;
    int totalSize;
    char pad_08[0x6];
    unsigned short addrWidth;
    char pad_10[0x18];
};

typedef char CardBackupSpec_size_must_be_0x28[sizeof(struct CardBackupSpec) == 0x28 ? 1 : -1];

#endif
