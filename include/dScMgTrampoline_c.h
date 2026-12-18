/* dScMgTrampoline_c -- Trampoline Time. Draw up to three lines on the touch
 * screen; Mario bounces off them toward the lit door. Three misses end
 * the round. Child of dScMgD3DBase_c, size 0x5dc8 from the factory's
 * operator new.
 *
 * From 0x5d84 the tail is the flashing door mark, the scroll, the stylus
 * sample, and the timer that moves the lit door.
 */
#ifndef DSCMGTRAMPOLINE_C_H
#define DSCMGTRAMPOLINE_C_H
#include "dScMgD3DBase_c.h"
#include "dMgTrmpln3DMario_c.h"
#include "TrmpLine.h"
#include "TrmpScorePopup.h"

/* The flashing mark on the lit door, 0xc bytes at 0x5d84. */
struct dScMgTrampoline_DoorMark {
    s16 row;            /* 0x00 -- which door the flash marks, 0 or 1 */
    s16 timer;          /* 0x02 -- counts down from 0x3c while it blinks */
    s32 active;         /* 0x04 -- nonzero while that blink is running */
    s32 shown;          /* 0x08 -- toggles with timer / 10 */

    void Init();
    void Hide();
    void Show(int side);
    void Update();
    void Render(int scrollY);
};
typedef char dScMgTrampoline_DoorMark_size_must_be_0xc[sizeof(dScMgTrampoline_DoorMark) == 0xc ? 1 : -1];

struct dScMgTrampoline_c : dScMgD3DBase_c {
    typedef void (dScMgTrampoline_c::*State)();

    dScMgTrampoline_c() {
        mDoorMark.Init();
    }

    /* In the class body so D1 is emitted before D0 and no D2 is emitted.
       A virtual destructor is still reached through the vtable, not inlined
       into callers. */
    virtual ~dScMgTrampoline_c() {}

    virtual s32 InitResources();     /* slot 0 */
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);               /* slot 18 */
    virtual int  CanEndState(int mode);              /* slot 19 */
    virtual int  OnGraphCallback0();                        /* slot 23 */
    virtual int  OnGraphCallback2();                           /* slot 24 */
    virtual int  OnGraphCallback3();                           /* slot 25 */
    virtual void PaintSquare(int cx, int cy, int colour, int size); /* slot 34 */

    void StateDone();
    void StateWaitExit();
    void StateResults();
    void StatePlay();
    void StateIntro();

    void BeginResults();
    void BeginPlay();
    void BeginIntro();

    void UpdateTouchInput();
    void UpdateScroll();
    void InitDisplay();
    void InitBrush(int layer);
    s16  GetDoorSide();
    void SetDoorSide(short v);

    State mState;                       /* 0x5004 */
    dMgTrmpln3DMario_c mMarios[4];      /* 0x500c -- StatePlay launches one */
    TrmpLine mLines[3];                 /* 0x534c */
    TrmpScorePopup mScorePopups[5];     /* 0x5cd0 -- floating scores */
    dScMgTrampoline_DoorMark mDoorMark; /* 0x5d84 */
    int mTimer;             /* 0x5d90 -- countdown gating state transitions */
    s32 mScrollY;           /* 0x5d94 -- approached toward mScrollTargetY by 2 a
                               tick; the BG2 offset is mScrollY + mScrollOffsetY */
    s32 mScrollTargetY;     /* 0x5d98 */
    s32 mScrollHoldTimer;   /* 0x5d9c -- 0x78, run down to 0 before the target
                               may move again */
    s32 mScrollOffsetY;     /* 0x5da0 -- added to mScrollY everywhere it is used */
    s32 mArrow1X;           /* 0x5da4 -- the two guide arrows Render draws at
                               n + 0xf0; each slides between 0 and 0x20 */
    s32 mArrow2X;           /* 0x5da8 */
    s32 mDragSoundHandle;   /* 0x5dac -- returned by the positional drag-sound
                               updater and fed back on the next frame */
    Vec2s mTouch;           /* 0x5db0 -- the current stylus sample */
    Vec2s mTouchStart;      /* 0x5db4 -- copied from mTouch on the press edge and
                               left alone; the swipe is measured against it */
    s16 mInputEnabled;      /* 0x5db8 -- while 0 the touch handler clears
                               mTouching and returns at once */
    s16 mDoorSide;          /* 0x5dba -- 0 or 1, the lit door; the arrows slide
                               toward it and the mark copies it */
    s16 mDoorSwitchTimer;   /* 0x5dbc -- counts down to the next door change */
    s16 mDoorBlinkTimer;    /* 0x5dbe -- 0..0xa once the switch is within 0x3c */
    s16 mDoorBlinkPhase;    /* 0x5dc0 -- while set, the lit door's arrow uses
                               the other frame */
    s16 mRoundOver;         /* 0x5dc2 -- set once results clear the screen;
                               Render then skips the playfield */
    u8  mTouching;          /* 0x5dc4 -- a drag is in progress */
    u8  mTouchReleased;     /* 0x5dc5 -- set on the release edge; OnGraphCallback0
                               consumes and clears it after the swipe test */
    u8  pad_5dc6[0x2];      /* 0x5dc6 -- rounds up to the 0x5dc8 boundary */
};

typedef char
    dScMgTrampoline_c_State_size_must_be_0x8[sizeof(dScMgTrampoline_c::State) == 0x8 ? 1 : -1];
typedef char dScMgTrampoline_c_size_must_be_0x5dc8[sizeof(dScMgTrampoline_c) == 0x5dc8 ? 1 : -1];

#endif
