#include "base_types.h"
#include "menu/hud/cap_icon_manager.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

extern unsigned char gMapCapIconShown[];
extern unsigned char gMatchPlayerCount;
extern signed char gStarSelectPickedCharacter;
extern int gMapCapIconOwners[];

extern daPly_c *gPlayers[];
extern unsigned char gShowTouchScreenArrows;
extern unsigned char gGameMode;
extern signed char gCurrentSublevel;

int ClaimMapCapIconSlot(int a, u8 b);
int IsActorOnCurrentMinimap(int x);
extern "C" int SublevelToLevel(int i);

extern "C" void CapIconMgr_DispatchVs(void);
void CapIconMgr_SetMapIconShown(dCapIcon_c *icon, int shown);
void CapIconMgr_ClearDispatched(int character);
void CapIconMgr_Commit(int character, unsigned iconKind, dCapIcon_c *icon);
int CapIconMgr_IsDispatched(int character);
int CapIconMgr_ShouldCommitVs(int character, dCapIcon_c *best);
int CapIconMgr_ShouldCommit(int character, dCapIcon_c *best, int requestState, int realSeen,
                            int bankSeen);
int CapIconMgr_ShouldDispatch(int character, daPly_c *player);
void CapIconMgr_Dispatch(void);
void CapIconMgr_DispatchNoCap(void);
void CapIconMgr_Update(void);

static inline int IsVsMode(void) {
    return gGameMode == 1;
}

typedef struct {
    unsigned char bank : 1;
    unsigned char real : 1;
    unsigned char unlinked : 1;
    unsigned char skipped : 1;
    unsigned char : 4;
} CapIconFlags;

void CapIconMgr_Update(void)
{
    int character;
    int i;

    if (gCapIconFlashTimer != 0) {
        gCapIconFlashTimer -= 1;
        for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
            dCapIcon_c *node = gCapIconListHeads[i];
            while (node) {
                if (node->mSlot != -1 && node->mFlashFrames != 0) {
                    int frames;
                    node->mFlashFrames -= 1;
                    frames = node->mFlashFrames;
                    if (frames == 0) {
                        CapIconMgr_SetMapIconShown(node, 1);
                    } else if (frames % CAPICON_FLASH_TOGGLE_FRAMES == 0) {
                        CapIconMgr_SetMapIconShown(node, ((frames / CAPICON_FLASH_TOGGLE_FRAMES) & 1) == 0);
                    }
                }
                node = node->mNext;
            }
        }
        if (gCapIconFlashTimer == 0)
            gShowTouchScreenArrows = 0;
    }

    if (IsVsMode()) {
        CapIconMgr_DispatchVs();
        return;
    }

    {
        daPly_c *player = gPlayers[0];
        if (player->HasNoCap() && !player->IsCollectingCap()) {
            CapIconMgr_DispatchNoCap();
            gCapIconDispatchLocked = 1;
            return;
        }
        for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
            if (gCapIconDispatchFlags[character] & CAPDISP_NOCAP_DONE)
                gCapIconDispatchFlags[character] &= ~CAPDISP_DONE_MASK;
        }
        CapIconMgr_Dispatch();
        gCapIconDispatchLocked = 0;
    }
}

void CapIconMgr_DispatchNoCap(void) {
    daPly_c *player = gPlayers[0];
    dCapIcon_c *node;
    u8 character;
    u8 i;

    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        if (gCapIconDispatchFlags[character] & CAPDISP_NOCAP_DONE)
            continue;
        CapIconMgr_ClearDispatched(character);
        node = gCapIconListHeads[character];
        while (node != 0) {
            node->mFlags &= ~CAPICON_FLAG_REAL;
            if (node->mSlot != -1) {
                CapIconMgr_SetMapIconShown(node, 0);
                gMapCapIconOwners[node->mSlot] = 0;
            }
            node = node->mNext;
        }
        if (character != player->mCharacter) {
            gCapIconDispatchFlags[character] |= CAPDISP_NOCAP_DONE;
        }
    }

    for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
        u8 *dispatchFlags = &gCapIconDispatchFlags[i];
        if (*dispatchFlags & CAPDISP_NOCAP_DONE)
            continue;
        node = gCapIconListHeads[i];
        while (node != 0) {
            void *found = dActor_c::FindWithID(node->mOwnerUniqueID);
            if (found != 0 || found != node->mOwner) {
                if (node->mIconKind == CAPICON_KIND_RESET) {
                    node->mFlags |= CAPICON_FLAG_REAL;
                    node->mSlot = ClaimMapCapIconSlot((int)node->mOwner, node->mCharacter);
                    CapIconMgr_SetMapIconShown(node, 1);
                    CapIconMgr_Commit(i, node->mIconKind, 0);
                    *dispatchFlags |= CAPDISP_NOCAP_DONE;
                }
            } else {
                node->Unlink();
            }
            node = node->mNext;
        }
    }
}

