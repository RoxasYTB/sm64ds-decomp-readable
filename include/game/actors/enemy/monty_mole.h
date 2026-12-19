#ifndef DACHOROPU_C_H
#define DACHOROPU_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

enum {
    daChoropu_ACTOR_ID           = 0x136,
    daChoropu_ACTOR_ONEUPKINOKO  = 0x114    
};

enum {
    daChoropu_ST_SETUP      = 0,
    daChoropu_ST_HIDDEN     = 1,
    daChoropu_ST_EMERGE     = 2,
    daChoropu_ST_THROW_ROCK = 3,
    daChoropu_ST_WAIT       = 4,
    daChoropu_ST_LEAP       = 5
};

enum {
    daChoropu_GROUP_SOLO   = 0,
    daChoropu_GROUP_RANDOM = 2
};

enum {
    daChoropu_CC_DISABLED = 0x1
};

enum {
    daChoropu_HIT_MEGA   = 0x10,
    daChoropu_HIT_PLAYER = 0x400000
};

enum {
    daChoropu_FLAG_EMERGED = 0x10000000
};

struct daChoropu_c : dActor_c {
    dExtAnmModel_c mAnmModel;

    dCcAc_c mdCcAc_c;
    u32 mPartnerIDs[4];
    s32 mState;
    u8  mGroupMode;

    u8 mHasTurn;
    u8  mGroupId;
    u8  mNumPartners;
    u8  mTimesHit;
    u8  pad_185[0x3];

    u32 mEmergeSystemID;

    virtual ~daChoropu_c();

    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  OnAimedAtWithEgg();

    void UpdateLeap();
    void UpdateWait();
    void UpdateThrowRock();
    void UpdateEmerge();
    void UpdateHidden();
    void UpdateSetup();
    void KnockUnderground();
    void HandleCollision();
    void *PassTurn();
    void UpdateModelMatrix();
};

typedef char daChoropu_c_size_must_be_0x18c[sizeof(daChoropu_c) == 0x18c ? 1 : -1];

#endif
