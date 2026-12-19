#ifndef DSCMGSMARTBALL_C_H
#define DSCMGSMARTBALL_C_H
#include "minigame/minigame_scene_base.h"
#include "runtime/cxx_runtime.h"
#include "engine/math/vector_2d.h"

void SmartballObj_ElemDtor(void);

#define SMARTBALL_NUM_BALLS 13
#define SMARTBALL_NUM_KINOKOS 25
#define SMARTBALL_NUM_ANAS 8
#define SMARTBALL_NUM_PROPELLERS 3
#define SMARTBALL_NUM_DOKANS 6
#define SMARTBALL_NUM_PAKKUNS 3
#define SMARTBALL_NUM_PUSHSWITCHES 2
#define SMARTBALL_NUM_POPUPS 5
#define SMARTBALL_NUM_DUST 16
#define SMARTBALL_NUM_SPARKS 64
#define SMARTBALL_NUM_LINE_KINDS 4
#define SMARTBALL_NUM_AWARDS 3

struct cMgSmartball_spring_c;
struct cMgSmartball_ball_c;
struct cMgSmartball_kinoko_c;
struct cMgSmartball_ana_c;
struct cMgSmartball_propeller_c;
struct cMgSmartball_dokan_c;
struct cMgSmartball_pakkun_c;
struct cMgSmartball_pushswitch_c;
struct cMgSmartball_slot_c;
struct cMgSmartball_board_c;
struct cMgSmartball_wing_c;

struct SmartballSpark {
    s32 mOrigin[2];
    s32 mPos[2];
    s32 mVel[2];
    s32 mFrame;
    s32 mBursts;
    u8 mActive;
    u8 mAlt;
};

struct dScMgSmartball_c : dScMgBase_c {
    virtual ~dScMgSmartball_c();

    dScMgSmartball_c();

    virtual void StartRound(int arg);
    virtual int  OnGraphCallback3();
    virtual void InitSubScreenBg();
    s32  InitResources();
    void AfterCleanupResources(u32 vfSuccess);
    s32  Behavior();
    s32  Render();

    int  SparksActive();
    void EmitSparks(Vector2 *pair, int a3);
    void RenderSparks();
    void UpdateSparks();
    void ResetSparks();
    void EndRound();
    void ServeNextBall();
    void CountOut();
    void CountAward(int i);
    void CountDokan();
    void CountAna();
    void CountKinoko();
    void CountBingo();
    int  CountLine(int i);
    void CountCell();
    unsigned short GetTile(int *pos);
    void UpdateDust();
    void SpawnDust(int *origin);
    void UpdateScores();
    void EmitScore(Vector2 *src, int v2, int v3, int v5);
    void KickGate(int idx);
    int  IsTableAtRest();
    void ResolveBallPair(int b, int c, u8 *d, u8 *e);
    void CollideBalls();
    void SpawnObjects();

    s32 mPhase;

    s32 mServeIndex;

    s32 mBallCount;
    s32 mAnaCount;
    s32 mKinokoCount;
    s32 mPropellerCount;
    s32 mDokanCount;
    s32 mPakkunCount;
    s32 mPushSwitchCount;
    cMgSmartball_spring_c *mpSpring;
    cMgSmartball_ball_c *mpBalls[SMARTBALL_NUM_BALLS];
    cMgSmartball_kinoko_c *mpKinokos[SMARTBALL_NUM_KINOKOS];
    cMgSmartball_ana_c *mpAnas[SMARTBALL_NUM_ANAS];
    cMgSmartball_propeller_c *mpPropellers[SMARTBALL_NUM_PROPELLERS];
    cMgSmartball_dokan_c *mpDokans[SMARTBALL_NUM_DOKANS];
    cMgSmartball_pakkun_c *mpPakkuns[SMARTBALL_NUM_PAKKUNS];
    cMgSmartball_pushswitch_c *mpPushSwitches[SMARTBALL_NUM_PUSHSWITCHES];
    cMgSmartball_slot_c *mpSlot;
    cMgSmartball_board_c *mpBoard;
    cMgSmartball_wing_c *mpWing;

    s32 mGateLampTimer[2];

    s32 mPopupScore[SMARTBALL_NUM_POPUPS];
    s32 mPopupMultiplier[SMARTBALL_NUM_POPUPS];
    s32 mPopupAge[SMARTBALL_NUM_POPUPS];
    Vector2 mPopupPos[SMARTBALL_NUM_POPUPS];
    s32 mPopupDelay[SMARTBALL_NUM_POPUPS];

    u8 mDustActive[SMARTBALL_NUM_DUST];
    s32 mDustAge[SMARTBALL_NUM_DUST];
    Vector2 mDustPos[SMARTBALL_NUM_DUST];
    Vector2 mDustVel[SMARTBALL_NUM_DUST];

    u16 mBg1Map[0x400];
    u16 mBg2Map[0x400];
    s32 mRestFrames;

    s32 mDrainTimer;

    u8 mDraining;

    u8 mRoundEnded;
    s32 mResultTimer;

    s32 mCellTally;
    s32 mLineTally[SMARTBALL_NUM_LINE_KINDS];
    s32 mBingoTally;
    s32 mKinokoTally;
    s32 mAnaTally;
    s32 mDokanTally;
    s32 mAwardTally[SMARTBALL_NUM_AWARDS];
    s32 mOutTally;
    s32 mResultSlideX;
    SmartballSpark mSparks[SMARTBALL_NUM_SPARKS];
};

typedef char SmartballSpark_size_must_be_0x24[sizeof(SmartballSpark) == 0x24 ? 1 : -1];
typedef char dScMgSmartball_c_size_must_be_0x629c[sizeof(dScMgSmartball_c) == 0x629c ? 1 : -1];

#endif
