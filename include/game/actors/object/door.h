#ifndef DADOOR_C_H
#define DADOOR_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

class daPly_c;
struct ModelFile;

struct daDoor_c : dActor_c {
    dExtAnmModel_c mModel;

    dExtSimpleModel_c *mKeyModel;
    ModelFile *mKeyFile;

    void *mState;
    s8   mKeyModelIdx;

    u8   mTimer;
    u8   pad_146[0x2];

    virtual ~daDoor_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    u32 GetParam1() const;

    int St_CharIntro_Main(int p);
    int St_Wait_Main(int a1);
    int St_CharChange_Main(daPly_c *pl);
    void St_CharChange_Init(daPly_c *r1);
    int St_OpenClose_Main(daPly_c *player);
    int St_OpenClose_InitNearEnd();
    int St_OpenClose_Init(daPly_c *pl, int unused);
    int St_UnlockingWithKey_Main(daPly_c *a2);
    int St_UnlockingWithKey_Init(daPly_c *p);
    int St_UnlockingWithStar_Main(daPly_c *a2);
    int St_UnlockingWithStar_Init();
    int St_TalkingToPlayer_Main(daPly_c *r1);
    int St_TalkingToPlayer_Init();
    int St_StayClosed_Main(daPly_c *b);
    static int IsKuppaMsgBgmOver();
    static int FadeOutKuppaMsgBgm();
    static int UpdateKuppaMsgBgm();
    static void StartKuppaMsgBgm(int v);
    int UpdateCharIntro(daPly_c *player);
    void PlacePlayer(daPly_c *pl, Vector3 *a, Vector3 *b);
    int TryOpenDoor(void *r5, daPly_c *r4);
    int IsInFrontOfPlayer(daPly_c *r1);
    daPly_c *CalculateRelativePlayerPos();
    int SetState(void *p, int a2);
};

typedef char daDoor_c_size_must_be_0x148[sizeof(daDoor_c) == 0x148 ? 1 : -1];

#endif
