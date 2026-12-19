#ifndef DSCMGSOUND_C_H
#define DSCMGSOUND_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_presenter.h"

struct dMgSoundSprite_c {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[2];
    u8  active;
    u8  visible;
    u8  frame;
    u8  pad_0f;
};

struct dMgSoundNote_c {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[2];
    u8  state;
    u8  alive;
    u8  shown;
    u8  frame;
    u8  note;
    u8  checked;
    u8  pad_12[2];
};

struct dMgSoundPop_c {
    s32 x;
    s32 y;
    s32 velX;
    s32 velY;
    s32 startY;
    s32 scale;
    u16 timer;
    u16 pad_1a;
    u8  active;
    u8  visible;
    u8  sprite;
    u8  unusedFlag;
    u8  state;
    u8  phase;
    u8  kind;
    u8  dir;
};

typedef char dMgSoundSprite_c_size_must_be_0x10[sizeof(dMgSoundSprite_c) == 0x10 ? 1 : -1];
typedef char dMgSoundNote_c_size_must_be_0x14[sizeof(dMgSoundNote_c) == 0x14 ? 1 : -1];
typedef char dMgSoundPop_c_size_must_be_0x24[sizeof(dMgSoundPop_c) == 0x24 ? 1 : -1];

struct dScMgSound_c : dScMgSingle3DBase_c {
    virtual ~dScMgSound_c() {}

    dScMgSound_c();
    virtual void StartRound(int arg);
    virtual void OnNewRecord();

    Presenter mTable;
    u8  pad_50e4[4];
    dMgSoundNote_c mNotes[10];
    static const int POP_NUM = 30;
    dMgSoundPop_c mPops[POP_NUM];
    dMgSoundSprite_c mSpriteA;
    dMgSoundSprite_c mSpriteB;
    s32 mState;
    u32 mBank;
    u16 mQueue[2];
    u16 mQueueTimer;
    u16 mResultTimer;
    u16 mIntroTimer;
    u8  mPairUses[5];
    u8  mPairNotes[5];               

    u8  mTouchCount;
    u8  mQueueLen;
    u8  mTries;
    u8  mPattern;
    u8  mPrevPattern;
    u8  pad_5629[3];

    s32 InitResources();
    s32 Behavior();
    s32 Render();

    void DrawWinSpriteB();
    void UpdateWinSpriteB();
    void StartWinSpriteB();
    void DrawWinSpriteA();
    void UpdateWinSpriteA();
    void StartWinSpriteA();
    void DrawTries();
    void DrawNotes();
    void DrawPops();
    void Pop12_Finish(int slot);
    void Pop12_Fly(int slot);
    void Pop12_Start(int slot);
    void Pop12_Update(int slot);
    void Pop11_Finish(int slot);
    void Pop11_Fly(int slot);
    void Pop11_Start(int slot);
    void Pop11_Update(int slot);
    void Pop10_Finish(int slot);
    void Pop10_Fly(int slot);
    void Pop10_Start(int slot);
    void Pop10_Update(int slot);
    void Pop09_Finish(int slot);
    void Pop09_Fly(int slot);
    void Pop09_Start(int slot);
    void Pop09_Update(int slot);
    void Pop08_Finish(int slot);
    void Pop08_Fly(int slot);
    void Pop08_Start(int slot);
    void Pop08_Update(int slot);
    void Pop07_Finish(int slot);
    void Pop07_Fly(int slot);
    void Pop07_Start(int slot);
    void Pop07_Update(int slot);
    void Pop06_Finish(int slot);
    void Pop06_Fly(int slot);
    void Pop06_Start(int slot);
    void Pop06_Update(int slot);
    void Pop05_Finish(int slot);
    void Pop05_Fly(int slot);
    void Pop05_Start(int slot);
    void Pop05_Update(int slot);
    void Pop04_Finish(int slot);
    void Pop04_Fly(int slot);
    void Pop04_Start(int slot);
    void Pop04_Update(int slot);
    void Pop03_Finish(int slot);
    void Pop03_Fly(int slot);
    void Pop03_Start(int slot);
    void Pop03_Update(int slot);
    void Pop02_Finish(int slot);
    void Pop02_Fly(int slot);
    void Pop02_Start(int slot);
    void Pop02_Update(int slot);
    void Pop01_Finish(int slot);
    void Pop01_Fly(int slot);
    void Pop01_Start(int slot);
    void Pop01_Update(int slot);
    void Pop00_Finish(int slot);
    void Pop00_Fly(int slot);
    void Pop00_Start(int slot);
    void Pop00_Update(int slot);
    void UpdatePops();
    void SpawnPops(int n);
    void CheckRoundOver();
    void CheckPair();
    void UpdateNotes();
    void RevealUnmatched();
    void Note_StateScroll(int slot);
    void Note_StateClosing(int slot);
    void Note_StateOpen(int slot);
    void Note_StateOpening(int idx);
    void Note_StateWait(int slot);
    void DealNotes();
    void ResetRound();
};

typedef char dScMgSound_c_size_must_be_0x562c[sizeof(dScMgSound_c) == 0x562c ? 1 : -1];

#endif
