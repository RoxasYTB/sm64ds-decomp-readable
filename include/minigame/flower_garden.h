#ifndef DSCMGFLOWER_C_H
#define DSCMGFLOWER_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/flower_garden_face.h"
#include "engine/math/vector_2d.h"

struct dScMgFlower_c : dScMgSingle3DBase_c {
    virtual ~dScMgFlower_c();

    dScMgFlower_c();

    s32 InitResources();
    virtual void StartRound(int arg);
    s32 Behavior();
    s32 Render();

    void UpdatePetals();
    void DealPetals();

    struct Petal {
        Petal();
        ~Petal();

        u8 active;
        u8 released;
        u8 held;
        u8 counted;
        Vector2 pos;
        s32 driftX;
        s32 fallSpeed;
        s32 touchStartX;
        s32 touchStartY;
        u16 angle;
        u8 pad_1e[2];
    };
    static const int PETAL_NUM = 22;
    Petal mPetals[PETAL_NUM];
    FlowerFace mFace;   
    u8 pad_5fa4[0x14];
    Vector2 mCursor;    
    Vector2 mPrevCursor;
    s32 mHeldPetal;
    u8 mPetalToggle;    
    u8 mPetalsSettled;
    u8 pad_5fce[0x2];
    s32 mHintTimer;     
    s32 mResultTimer;
    s32 mPetalsLeft;    
    s32 mWinStreak;     
    s32 mLoseStreak;
    s32 mHoldTimer;     
    s32 mState;
    s32 mFaceSprite;    
    s32 mScore;
    u16 mBgScrollPhase; 
    u8 pad_5ff6[0x2];
};

typedef char dScMgFlower_c_petal_size_must_be_0x20[sizeof(dScMgFlower_c::Petal) == 0x20 ? 1 : -1];
typedef char dScMgFlower_c_size_must_be_0x5ff8[sizeof(dScMgFlower_c) == 0x5ff8 ? 1 : -1];

#endif
