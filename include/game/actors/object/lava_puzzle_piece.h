#ifndef DAOBJFL_PUZZLE_C_H
#define DAOBJFL_PUZZLE_C_H
#include "game/actor/terrain_actor.h"

enum {
    PIECE_STATE_INIT = 0,
    PIECE_STATE_WAIT = 1,
    PIECE_STATE_MOVE_NEG_X = 2,
    PIECE_STATE_MOVE_POS_X = 3,
    PIECE_STATE_MOVE_NEG_Z = 4,
    PIECE_STATE_MOVE_POS_Z = 5
};

struct daObjFl_Puzzle_c : dBgActor_c {
    u32 mCoinMgrId;

    const s8 *mStepScript;
    u8 mStepIndex;
    u8 pad_329[0x3];
    s32 mUnusedWord;

    s32 mShakeOffsetY;
    u16 mStepTimer;    
    u8 mState;
    u8 mType;

    u8 mHadClsn;
    u8 mStepActive;   
    u8 mCanSpawnCoin;

    virtual ~daObjFl_Puzzle_c() {}

    int InitResources();
    int CleanupResources();
    int Behavior();
    int Render();

    void SpawnCoin();
    void StateMovePosZ();
    void StateMoveNegZ();
    void StateMovePosX();
    void StateMoveNegX();
    void StateWait();
    void StateInit();
    void ShakeThenSlide(int dx, int dz, int slideTicks);
    void MarkTouchedByPlayer(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void AdvanceStepScript();
    void UpdateClsnMatrix();
    void UpdateModelMatrix();
};

typedef char daObjFl_Puzzle_c_size_must_be_0x33c[sizeof(struct daObjFl_Puzzle_c) == 0x33c ? 1 : -1];

#endif
