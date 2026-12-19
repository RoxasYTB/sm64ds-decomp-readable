/* class dScMgCard_c, real ROM name confirmed by tools/rtti_extract.py:
 * dScMgCard_c : dScMgSingle3DBase_c, single edge, offset 0
 * (build/rtti.json). MG_CARD is the ROM profile and Picture Poker is its
 * English minigame identity; the unique factory is named
 * dScMgCard_c_classInit from that profile+RTTI evidence.
 *
 * SIZE 0x539c, from dScMgCard_c_classInit's `_ZN7fBase_cnwEm(0x539c)`.
 *
 * THE DEALER at 0x4f38: a Dealer (include/Dealer.h, 0x270 bytes), the
 * same record the roulette, BSC, Monte Carlo and memory scenes embed there.
 * This scene writes its mHand and mReserved directly.
 *
 * THE TWO CARD HANDS, 0x51a8 and 0x5298: five 0x30-byte card objects each.
 * The element types are recovered below -- dMgCardObj_c for the hand at
 * 0x51a8, dMgDilarCardObj_c for the hand at 0x5298, both RTTI-confirmed --
 * and the members themselves carry those types here, so UpdateState's state
 * walks spell real member access (&mArray1[0].mState, mArray1[i].mState) and
 * the compiler folds each member+field address itself. Both classes declare
 * a destructor, so the compiler builds and tears down each hand through
 * __cxa_vec_ctor/__cxa_vec_cleanup with the classes' own C1 and D1.
 *
 * OWN TAIL, 0x5388..0x539c: nine fields are real matched access.
 *
 * THE DESTRUCTOR IS DEFINED INLINE, in the class body, and the ROM's own
 * emission order is why. Written out of line, mwcc emits the synthesized D0
 * AHEAD of the written D1; the cartridge has D1 first and D0
 * second, and rombuild's fail-closed isolate refuses a TU whose
 * licensed .text is not in ROM address order. Inline, the destructor cannot
 * be the key function; InitResources -- the next virtual declared, and
 * non-inline -- takes that role, and the TU that defines it emits
 * _ZTV11dScMgCard_c. Slots 16 and 17 name D1 then D0, odr-using both, so the
 * compiler emits the pair for us in cartridge order. It also removes the
 * homeless D2 entirely -- a base-object variant byte-identical to D1, with no
 * ROM address to claim and no inbound relocation. The body is empty: the
 * compiler destroys mArray2, mArray1 and then mDealer, in reverse member
 * order, as the cartridge does. No separate operator delete is needed --
 * dScMgBase_c, two levels up, already provides one.
 * Same recipe as include/dScMgMCarlo2_c.h, and for the same reason. */
#ifndef DSCMGCARD_C_H
#define DSCMGCARD_C_H
#include "dScMgSingle3DBase_c.h"
#include "Dealer.h"
#include "Vector2.h"

/* The card destructors are declared here and defined out of line at the
   bottom of src/minigames/d_s_mg_card.cpp. Defined inline, both D1s come
   out between the scene's D1 and D0, and the
   cartridge has them after the D0. The constructors are implicit; the
   factory's `new dScMgCard_c` generates both C1s. */
/* --- the card element classes ---------------------------------------------
   Both names are RTTI-confirmed. Both are polymorphic
   with EXACTLY three vtable slots, measured off the cartridge's own tables: slot 0 Render,
   slot 1 Update, slot 2 GetOffscreenY. NO virtual destructor -- the records
   are three slots wide and nothing in the range claims a D0.

   The slot names and every field name below are COINED from the matched
   bodies in src/minigames/d_s_mg_card.cpp -- the ROM's symbols for these
   functions are address-only, so no
   recovered spelling exists to confirm or contradict them. Render draws the
   card through the Hud_RenderSprite bank table; Update runs the card's own
   motion state machine; GetOffscreenY answers the off-screen y (-0x60000)
   that DealIn starts the card flying in from. The fields: the 1:4096
   fixed-point position (mPos); the deal/move target (mTarget) with its
   per-axis approach steps (mStep); the return/fly-away destination
   (mHome) -- SetHome writes it and states 7 and
   0xa fly toward it; the raise amount and its enable flag (mLift, mLiftFlag,
   0x4000 meaning fully raised, (mLift >> 12) indexing the flip frames);
   the fly-away stagger counter (mFlyDelay); the card's value byte (mValue,
   the weighted 0..5 draw), its state byte (mState) and the combo marker
   (mComboFlag) the hand evaluation sets on the cards forming the pair. */

struct dMgCardObj_c {
    ~dMgCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 GetOffscreenY();

