/* Base class for every minigame scene -- 15 direct RTTI children, 32
 * descendants. Field names and widths were recovered from matched bodies;
 * see notes/minigame-provenance.md for the evidence behind each one, and for
 * why the destructor is declared here but defined out of line. */
#ifndef DSCMGBASE_C_H
#define DSCMGBASE_C_H
#include "dScene_c.h"
#include "dGraph_c.h"
#include "dMgState_c.h"
#include "dMgPsOpt_c.h"
#include "Memory.h"

/* The live minigame scene: the dScMgBase_c constructor sets it, the destructor clears it. */
/* dScMgBase_c::InitBrush: the BG layer (mBrushLayer) PaintSquare draws on */
#define MG_BRUSH_BG0            0
#define MG_BRUSH_BG1            1
#define MG_BRUSH_BG2            2
#define MG_BRUSH_BG3            3

struct dScMgBase_c;
extern "C" dScMgBase_c *gMgScene;

struct dScMgBase_c : dScene_c {

    class graphCallback_c;
    dScMgBase_c();
    /* Declared first and defined out of line in d_s_mg_base.cpp: the
       descendants call it as a real function, so it must not be inline. */
    virtual ~dScMgBase_c();

    /* Own copy, deliberately: mwcc only inlines a D0 route through the class
       itself or its immediate base, so descendants cannot reach dScene_c's.
       Removing this breaks D0 for all 32 of them. */
    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }

    /* param1, the spawn word; defined inline in d_s_mg_base.cpp. */
    u32 GetParam1() const;
    /* mLevel; defined inline in d_s_mg_hanachan_methods.cpp, the one TU
       that reads it through the accessor. */
    u32 GetLevel() const;

    /* --- overrides of dScene_c's own virtuals, same signature, in _ZTV order.
           1, 2, 5, 7, 10 re-override slots dScene_c already gave a body;
           6, 9, 12 are the first override below fBase_c's own default. --- */
    virtual bool BeforeInitResources();                /* slot  1 */
    virtual void AfterInitResources(u32 vfSuccess);    /* slot  2 */
    virtual void AfterCleanupResources(u32 vfSuccess); /* slot  5 */
    virtual s32  Behavior();                           /* slot  6 */
    virtual int  BeforeBehavior();                     /* slot  7 */
    virtual s32  Render();                             /* slot  9 */
    virtual int  BeforeRender();                       /* slot 10 */
    virtual void OnPendingDestroy();                   /* slot 12 */

    /* --- slots 18-35: eighteen virtuals new at this class. Every minigame
       scene overrides some of them. They are not dActor_c's slots: dActor_c
       and this class extend dBase_c on separate branches. The cartridge
       names no method of this class, so every name here is descriptive. --- */
    /* dMgState_c calls it with the finished shared state's number once a banner
       has run (0 continues the game, 3 and 0x12 restart it); games call it with
       -1 to retry after a lost life. Each override resets its round. */
    virtual void StartRound(int arg);               /* slot 18 */
    /* Every dMgState_c behaviour handler polls it with mState and holds the
       banner until it returns nonzero; overrides return 0 while their own
       reaction still plays. */
    virtual int  CanEndState(int mode);              /* slot 19 */
    /* dMgState_c's new-record results screen calls it once, 120 frames in, as
       the record banner goes up. */
    virtual void OnNewRecord();                          /* slot 20 */
    /* Dealer::StateShuffle calls it on the last repeat of the presenter's
       reaction animation. The name is a guess. */
    virtual void OnDealDone();                    /* slot 21 */
    /* graphCallback_c::GraphCallback1: the main loop, after the scene step and
       before the frame wait. */
    virtual int  OnGraphCallback1();                        /* slot 22 */
    /* graphCallback_c::GraphCallback0: the main loop's frame start. Returning 0
       skips OAM::Reset and the 3D flush. */
    virtual int  OnGraphCallback0();                        /* slot 23 */
    /* graphCallback_c::GraphCallback2: the VBlank interrupt, before the OAM flush
       and the display-register commit. Returning 0 skips the commit;
       dScMgD3DBase_c swaps its 3D capture between the screens here. */
    virtual int  OnGraphCallback2();                           /* slot 24 */
    /* graphCallback_c::GraphCallback3: the end of the VBlank interrupt. The base
       returns mMenuOpen == 0. */
    virtual int  OnGraphCallback3();                           /* slot 25 */
    /* 0 for this base, 1 for dScMgSingle3DBase_c, 2 for dScMgD3DBase_c.
       BeforeInitResources picks the display engines from it and the sprite
       wrappers pick a screen. */
    virtual int  GetDisplayMode();           /* slot 26 */
    /* Opens the three-item pause menu (BeforeBehavior calls it on A, B, Select
       or Start with the stylus up). */
    virtual void OpenMenu();                    /* slot 27 */
    /* Closes the pause menu (its resume item, or a button press with nothing
       highlighted). */
    virtual void CloseMenu(); /* slot 28 */
    /* Before the pause menu goes up: saves the screen layer bits, the sub OBJ
       characters and the BG palettes into the mSaved* fields. */
    virtual void SaveScreenForMenu(); /* slot 29 */
    /* Puts back what SaveScreenForMenu saved, when the pause menu closes. */
    virtual void RestoreScreenFromMenu();          /* slot 30 */
    /* Sets up the sub engine's BG layers. */
    virtual void InitSubScreenBg(); /* slot 31 */
    /* Sets up the main engine's BG layers (slot 31 for the other engine). */
    virtual void InitMainScreenBg();                          /* slot 32 */
    /* The display bring-up. Also resets the brush (mBrushOnMain 0, mBrushLayer -1). */
    virtual void InitEngines();                          /* slot 33 */
    /* The brush: paints a size x size square of 4-bit pixels centred on (cx, cy)
       into BG layer mBrushLayer (and the main engine's layer above it when
       mBrushOnMain is set), clipped at the screen edges. */
    virtual void PaintSquare(int cx, int cy, int colour, int size); /* slot 34 */
    /* Returns (param1 & 0xff) != 0, a variant flag from the scene's spawn
       parameter; dScMgAmida_c overrides it. */
    virtual int  IsAltVariant();                          /* slot 35 */

    /* Bresenham line from (x0, y0) to (x1, y1), plotted point by point through
       PaintSquare (slot 34); a zero-length line plots once. The amida, teresa
       and both trampoline minigames draw their strokes with it. */
    void Mg_DrawLine(int x0, int y0, int x1, int y1, int colour, int size);
    void DrawMenu();
    void UpdateMenu();
    void DrawPrompt();

    /* The credit counter every betting minigame keeps: SubCredits and
       AddCredits clamp mCredits to 0..9999, DrawCredits draws mCreditsShown.
       The parameters are unnamed because a named one takes an @NNN number in
       every including TU. */
    void SubCredits(int);
    void AddCredits(s32);
    void DrawCredits(int, int, int);
    /* Arms the brush PaintSquare paints with (mBrushOnMain, mBrushLayer). */
    void InitBrush(char, int, int);
    /* The score tally column at the right edge of the touch screen. */
    void DrawTally(int);
    void DrawScoreTally(int, int, int);
    void DrawBlinkSprite(s32, s32);
    /* The five saved records of save table GetSaveTable() (byte 1 of
       param1): RankSessionBest places the session best among them,
       DrawRecordTable shows them a row at a time. GetLastRecordRank's int is
       unused. */
    int GetLastRecordRank(int);
    int FindRecordRank(int);
    void RankSessionBest();
    int GetSaveTable();
    void DrawRecordTable();
    void DrawRecordRow(int, int, int);
    /* StartRound (slot 18) for dMgState_c, which passes its mState. */
    void CallStartRound(int);

    s32 mTallyShown;            /* 0x050 */
    s32 mTallyAnimTimer;            /* 0x054 */
    s32 mTimeLimit;         /* 0x058 -- 60 or 120 from the scene ID */
    s32 mFrameCounter;      /* 0x05c -- wraps every 40 frames */
    s32 mRecordRevealTimer;            /* 0x060 */
    s32 mLastRecordRank;            /* 0x064 */
    /* The brush PaintSquare (slot 34) paints with. mBrushLayer is the BG
       layer 0..3 it draws into, any other value drawing nothing; with
       mBrushOnMain set it also paints the main engine's layer above the
       touch screen. InitEngines resets them to 0 and -1, InitBrush arms
       them. */
    u8 mBrushOnMain; /* 0x068 */
    u8 pad_069[0x3];
    s32 mBrushLayer; /* 0x06c */
    u8 pad_070[0x30];
    s32 mSubBgBank;            /* 0x0a0 */
    s32 mRunDuringFade;            /* 0x0a4 */
    s32 mCredits;            /* 0x0a8 */
    s32 mCreditsShown;            /* 0x0ac */
    s32 mUnusedHudWord;                  /* 0x0b0 -- BeforeInitResources zeroes it; no reader found */
    s32 mHudScore;          /* 0x0b4 -- zeroed by BeforeInitResources. Leaves
                                count into it or copy their own tally here, and
                                the value leaves submit through
                                Mg_SubmitScore, which stores it at
                                mSubmittedScore */
    s32 mBestHudScore;            /* 0x0b8 */
    u32 mLevel;            /* 0x0bc */
    u16 mPromptBlinkTimer;  /* 0x0c0 -- free-runs 0..0x2f; the prompt shows
                                during the first 0x18 frames of each cycle */
    u8  mUnusedPromptFlag;            /* 0x0c2 -- constructor seeds this to 1 */
    u8  mPromptEnabled;     /* 0x0c3 -- nothing is drawn while this is 0 */
    u8  mPromptBlinkCount;  /* 0x0c4 -- after 4 blink cycles the per-language
                                prompt sprite stays up every frame */
    u8  pad_0c5[0x3];
    s32 mMusicTrack;            /* 0x0c8 */
    dMgState_c mStateController; /* 0x0cc -- minigame UI state controller */
    dMgPsOpt_c mTouchOptions; /* 0x0f4 -- eight polymorphic touch icons */
    u32 mSavedMainBgBits;     /* 0x21c -- SaveScreenForMenu saves gMainScreenLayers
                                here and RestoreScreenFromMenu restores it */
    u32 mSavedSubBgBits;      /* 0x220 -- the same pair for gSubScreenLayers */
    u32 mSavedScreenSwap;   /* 0x224 -- bit 15 of POWCNT1 (0x4000304), saved and
                                restored by the same two functions */
    u8 pad_228[0x2000];
    u8 mSavedSubObjChars[0x2000]; /* 0x2228 -- SaveScreenForMenu's copy of the sub
                                     OBJ VRAM at 0x06606000, put back by
                                     RestoreScreenFromMenu */
    u8 mSavedBgPltt[0x400];       /* 0x4228 -- the same pair's BG palettes: main from
                                     colour 16 on, then the sub palette at +0x200 */
    s32 mMenuOpen;          /* 0x4628 -- the three-item overlay menu is up;
                                BeforeRender skips the normal render pass and
                                draws that instead */
    s32 mMenuScreenSaved;           /* 0x462c */
    s32 mMenuDisabled;           /* 0x4630 */
    s16 mMenuItem0X;        /* 0x4634 */
    s16 mMenuItem0Y;        /* 0x4636 */
    s16 mMenuItem1X;        /* 0x4638 */
    s16 mMenuItem1Y;        /* 0x463a */
    s16 mMenuItem2X;        /* 0x463c */
    s16 mMenuItem2Y;        /* 0x463e */
    s32 mMenuCursorPhase;   /* 0x4640 -- drives the highlighted item's pulse */
    s16 mMenuPickDelay;     /* 0x4644 -- UpdateMenu counts it down after a
                                touch picks an item (0x10 for item 0, else 0)
                                and acts on the pick when it reaches 0 */
    s16 mMenuCursor;        /* 0x4646 -- highlighted item, -1 for none */
    s32 mQuitFadeStarted;           /* 0x4648 */
    s32 mSubmittedScore;           /* 0x464c */
    s32 mTopRecord;         /* 0x4650 -- saved best, seeded from the save table */
    s32 mSessionBest;           /* 0x4654 */
    s32 mRankedScore;           /* 0x4658 */
    u8  mNewRecord;           /* 0x465c */
    u8  pad_465d[0x1];
    s16 mSceneKind;         /* 0x465e -- table-selected from param1's high byte */
};

