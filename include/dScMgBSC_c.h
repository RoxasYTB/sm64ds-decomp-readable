/* class dScMgBSC_c, real ROM name confirmed by tools/rtti_extract.py:
 * dScMgBSC_c : dScMgSingle3DBase_c, single edge, offset 0
 * (build/rtti.json). MG_BS_CARD is the ROM profile and Lucky Stars is its
 * English minigame identity; the unique factory is named
 * dScMgBSC_c_classInit from that profile+RTTI evidence.
 *
 * SIZE 0x51d0, from dScMgBSC_c_classInit's `_ZN7fBase_cnwEm(0x51d0)`.
 *
 * THE DEALER at 0x4f38: a Dealer (include/Dealer.h, 0x270 bytes), the
 * same record the card, roulette and memory scenes embed there.
 *
 * OWN TAIL, 0x51b8..0x51d0, all named: mState is the state number that
 * indexes the member-pointer state table sBSCStateTable; the state handlers below are that table's
 * entries. mStateTimer, mChosenCard, mOtherCard, mCardsDealt, mCardValue,
 * mCardFrame and mRevealTick are the deal/reveal/judge working state
 * those handlers read and write.
 *
 * The destructor's body is empty: the compiler tears down mCardPos
 * (__cxa_vec_cleanup with Vector2's destructor) and then mDealer, the
 * cartridge's order. The factory is `new dScMgBSC_c`, which builds them in
 * declaration order. dScMgBase_c, two levels up, provides operator new and
 * delete. */
#ifndef DSCMGBSC_C_H
#define DSCMGBSC_C_H
#include "dScMgSingle3DBase_c.h"
#include "Dealer.h"
#include "Vector2.h"

struct dScMgBSC_c : dScMgSingle3DBase_c {
    virtual ~dScMgBSC_c() {}

    /* --- this class's own vtable slots, named from the table ---
       Re-overrides of slots fBase_c already owns, NOT new virtuals: the
       table stays the base's width and no field moves. Declared AFTER the
       destructor so the destructor is still the first virtual declared. */
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();

    /* --- event handlers, this class's vtable slots 18/19/21 ---
       Named from the table (tools/rtti_vtables.py --own dScMgBSC_c), under
       dScMgBase_c.h's slot names. Slots 18 and 19 became
       overrides when upstream dScMgBase_c.h declared them virtual
       (2026-08-31). Both are re-overrides of base-owned slots, adding
       no table entry, spelled like the base-owned re-overrides above.
       StartRound is void -- this class's own bytes measured it (an
       int return reserves r0 and shifts the tail registers; retail uses
       r0 as scratch), and the base slot's int was amended to void on
       the same evidence, Coin's `return 0;` proving to be a
       transcription artifact. CanEndState is s32, matching the
       base's measured int (its ov004 base body ends `return 1;`).
       Slot 21 is also declared by dScMgBase_c, so OnDealDone is a
       void override. */
    virtual void StartRound(int mode);
    virtual s32 CanEndState(int mode);
    virtual void OnDealDone();

    enum State {
        STATE_DEAL_CARDS = 0,
        STATE_WAIT_DEAL,
        STATE_CHOOSE_CARD,
        STATE_MOVE_CARDS,
        STATE_WAIT_MOVE,
        STATE_REVEAL_CARDS,
        STATE_JUDGE_CARDS,
        STATE_WIN_REACTION,
        STATE_LOSE_REACTION,
        STATE_WAIT_WIN,
        STATE_WAIT_LOSE,
        STATE_RETURN_CARDS,
        STATE_WAIT_COINS,
        STATE_WAIT_RESULT
    };

    /* --- the state machine ---
       Fourteen entries of the member-pointer table sBSCStateTable,
       indexed by mState and dispatched from Behavior. The names are
       coined from what each state does: the ROM's own symbols here are
       address-only, so no recovered
       spelling exists to confirm or contradict them. States 7 and 8
       share StateTableReaction, 9 and 10 share StateWaitTable, 12 and 13
       share StateDone -- that pairing is the table's own, read off
       __sinit_ov006_0213326c's copy of the fourteen pair globals. */
    void StateDealCards();
    void StateWaitDeal();
    void StateChooseCard();
    void StateMoveCards();
    void StateWaitMove();
    void StateRevealCards();
    void StateJudgeCards();
    void StateTableReaction();
    void StateWaitTable();
    void StateReturnCards();
    void StateDone();

    Dealer mDealer;      /* 0x4f38 */
    Vector2 mCardPos[2]; /* 0x51a8 -- 1:4096 screen positions, see the banner */
    s32 mState;          /* 0x51b8 -- index into sBSCStateTable */
    s32 mStateTimer;     /* 0x51bc */
    s32 mChosenCard;     /* 0x51c0 */
    s32 mOtherCard;      /* 0x51c4 */
    s16 mCardsDealt;     /* 0x51c8 -- counter incremented by the dealer animation */
    u8 mCardValue[2];    /* 0x51ca */
    u8 mCardFrame[2];    /* 0x51cc */
    u8 mRevealTick;      /* 0x51ce -- advances the card frame every four ticks */
    u8 pad_51cf[1];      /* 0x51cf */
};

typedef char dScMgBSC_c_size_must_be_0x51d0[sizeof(dScMgBSC_c) == 0x51d0 ? 1 : -1];

#endif