    /* hand helpers reached on one card (not virtual, no table entry) */
    void DealIn(const s32 *src);
    void Redeal();
    void SetHome(s32 n);
    void FlyOff();

    Vector2 mPos;    /* 0x04 */
    Vector2 mTarget; /* 0x0c */
    Vector2 mStep;   /* 0x14 */
    Vector2 mHome;   /* 0x1c */
    s32 mLift;      /* 0x24 */
    s16 mFlyDelay;  /* 0x28 */
    u8  mValue;     /* 0x2a */
    u8  mState;     /* 0x2b */
    u8  mLiftFlag;  /* 0x2c */
    u8  mComboFlag; /* 0x2d */
    u8  pad_2e[0x2];/* 0x2e */
};

/* The dealer's hand. Same three slots, all three overridden, no new
   fields: the record is the same 0x30. */
struct dMgDilarCardObj_c : dMgCardObj_c {
    ~dMgDilarCardObj_c();

    virtual void Render();
    virtual void Update();
    virtual s32 GetOffscreenY();
};

typedef char dMgCardObj_c_size_must_be_0x30[sizeof(dMgCardObj_c) == 0x30 ? 1 : -1];
typedef char dMgDilarCardObj_c_size_must_be_0x30[sizeof(dMgDilarCardObj_c) == 0x30 ? 1 : -1];

struct dScMgCard_c : dScMgSingle3DBase_c {
    virtual ~dScMgCard_c() {}

    /* --- this class's own vtable slots, named from the table ---
       Re-overrides of slots fBase_c already owns, NOT new virtuals: the
       table stays the base's width and no field moves. Declared AFTER the
       destructor so the destructor is still the first virtual declared. */
    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);               /* slot 18 */
    virtual int  CanEndState(int mode);              /* slot 19 */

    virtual void OnDealDone();

    /* --- the round state machine and the dMeter_c column ---
       UpdateState is the one long switch on mState that Behavior drives
       every frame; RenderHud draws the chip column and the prompt sprite.
       Names coined from the bodies -- the ROM's symbols are address-only. */
    void UpdateState();
    void RenderHud();

    /* --- hand helpers, static: they take the hand they work on ---
       The register shape is the evidence: r0/r1 carry the hand pointers,
       not a this. Names coined from the bodies; see each definition in
       src/minigames/d_s_mg_card.cpp. */
    static int  CompareHands(const dMgCardObj_c *a, const dMgCardObj_c *b);
    static int  EvaluateHand(const dMgCardObj_c *hand, s16 *out);
    static void MarkSingles(dMgCardObj_c *hand);
    static int  ArrangeHand(dMgCardObj_c *hand);
    static void SettleHand(dMgCardObj_c *hand);
    static int  AllLifted(const dMgCardObj_c *hand);
    static int  AllInState(const dMgCardObj_c *hand, int state);
    static int  CountInState(const dMgCardObj_c *hand, int state);
    static int  FindInState(const dMgCardObj_c *hand, int state);
    static int  DrawCardValue();
    static void FillWeights(int v);

    Dealer mDealer;               /* 0x4f38 */
    dMgCardObj_c mArray1[5];      /* 0x51a8 -- the player's hand */
    dMgDilarCardObj_c mArray2[5]; /* 0x5298 -- the dealer's hand */
    s16 mState;              /* 0x5388 -- the round's step counter; UpdateState
                                is one long switch on it and mostly just `++`s it */
    s16 mStateTimer;         /* 0x538a -- reloaded (0x10, 0x14, 0x1e, 0x3c,
                                0x5a) on each step and run down to 0 before
                                mState advances */
    s16 mDealCount;          /* 0x538c -- [medium] cards still moving; the dealer counts it down */
    s16 mPlayerHandFace;     /* 0x538e -- face making the player's hand (EvaluateHand); 6 = none */
    s16 mPlayerHandFace2;    /* 0x5390 -- second face (two pair); 6 = none */
    s16 mDealerHandFace;     /* 0x5392 -- face making the dealer's hand; 6 = none */
    s16 mDealerHandFace2;    /* 0x5394 -- the dealer's second face; 6 = none */
    s16 mFrameCounter;       /* 0x5396 -- Behavior's only own statement is
                                `+= 1`; Render blinks on bit 3 */
    s16 mScore;              /* 0x5398 -- a high-water mark of dScMgBase_c's own
                                0xb4, pushed to the dMeter_c counter every frame */
    s8  mUnusedFlag;             /* 0x539a */
    u8  pad_539b[0x1];        /* 0x539b */
};

typedef char dScMgCard_c_size_must_be_0x539c[sizeof(dScMgCard_c) == 0x539c ? 1 : -1];

#endif
