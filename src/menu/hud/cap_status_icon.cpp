#pragma defer_codegen off

#include "menu/hud/cap_icon_manager.h"
#include "game/actor/game_actor.h"
#include "engine/save/save_file.h"
#include "menu/hud/touch_icon.h"

typedef struct {
    unsigned char bank : 1;
    unsigned char real : 1;
    unsigned char unlinked : 1;
    unsigned char skipped : 1;
    unsigned char : 4;
} CapIconFlags;

extern "C" {
extern int gMapCapIconOwners[];
}
extern void CapIconMgr_SetMapIconShown(dCapIcon_c *icon, int shown);
extern void CapIconMgr_ClearDispatched(int character);

void dCapIcon_c::Unlink()
{
    if (((CapIconFlags *)&mFlags)->unlinked)
        return;

    if (mSlot != -1) {
        if ((dActor_c *)gMapCapIconOwners[mSlot] == mOwner) {
            CapIconMgr_SetMapIconShown(this, 0);
            gMapCapIconOwners[mSlot] = 0;
            CapIconMgr_ClearDispatched(mCharacter);
        }
    }

    if (mPrev)
        mPrev->mNext = mNext;
    else if (gCapIconListHeads[mCharacter] == this)
        gCapIconListHeads[mCharacter] = mNext;

    if (mNext)
        mNext->mPrev = mPrev;

    CapIconMgr_SetMapIconShown(this, 0);
    mOwner = 0;
    mOwnerUniqueID = 0;
    mPrev = 0;
    mNext = 0;
    mSlot = -1;
    mFlags = 0;
    mFlags |= CAPICON_FLAG_UNLINKED;
    mCharacter = CAPICON_NO_CHARACTER;
    mIconKind = 0;

    if (gCapIconCounts[mCharacter])
        --gCapIconCounts[mCharacter];
}

void dCapIcon_c::Link(dActor_c *owner, int character, int iconKind, unsigned char bank) {
    mCharacter = character;
    mOwner = owner;
    mOwnerUniqueID = owner->uniqueID;
    mIconKind = iconKind;
    mNext = gCapIconListHeads[character];
    if (gCapIconListHeads[character])
        gCapIconListHeads[character]->mPrev = this;
    gCapIconListHeads[character] = this;
    gCapIconCounts[character]++;
    if (iconKind == CAPICON_KIND_PRIORITY)
        gCapIconRequestFlags[character] |= CAPREQ_FORCE_DISPATCH;
    mFlashFrames = 0;
    mFlags = 0;
    ((CapIconFlags *)&mFlags)->bank = bank;
    if (bank != 0 || iconKind == CAPICON_KIND_PRIORITY)
        CapIconMgr_ClearDispatched(character);
    mSlot = -1;
}
#pragma defer_codegen on

void dThIcon_c::Press() {
    if (mOn != 0) {
        mOn = 0;
    } else {
        mOn = 1;
    }
    mReady = 0;
    mPressTimer = mPressTime;
}

dCapIcon_c::dCapIcon_c()
{
    mPrev = 0;
    mNext = 0;
    mFlags |= CAPICON_FLAG_UNLINKED;
}

dCapIcon_c::~dCapIcon_c()
{
    Unlink();
}

void CapIconMgr_ResetLists(void) {
    int i;
    for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
        gCapIconListHeads[i] = 0;
        gCapIconDispatchFlags[i] = 0;
        gCapIconRequestFlags[i] = 0;
        if (SaveData::IsCharacterUnlocked(i))
            gCapIconRequestFlags[i] |= CAPREQ_UNLOCKED;
        gCapIconCounts[i] = 0;
    }
    gCapIconFlashTimer = 0;
    gCapIconDispatchLocked = 0;
}
