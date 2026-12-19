#ifndef DSCMGBASE_C_H
#define DSCMGBASE_C_H
#include "game/scene/scene_base.h"
#include "engine/render/graphics_callback.h"
#include "minigame/minigame_state.h"
#include "minigame/psyche_out_options.h"
#include "engine/heap/memory_api.h"

#define MG_BRUSH_BG0            0
#define MG_BRUSH_BG1            1
#define MG_BRUSH_BG2            2
#define MG_BRUSH_BG3            3

struct dScMgBase_c;
extern "C" dScMgBase_c *gMgScene;

struct dScMgBase_c : dScene_c {
    class graphCallback_c;
    dScMgBase_c();

    virtual ~dScMgBase_c();

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }

    u32 GetParam1() const;

    u32 GetLevel() const;

    virtual bool BeforeInitResources();
    virtual void AfterInitResources(u32 vfSuccess);
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual s32  Behavior();
    virtual int  BeforeBehavior();
    virtual s32  Render();
    virtual int  BeforeRender();
    virtual void OnPendingDestroy();

    virtual void StartRound(int arg);

    virtual int  CanEndState(int mode);

    virtual void OnNewRecord();

    virtual void OnDealDone();

    virtual int  OnGraphCallback1();

    virtual int  OnGraphCallback0();

    virtual int  OnGraphCallback2();

    virtual int  OnGraphCallback3();

    virtual int  GetDisplayMode();

    virtual void OpenMenu();

    virtual void CloseMenu();

    virtual void SaveScreenForMenu();
    virtual void RestoreScreenFromMenu();
    virtual void InitSubScreenBg();
    virtual void InitMainScreenBg();
    virtual void InitEngines();

    virtual void PaintSquare(int cx, int cy, int colour, int size);

    virtual int  IsAltVariant();

    void Mg_DrawLine(int x0, int y0, int x1, int y1, int colour, int size);
    void DrawMenu();
    void UpdateMenu();
    void DrawPrompt();

    void SubCredits(int);
    void AddCredits(s32);
    void DrawCredits(int, int, int);
    void InitBrush(char, int, int);
    void DrawTally(int);
    void DrawScoreTally(int, int, int);
    void DrawBlinkSprite(s32, s32);

    int GetLastRecordRank(int);
    int FindRecordRank(int);
    void RankSessionBest();
    int GetSaveTable();
    void DrawRecordTable();
    void DrawRecordRow(int, int, int);
    void CallStartRound(int);

    s32 mTallyShown;
    s32 mTallyAnimTimer;
    s32 mTimeLimit;
    s32 mFrameCounter;
    s32 mRecordRevealTimer;
    s32 mLastRecordRank;

    u8 mBrushOnMain;
    u8 pad_069[0x3];
    s32 mBrushLayer;
    u8 pad_070[0x30];
    s32 mSubBgBank;
    s32 mRunDuringFade;
    s32 mCredits;
    s32 mCreditsShown;
    s32 mUnusedHudWord;
    s32 mHudScore;          

    s32 mBestHudScore;
    u32 mLevel;
    u16 mPromptBlinkTimer;  
    u8  mUnusedPromptFlag;
    u8  mPromptEnabled;
    u8  mPromptBlinkCount;  
    u8  pad_0c5[0x3];
    s32 mMusicTrack;
    dMgState_c mStateController;
    dMgPsOpt_c mTouchOptions;
    u32 mSavedMainBgBits;     
    u32 mSavedSubBgBits;
    u32 mSavedScreenSwap;   
    u8 pad_228[0x2000];
    u8 mSavedSubObjChars[0x2000]; 

    u8 mSavedBgPltt[0x400];       
    s32 mMenuOpen;          

    s32 mMenuScreenSaved;
    s32 mMenuDisabled;
    s16 mMenuItem0X;
    s16 mMenuItem0Y;
    s16 mMenuItem1X;
    s16 mMenuItem1Y;
    s16 mMenuItem2X;
    s16 mMenuItem2Y;
    s32 mMenuCursorPhase;
    s16 mMenuPickDelay;     

    s16 mMenuCursor;
    s32 mQuitFadeStarted;
    s32 mSubmittedScore;
    s32 mTopRecord;
    s32 mSessionBest;
    s32 mRankedScore;
    u8  mNewRecord;
    u8  pad_465d[0x1];
    s16 mSceneKind;
};

class dScMgBase_c::graphCallback_c : public dGraph_c::callback_c {
public:
    dScMgBase_c *mScene;

    graphCallback_c();

    virtual int GraphCallback0();
    virtual int GraphCallback1();
    virtual int GraphCallback2();
    virtual int GraphCallback3();
};

typedef char dScMgBase_c_size_must_be_0x4660[sizeof(dScMgBase_c) == 0x4660 ? 1 : -1];

#endif