/* The nested callback class the ROM's type graph records for this scene,
   deriving from dGraph_c::callback_c (include/dGraph_c.h). It is registered
   with the owning scene as its context; mScene at +0x4 is that back-pointer,
   read by all four slots. Declaring the class adds no storage to
   dScMgBase_c -- the object itself is not a member of this class.

   The slots are declared virtual, matching dGraph_c::callback_c's own
   declarations (include/dGraph_c.h): the base supplies the vptr at +0x0,
   so the derived fields fall where the ROM puts them, and strict object
   isolation discards the vtable/RTTI passengers the function range does
   not own. */
class dScMgBase_c::graphCallback_c : public dGraph_c::callback_c {
public:
    dScMgBase_c *mScene;                             /* 0x04 */

    graphCallback_c();

    virtual int GraphCallback0();                            /* slot 0 */
    virtual int GraphCallback1();                            /* slot 1 */
    virtual int GraphCallback2();                            /* slot 2 */
    virtual int GraphCallback3();                            /* slot 3 */
};

/* The modeled storage spans 0x4660. The constructor initializes the
   halfword mSceneKind at 0x465e; 0x465c is not the last observed field.
   See notes/minigame-provenance.md for the earlier layout evidence. */
typedef char dScMgBase_c_size_must_be_0x4660[sizeof(dScMgBase_c) == 0x4660 ? 1 : -1];

#endif