void CapIconMgr_Dispatch(void) {
    unsigned bankKind;
    int requestState;
    int bankHadSlot;
    daPly_c *player = gPlayers[0];
    dCapIcon_c *node;
    dCapIcon_c *best;
    unsigned maxKind;
    int bankSeen;
    u8 character;
    int realSeen;
    u8 *requestFlags;

    if (player->IsCollectingCap() != 0) {
        u8 i;
        for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
            if (gCapIconRequestFlags[i] & CAPREQ_STAR_PICKED)
                gCapIconRequestFlags[i] |= CAPREQ_PICKED_COLLECTED;
        }
    }

    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        u8 state = gCapIconRequestFlags[character] & CAPREQ_STATE_MASK;
        maxKind = 0;
        bankHadSlot = 0;
        requestState = state;
        best = 0;
        bankSeen = 0;
        requestFlags = &gCapIconRequestFlags[character];
        realSeen = 0;

        if (CapIconMgr_ShouldDispatch(character, player) != 0) {
            node = gCapIconListHeads[character];
            while (node != 0) {
                void *found = dActor_c::FindWithID(node->mOwnerUniqueID);
                if (found != 0 || found != node->mOwner) {
                    CapIconFlags *flags = (CapIconFlags *)&node->mFlags;
                    if (!flags->bank && flags->real) {
                        realSeen = 1;
                        maxKind = node->mIconKind;
                    } else {
                        int request = *requestFlags;
                        if ((request & CAPREQ_UNLOCKED_OR_KIND2) || node->mIconKind >= CAPICON_KIND_DOSSY) {
                            if (flags->bank) {
                                if (node->mSlot == -1) {
                                    node->mSlot =
                                        ClaimMapCapIconSlot((int)node->mOwner, node->mCharacter);
                                    node->mFlags |= CAPICON_FLAG_REAL;
                                    CapIconMgr_SetMapIconShown(node, 1);
                                } else {
                                    bankHadSlot = 1;
                                }
                                bankSeen = 1;
                                bankKind = node->mIconKind;
                                if ((*requestFlags & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET)
                                    *requestFlags |= CAPREQ_STATE_ACTIVE;
                                if (node->mIconKind >= CAPICON_KIND_DOSSY)
                                    *requestFlags |= CAPREQ_KIND2_SEEN;
                            } else {
                                if (node->mIconKind != 0) {
                                    if (maxKind < node->mIconKind) {
                                        maxKind = node->mIconKind;
                                        best = node;
                                    }
                                    if ((request & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET)
                                        *requestFlags |= CAPREQ_STATE_ACTIVE;
                                    if (node->mIconKind >= CAPICON_KIND_DOSSY)
                                        *requestFlags |= CAPREQ_KIND2_SEEN;
                                } else {
                                    if ((request & CAPREQ_STATE_MASK) == CAPREQ_STATE_ACTIVE && maxKind == 0) {
                                        if (((CapIconFlags *)&node->mFlags)->skipped) {
                                            best = node;
                                        } else {
                                            node->mFlags |= CAPICON_FLAG_SKIPPED;
                                        }
                                    }
                                }
                            }
                        }
                    }
                } else {
                    node->Unlink();
                }
                node = node->mNext;
            }

            if (CapIconMgr_ShouldCommit(character, best, requestState, realSeen, bankSeen) != 0) {
                best->mFlags |= CAPICON_FLAG_REAL;
                best->mSlot = ClaimMapCapIconSlot((int)best->mOwner, best->mCharacter);
                CapIconMgr_SetMapIconShown(best, 1);
                CapIconMgr_Commit(character, best->mIconKind, best);
            } else {
                if (bankSeen != 0 &&
                    (player->IsCollectingCap() != 0 || (*requestFlags & CAPREQ_STAR_PICKED) != 0)) {
                    if (bankHadSlot != 0) {
                        CapIconMgr_Commit(character, CAPICON_KIND_PRIORITY, 0);
                    } else {
                        CapIconMgr_Commit(character, bankKind, 0);
                    }
                } else {
                    if (realSeen != 0) {
                        CapIconMgr_Commit(character, CAPICON_KIND_PRIORITY, 0);
                    }
                }
            }
        }

        if ((*requestFlags & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET) {
            int level = SublevelToLevel(gCurrentSublevel);
            if ((unsigned)(level - COURSE_KOOPA1) <= COURSE_KOOPA3 - COURSE_KOOPA1)
                *requestFlags |= CAPREQ_STATE_ACTIVE;
            else
                *requestFlags |= CAPREQ_STATE_SUPPRESSED;
        }
    }
}

int CapIconMgr_ShouldDispatch(int character, daPly_c *player) {
    if ((gCapIconRequestFlags[character] & CAPREQ_PICKED_BOTH) == CAPREQ_PICKED_BOTH)
        gCapIconRequestFlags[character] &= ~CAPREQ_STAR_PICKED;
    unsigned char request = gCapIconRequestFlags[character];
    if (request & CAPREQ_FORCE_DISPATCH) {
        gCapIconRequestFlags[character] = request & ~CAPREQ_FORCE_DISPATCH;
        return 1;
    }
    if (gCapIconCounts[character] == 0)
        return 0;
    if (request & CAPREQ_STAR_PICKED)
        return 0;
    if (character == player->mCharacter)
        return 0;
    if (CapIconMgr_IsDispatched(character))
        return 0;
    if ((gCapIconRequestFlags[character] & CAPREQ_STATE_MASK) == CAPREQ_STATE_SUPPRESSED)
        return 0;
    if (!player->IsCollectingCap() && character == player->param1 &&
        (gCapIconRequestFlags[character] & CAPREQ_STATE_MASK))
        return 0;
    return 1;
}

int CapIconMgr_ShouldCommit(int character, dCapIcon_c *best, int requestState, int realSeen,
                            int bankSeen) {
    if (requestState == 0 && character == gStarSelectPickedCharacter) {
        gCapIconRequestFlags[character] |= CAPREQ_STAR_PICKED;
        gCapIconDispatchFlags[character] |= CAPDISP_COMMIT_SEEN;
        return 0;
    }
    if (best == 0)
        return 0;
    unsigned char kind = best->mIconKind;
    if (kind >= CAPICON_KIND_PRIORITY)
        return 1;
    if (realSeen != 0)
        return 0;
    daPly_c *player = gPlayers[0];
    if (kind != CAPICON_KIND_RESET) {
        if (player->IsCollectingCap())
            return 0;
    }
    if (!player->IsCollectingCap()) {
        if (character == player->param1)
            return 0;
    }
    return 1;
}

int CapIconMgr_ShouldCommitVs(int character, dCapIcon_c *best) {
    if (best == 0)
        return 0;
    if (best->mIconKind == CAPICON_KIND_PRIORITY)
        return 1;
    int i = 0;
    for (i = 0; i < gMatchPlayerCount; i++) {
        daPly_c *player = gPlayers[i];
        if (player == 0)
            continue;
        if (player->IsCollectingCap())
            return 0;
        if (character == player->param1)
            return 0;
    }
    return 1;
}

int CapIconMgr_IsDispatched(int character) {
    return (gCapIconDispatchFlags[character] & CAPDISP_DONE_MASK) != 0;
}

void CapIconMgr_Commit(int character, unsigned iconKind, dCapIcon_c *icon) {
    gCapIconDispatchFlags[character] |= CAPDISP_COMMITTED;
    if ((gCapIconDispatchFlags[character] & CAPDISP_COMMIT_SEEN) && gCapIconDispatchLocked == 0) {
        if (icon == 0)
            return;
        if (iconKind >= CAPICON_KIND_PRIORITY)
            return;
        if (IsActorOnCurrentMinimap((int)icon->mOwner) == 0)
            return;
        gShowTouchScreenArrows = 1;
        Sound_PlayBank2_2D(NCS_SE_SYS_WATCH_LOWER);
        icon->mFlashFrames = CAPICON_FLASH_FRAMES;
        gCapIconFlashTimer = icon->mFlashFrames;
        return;
    }
    gCapIconDispatchFlags[character] |= CAPDISP_COMMIT_SEEN;
}

void CapIconMgr_ClearDispatched(int character) {
    gCapIconDispatchFlags[character] &= ~CAPDISP_DONE_MASK;
}

void CapIconMgr_SetMapIconShown(dCapIcon_c *icon, int shown) {
    int slot = icon->mSlot;
    if (slot != -1) {
        gMapCapIconShown[slot] = shown;
    }
}

extern "C" void CapIconMgr_DispatchVs(void) {
    daPly_c *player;
    dCapIcon_c *best;
    int bankSeen;
    u8 *requestFlags;
    u8 request;
    dCapIcon_c *node;
    u8 maxKind;
    u8 character;
    void *found;
    u8 numPlayers;
    int idx;

    maxKind = 0;
    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        best = 0;
        node = gCapIconListHeads[character];
        bankSeen = 0;
        requestFlags = &gCapIconRequestFlags[character];
        request = gCapIconRequestFlags[character];

        if (request == 0) {
            while (node != 0) {
                node->mFlags &= ~CAPICON_FLAG_REAL;
                if (node->mIconKind == 1) {
                    *requestFlags = CAPREQ_STATE_ACTIVE;
                }
                node = node->mNext;
            }
            if (*requestFlags == 0) {
                *requestFlags = CAPREQ_STATE_SUPPRESSED;
            } else {
                *requestFlags = CAPREQ_STATE_ACTIVE;
            }
        }

        node = gCapIconListHeads[character];

        if (CapIconMgr_IsDispatched(character) != 0)
            continue;
        if (*requestFlags == CAPREQ_STATE_SUPPRESSED)
            continue;
        if (gCapIconCounts[character] == 0)
            continue;

        while (node != 0) {
            found = dActor_c::FindWithID(node->mOwnerUniqueID);
            if (found != 0 || found != node->mOwner) {
                if (((CapIconFlags *)&node->mFlags)->bank) {
                    if (node->mSlot == -1) {
                        node->mSlot = ClaimMapCapIconSlot((int)node->mOwner, node->mCharacter);
                        node->mFlags |= CAPICON_FLAG_REAL;
                        CapIconMgr_SetMapIconShown(node, 1);
                    }
                    bankSeen = 1;
                    maxKind = node->mIconKind;
                } else if (node->mIconKind != 0) {
                    if (maxKind < node->mIconKind) {
                        maxKind = node->mIconKind;
                        best = node;
                    }
                } else if (maxKind == 0) {
                    if (((CapIconFlags *)&node->mFlags)->skipped) {
                        best = node;
                    } else {
                        node->mFlags |= CAPICON_FLAG_SKIPPED;
                    }
                }
            } else {
                node->Unlink();
            }
            node = node->mNext;
        }

        if (CapIconMgr_ShouldCommitVs(character, best) != 0) {
            best->mFlags |= CAPICON_FLAG_REAL;
            best->mSlot = ClaimMapCapIconSlot((int)best->mOwner, best->mCharacter);
            CapIconMgr_SetMapIconShown(best, 1);
            CapIconMgr_Commit(character, best->mIconKind, best);
            continue;
        }

        if (bankSeen == 0)
            continue;

        numPlayers = gMatchPlayerCount;
        for (idx = 0; idx < numPlayers; idx++) {
            player = gPlayers[idx];
            if (character == player->param1)
                break;
            player = 0;
        }
        if (player != 0 && player->IsCollectingCap() != 0) {
            CapIconMgr_Commit(character, maxKind, 0);
        }
    }
}

u8 gCapIconFlashTimer;
u8 gCapIconDispatchLocked;
u8 gCapIconRequestFlags[3];
u8 gCapIconDispatchFlags[3];
u8 gCapIconCounts[4];
dCapIcon_c *gCapIconListHeads[3];
