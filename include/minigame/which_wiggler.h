#ifndef DSCMGHANACHAN_C_H
#define DSCMGHANACHAN_C_H
#include "minigame/minigame_scene_base.h"

#include "engine/math/vector_2d.h"

struct dScMgHanachan_c : dScMgBase_c {
    virtual ~dScMgHanachan_c();
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    typedef void (dScMgHanachan_c::*Phase)();
    Phase mPhase;
    s32 mDelay;
    s32 mPhaseTimer; 

    s32 mTimeLeft;
    s32 mTimeTick;

    struct Wiggler {
        typedef void (Wiggler::*State)();
        State state;
        State saved;
        State sub;
        Vector2 seg[5];
        int speed;
        int speedTarget;
        int flower;
        int stretch[5];
        int popCount;
        int index;
        int voice;
        int voiceId;
        int decoy;
        u16 color;
        s16 aim;
        s16 timer;
        s16 ang[5];
        s16 bob;
        s16 bobRate;
        int round;
        s16 tries;
        s16 flash;
        s16 hold;
        u8 alive;
        u8 busy;
        u8 bloom;
        u8 face;
        u8 pad96[2];

        Wiggler() {}
        ~Wiggler() {}

        void Update();
        void StateHold();
        void StateMoveA();
        void StateWait();
        void StateMoveB();
        void MoveBounce();
        void CheckOffLeftA();
        void CheckOffLeftB();
        void TurnTowardAim();

        void UpdateSway();
        void Move();
        int HitTest(const Vector2 *);
        int IsStarVisible();
        void StopIfIdle();
        void OnTouched();
        void SetCruiseSpeed();
        void Retarget(int);
        int GetFrame(int);
        int GetFlag(int);
        int ClampToScreen();
        void DrawTarget();
        void DrawField();
        void StepSegmentsA();
        void StepSegmentsB();
        void StepSegmentsC();
        void StartPathA(int);
        void StartBounce(int);
        void StartPathB(int);
        void StartPathC(int);
        void Spawn(int, int);
    };
    Wiggler mWiggler[15];
    Wiggler *mTarget;
    u8 mHit;

    void Phase_NoneA();
    void Phase_NoneB();
    void Phase_WaitTouch();
    void BeginResultWait();
    void SetPhaseIdle();
    void Phase_Result();
    void BeginResult();
    void Phase_Play();
    void BeginPlay();
    void Phase_WaitIntro();
    void Phase_SetupRound();
};

typedef char
    dScMgHanachan_c_Phase_size_must_be_0x08[sizeof(dScMgHanachan_c::Phase) == 0x08 ? 1 : -1];
typedef char
    dScMgHanachan_c_wiggler_size_must_be_0x98[sizeof(dScMgHanachan_c::Wiggler) == 0x98 ? 1 : -1];
typedef char dScMgHanachan_c_size_must_be_0x4f68[sizeof(dScMgHanachan_c) == 0x4f68 ? 1 : -1];

#endif
