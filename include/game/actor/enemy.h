#ifndef DENEMYBASE_C_H
#define DENEMYBASE_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"

#define YOSHI_EAT_STATE_NONE 0
#define YOSHI_EAT_STATE_SWALLOWED 1
#define YOSHI_EAT_STATE_HELD 2
#define YOSHI_EAT_STATE_SPAT_OUT 3

#define ENEMY_COIN_NONE 0
#define ENEMY_COIN_PLAIN 1
#define ENEMY_COIN_RED 2
#define ENEMY_COIN_BLUE 3

struct dCc_c;
struct dExtAnmModel_c;
struct daPly_c;
struct Vector3_16;
struct dBgCh_Actr;
struct dExtSimpleModel_c;
struct a1_;
struct a2_;
struct clsn_;
struct flags;
struct mm_;
struct outAngle_;
struct ww_;

extern "C" mHeap::Heap_t *GAME_HEAP_PTR;

struct dEnemyBase_c : dActor_c {
    Vector3 mFloorNormal;
    Vector3 mWallNormal;
    s16 mSpinRateX;
    s16 mSpinRateY;
    s16 mSpinRateZ;
    u8 pad_0f2[0x2];

    u32 mDormantFlags;

    u32 mDeathParticleID0;
    u32 mDeathParticleID1;

    u16 mStateTimer;
    u16 mDeathTimer;

    u16 mSpitOutTimer;

    u8 mCliffState;

    u8 mEatenByYoshi;

    u8 mCoinType;
    u8  pad_109[0x1];

    u8 mExtraCoinCount;
    u8  pad_10b[0x1];
    s32 mDeathState;

    dEnemyBase_c();

    virtual ~dEnemyBase_c();

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }

    int AngleAwayFromWallOrCliff(dBgCh_Actr & clsn_, short & outAngle_);
    int UpdateDeath(dBgCh_Actr & clsn_);
    int UpdateYoshiEat(dBgCh_Actr & clsn_);
    void UpdateWMClsn(dBgCh_Actr & clsn_, unsigned int sel);

    int IsGoingOffCliff(dBgCh_Actr &clsn_, fx32 down_, s16 maxSlope_, bool detectWater_,
                        bool allowObjFloor_, fx32 up_);
    void SpawnCoin();
    int SpawnParticlesIfHitOtherObj(dCc_c & clsn_);

    void SpawnMegaCharParticles(dActor_c &other_, char *p_);
    int UpdateKillByInvincibleChar(dBgCh_Actr &clsn_, dExtAnmModel_c &anim_, unsigned int flags_);

    void KillByInvincibleChar(const Vector3_16 &spin_, daPly_c &player_, fx32 unused_);
    int UpdateKillByWallOrGround(dBgCh_Actr *clsn, dExtSimpleModel_c *model, int flags);

    void KillByAttack(dActor_c *, dBgCh_Actr *);
    void StartStompDeath(dActor_c *, dBgCh_Actr *);
    void StartPunchDeath(dActor_c *, dBgCh_Actr *);
    void StartKickDeath(dActor_c *, dBgCh_Actr *);
    void StartFireDeath(dActor_c *, dBgCh_Actr *);
    void StartDiveDeath(dActor_c *, dBgCh_Actr *);
    void StartExplosionDeath(dActor_c *, dBgCh_Actr *);
    void StartShortKnockbackDeath(dActor_c *, dBgCh_Actr *);
    void StartInvincibleCharDeath(dActor_c *, dBgCh_Actr *);
    int UpdateStompDeath(dBgCh_Actr &);
    int UpdateKnockbackDeath(dBgCh_Actr &);
    int UpdateFireDeath(dBgCh_Actr &);
    int UpdateShortKnockbackDeath(dBgCh_Actr &);
    int UpdateInvincibleCharDeath(dBgCh_Actr &);

    void SetLowKnockback(dActor_c *);
    void SetHighKnockback(dActor_c *);
    int FinishStompDeath(int);
};

typedef char dEnemyBase_c_size_must_be_0x110[sizeof(dEnemyBase_c) == 0x110 ? 1 : -1];

#endif
