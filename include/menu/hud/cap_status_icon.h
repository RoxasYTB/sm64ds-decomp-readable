#ifndef CAPICON_H
#define CAPICON_H

#include "base_types.h"

struct dActor_c;

#define CAPICON_FLAG_REAL     0x02
#define CAPICON_FLAG_UNLINKED 0x04
#define CAPICON_FLAG_SKIPPED  0x08

#define CAPICON_KIND_DOSSY    2
#define CAPICON_KIND_PRIORITY 3
#define CAPICON_KIND_RESET    4

#define CAPICON_NO_CHARACTER 3

#define CAPICON_FLASH_FRAMES        60
#define CAPICON_FLASH_TOGGLE_FRAMES 10

struct dCapIcon_c {
    struct dActor_c *mOwner;
    u32 mOwnerUniqueID;
    struct dCapIcon_c *mPrev;
    struct dCapIcon_c *mNext;
    s32 mSlot;
    u8 mCharacter;

    u8 mIconKind;

    u8 mFlashFrames;
    u8 mFlags;

    dCapIcon_c();
    virtual ~dCapIcon_c();
    void Unlink();

    void Link(dActor_c *owner, int character, int iconKind, unsigned char bank);
};

typedef dCapIcon_c CapIcon;
typedef char dCapIcon_c_size_must_be_0x1c[sizeof(dCapIcon_c) == 0x1c ? 1 : -1];

typedef char CapIcon_size_must_be_0x1c[sizeof(CapIcon) == 0x1c ? 1 : -1];

#endif
