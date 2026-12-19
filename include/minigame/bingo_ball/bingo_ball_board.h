#ifndef CMGSMARTBALL_BOARD_C_H
#define CMGSMARTBALL_BOARD_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_board_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_board_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_board_c() {}

    int  AnyLineActive();
    void PaintCell(int idx, int *pos);
    void ClaimCell(int idx);
    static void ShuffleCells();

    u8 mCells[9]; 

    s32 mCellFlipAngle[9]; 

    u8  mCellHighlight[9]; 

    u8  pad_069[3];

    s32 mLineTimer[8]; 

    u8  mLineScored[8]; 

    s32 mFanfareTimer;  

    s32 mLinesScored;   
};

typedef char cMgSmartball_board_c_size_must_be_0x9c[sizeof(cMgSmartball_board_c) == 0x9c ? 1 : -1];

#endif
