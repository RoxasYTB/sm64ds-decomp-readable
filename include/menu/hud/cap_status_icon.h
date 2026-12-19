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
    struct dActor_c* m_owner;
    u32 m_owner_unique_id;
    struct dCapIcon_c* m_prev;
    struct dCapIcon_c* m_next;
    s32 m_slot;
    u8 m_character;

    u8 m_icon_kind;

    u8 m_flash_frames;
    u8 m_flags;

    dCapIcon_c();
    virtual ~dCapIcon_c();
    void unlink();

    void attach_to(dActor_c* owner, int character, int icon_kind, unsigned char bank);
};

typedef dCapIcon_c CapStatusIcon;
typedef char DCapIconCSizeMustBe0x1c[sizeof(dCapIcon_c) == 0x1c ? 1 : -1];

typedef char CapIconSizeMustBe0x1c[sizeof(CapStatusIcon) == 0x1c ? 1 : -1];

#endif
