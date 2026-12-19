//cpp
/* Pair-match minigame scene 2: 25 functions. The board is 40 card objects
 * on an intrusive doubly-linked list.
 *
 * Functions run in REVERSE of ROM order (highest address first); do not
 * reorder. There is no opt_propagation pragma: it applies to the whole
 * file, and turning it off breaks four other functions.
 *
 * leftovers:
 *   - the ov004 helpers and the data_ov006 globals are unnamed in
 *     symbols.txt.
 */

#define MCARLO2_BOARD_COLS   5
#define MCARLO2_BOARD_CARDS  20 /* the board is 5 columns x 4 rows */
#define MCARLO2_DECK_CARDS   40
#define MCARLO2_CARD_STEP_X  32 /* column spacing of the board, in pixels */
#define MCARLO2_BOARD_LEFT   0x30
#define MCARLO2_ROW_STEP_Y   0x30
#define MCARLO2_BOARD_ROWS   4
#define MCARLO2_NUM_FACES    10  /* entries of sMCarlo2FaceCounts */
#define MCARLO2_LAST_BOARD_STEP 9
#define MC2_ROUND_INITIAL_DEAL 2 /* UpdateState: the first board is dealt row by row */
#define MC2_ROUND_PLAY        3  /* cards are revealed and picked */
#define MC2_ROUND_WAIT_DEALER 4  /* CanEndState: waits for the dealer to be idle */
#define MC2_ROUND_WAIT_TOUCH  5  /* waits for a tap, then flips the dealt cards */
#define MC2_ROUND_FLIPPED     6  /* waits MCARLO2_HALF_SECOND_FRAMES, then the round may end */
#define MCARLO2_TOP_SCREEN_Y_OFFSET 0x20
#define MCARLO2_OBJ_PLTT_BYTES 0x100
#define MCARLO2_START_STOCK  10 /* mCredits when the minigame starts */
#define MCARLO2_HALF_SECOND_FRAMES 30
#define MCARLO2_REVEAL_FROM  10 /* the dealer reveals the deck while 11 to 18 cards are on the board */
#define MCARLO2_REVEAL_COUNT 2 /* cards the dealer reveals per StartReveal call */
#define MCARLO2_REVEAL_TO    18
#define MCARLO2_DECK_X       232
#define MCARLO2_DECK_NUMBER_Y 0x28
#define MCARLO2_DECK_ICON_Y  24
#define MCARLO2_BLINK_X      0xe0
#define MCARLO2_BLINK_Y      0xa0
#define MCARLO2_DECK_PILE_X  0x70
#define MCARLO2_DEAL_SPEED   0x124 /* the factor (20.12) mStep.Scale applies to the vector to the slot */
#define MCARLO2_ADJACENT     2     /* cards within this many columns and rows form a pair */
#define MCARLO2_TOUCH_X_MIN  7     /* a tap hits a card when (tap - card pos) is within (7, 0x28) in x and (0, 0x31) in y */
#define MCARLO2_TOUCH_X_END  0x28
#define MCARLO2_TOUCH_Y_END  0x31
#define MCARLO2_PAIR_DELAY_FRAMES 32
#define MCARLO2_BLINK_BIT    8     /* gGlobalTimer bit that makes a selected card flash */
#define MCARLO2_FLIP_FRAMES  5     /* sprite frames per card face */
#define MCARLO2_SPRITE_CENTER 0x18

#include "dScMgMCarlo2_c.h"
#include "nitro/hw/registers.h"
#include "dScMgCard_c.h"
#include "types.h"
#include "decl_common.h"
#include "PlayerInput.h"
#include "Sound.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx_bgcnt.h"
#include "math/CalcLib.h"
#include "Vector2.h"
#include "sound_data.h"
#include "mg_limits.h"

/* A card's state (mState) and the board's 5x4 slots */
#define MC2_CARD_WAITING 0
#define MC2_CARD_DEALING 1
#define MC2_CARD_IDLE    2
#define MC2_CARD_PICKED  3
#define MC2_CARD_SLIDING 4
#define MC2_CARD_LEAVING 5
#define MC2_BOARD_SLOTS  0x14
#define MC2_LAST_SLOT    0x13

/* Asset ids loaded by id, with the names the other loaders of the same file give them. */
#define ASSET_D_2D_MG_CARD_NCL_BIN 0x00bb

extern "C" void RenderOamMainScreen(OamAttr *oam, int, int, int, int);
extern "C" void Hud_RenderSprite(OamAttr *attr, int, int, int, int);
extern "C" void Mg_CommitRecords(void);
extern "C" s32 GetGameLanguage(void);

/* sMCarlo2Cards is the head of the live card list and _02142568 its
 * tail (SetupBoard builds it); _0214256c heads the list of cleared cards,
 * which UpdateBoard deals back onto the tail. _02142570 and _02142574 are the
 * first and second card picked, and _02142578 is the card in slot 19, the
 * last one on the board, where the draw passes start. */

/* Globals that decl_common.h does not already declare with these types. */

extern dMgMCarlo2CardObj_c *sMCarlo2CardTail;

extern dMgMCarlo2CardObj_c *sMCarlo2CardHead;

extern dMgMCarlo2CardObj_c *sMCarlo2FirstPick;

extern dMgMCarlo2CardObj_c *sMCarlo2SecondPick;

extern dMgMCarlo2CardObj_c *sMCarlo2CardsTail;

extern dMgMCarlo2CardObj_c *sMCarlo2Cards;

extern s16 sMCarlo2BoardDelay[];
/* frames left before the pair resolves  */
extern s16 sMCarlo2CardsMoving;
/* pieces still animating                */
extern s16 sMCarlo2BoardStep;
/* difficulty row into sMCarlo2BoardRows */
extern int sMCarlo2FaceCounts[];
/* per-face weights the picker draws from  */
extern OamAttr *sMgCardSprites[];

/* Twenty-three sprite words. The static initializer copies them out of
 * sMgCardSprites in this order; an in-order copy does not. */
extern OamAttr *sMCarlo2CardSprites[23];

extern unsigned short sMCarlo2CardFrameSprites[];

extern "C" {
/* Starting per-face weights, copied into sMCarlo2FaceCounts. */
extern const int sMCarlo2StartFaceCounts[10] = {8, 8, 8, 8, 8, 0, 0, 0, 0, 0};

/* Weight added to each face, one row per difficulty step. */
extern const int sMCarlo2BoardRows[10][10] = {
    {4, 4, 4, 4, 4, 0, 0, 0, 0, 0}, {2, 2, 4, 4, 4, 4, 0, 0, 0, 0}, {2, 2, 2, 2, 4, 4, 4, 0, 0, 0},
    {2, 2, 2, 2, 2, 2, 4, 4, 0, 0}, {0, 4, 2, 2, 2, 2, 2, 2, 4, 0}, {2, 0, 4, 2, 2, 2, 2, 2, 2, 2},
    {2, 2, 0, 4, 2, 2, 2, 2, 2, 2}, {2, 2, 2, 0, 4, 2, 2, 2, 2, 2}, {2, 2, 2, 2, 0, 4, 2, 2, 2, 2},
    {2, 2, 2, 2, 2, 2, 2, 2, 2, 2},
};

/* Card tile file ids, indexed by GetGameLanguage. */
int sMCarlo2CardNcgByLanguage[5] = {186, 188, 183, 184, 185};
}

extern int gGlobalTimer;

extern unsigned char gSubScreenLayers;

extern unsigned char gMainScreenLayers;
extern "C" {
void *LoadFile(int handle);

void DecompressLZ16(void *src, void *dst);
}

void LoadCard2SubBg3(void *);
void Dealer_StartShuffle(Dealer *dealer, int unused, short count, s16 *counter);
int Dealer_IsIdle(Dealer *dealer);
extern "C" {
void Dealer_Draw(void *t);
}
extern "C" {
int Dealer_Load(void *t);
}

/* C++ linkage: the reference parameters are part of the ROM names. */

dMgMCarlo2CardObj_c::dMgMCarlo2CardObj_c()
    : mPrev(0), mNext(0)
{
}

/* `new` inlines the implicit constructor: the base chain, this class's
   vptr, then mDealer and the card array in declaration order. */
void *dScMgMCarlo2_c_classInit() {
    return new dScMgMCarlo2_c;
}

/* Slot 0. Loads the card tiles and palette, sets up the shared table, and
 * deals the first board through the slot-18 reset. */
s32 dScMgMCarlo2_c::InitResources()
{
    int lang;
    void *tiles, *palette;
    Mg_SetTopScreenYOffset(MCARLO2_TOP_SCREEN_Y_OFFSET);
    LoadCard2SubBg3(this);
    lang = GetGameLanguage();
    tiles = LoadFile(sMCarlo2CardNcgByLanguage[lang]);
    palette = LoadFile(ASSET_D_2D_MG_CARD_NCL_BIN);
    DecompressLZ16(tiles, G2_GetOBJCharPtr());
    DecompressLZ16(tiles, G2S_GetOBJCharPtr());
    GX_LoadOBJPltt(palette, 0, MCARLO2_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(palette, 0, MCARLO2_OBJ_PLTT_BYTES);
    Deallocate(tiles);
    Deallocate(palette);
    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_BG3 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);
    G2S_SetBG1Priority(0);
    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;
    Mg_PlaceBannersOnTopScreen();
    StartRound(-1);
    this->mTimer = 0;
    this->mCredits = MCARLO2_START_STOCK;
    this->mCreditsShown = this->mCredits;
    return 1;
}

/* Resets the whole board: rebuild the 40 pieces, clear the match latch,
 * re-arm the shared table, then hand the score display a zero. */
void dScMgMCarlo2_c::StartRound(int /* arg */)
{
    dScMgMCarlo2_c::SetupBoard(mArray);
    sMCarlo2PickAllowed = 0;
    mDealCount = 0;
    mDealer.mReserved = 1;
    mDealer.StartShuffle(4 /* shuffle rounds */, 4 /* deal signals */, &mDealCount);
    mDealer.mHand = 1;
    mTimer = 0;
    Mg_SubmitScore(0);
    mRoundState = 1;
}

int dScMgMCarlo2_c::CanEndState(int /* mode */)
{
    short state = mRoundState;
    switch (state) {
    case MC2_ROUND_WAIT_DEALER:
        if (mDealer.IsIdle() != 0) {
            mRoundState++;
        }
        break;
    case MC2_ROUND_WAIT_TOUCH: {
        unsigned char idx = gActivePlayerSlot;
        /* Nested on purpose: `found = A && B` lets the compiler drop the
         * variable, and the ROM keeps it. */
        int found = 0;
        if (gTouchInfo[idx].held != 0) {
            found = gTouchInfo[idx].edge != 0;
        }
        if (found != 0) {
            short *p;
            Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
            mTimer = MCARLO2_HALF_SECOND_FRAMES;
            dScMgMCarlo2_c::FlipDealtCards();
            p = &mRoundState;
            *p += 1;
        }
        break;
    }
    case MC2_ROUND_FLIPPED:
    default:
        if (ApproachLinear2(mTimer, 0, 1) != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

static inline int HasSelectedPair() {
    return sMCarlo2FirstPick != 0 && sMCarlo2SecondPick != 0;
}

/* Slot 6. sMCarlo2DealProgress is the dealt-card count, shifted left 12. */
s32 dScMgMCarlo2_c::Behavior()
{
    switch (mRoundState) {
    case 1:
        mRoundState++;
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        /* fall through */
    case MC2_ROUND_INITIAL_DEAL:
        sMCarlo2DealProgress = mDealCount * MCARLO2_BOARD_COLS << 12;
        if (mDealCount == MCARLO2_BOARD_ROWS) {
            if (dScMgMCarlo2_c::BoardBusy() == 0) {
                mDealCount = 0;
                mRoundState++;
            }
        }
        break;
    case MC2_ROUND_PLAY:
        if (dScMgMCarlo2_c::BoardReady() == 0) {
            int dealt;
            if (sMCarlo2PickAllowed == 1)
                sMCarlo2PickAllowed = 0;
            dealt = sMCarlo2DealProgress >> 12;
            if (sMCarlo2DeckSize != 0 && dealt > MCARLO2_REVEAL_FROM && dealt <= MCARLO2_REVEAL_TO && mDealer.IsIdle() != 0) {
                mDealCount = 0;
                mDealer.mReserved = 0;
                mDealer.StartReveal(MCARLO2_REVEAL_COUNT, &mDealCount); /* with exactly this many cards left in the deck the dealer ends on deal_end */
                if (sMCarlo2DeckSize == MCARLO2_REVEAL_COUNT)
                    mDealer.mHand = 0;
            } else {
                int lim = mDealCount + MCARLO2_REVEAL_TO;
                if (dealt >= lim) {
                    if (!HasSelectedPair())
                        sMCarlo2DealProgress = lim << 12;
                }
            }
        } else {
            if (sMCarlo2PickAllowed == 0) {
                if (dScMgMCarlo2_c::HasRemovablePair() != 0) {
                    sMCarlo2PickAllowed = 1;
                } else {
                    if (sMCarlo2CardsWanted != 0) {
                        if (mDealer.mHand == 1) {
                            mDealer.mHand = 0;
                        } else if (mDealer.IsIdleAtRest() != 0) {
                            mDealer.PlayLose();
                            Mg_SetSharedState(MG_STATE_GAME_OVER);
                            mPromptEnabled = 0;
                            mRoundState++;
                        }
                    }
                    sMCarlo2PickAllowed = 0;
                }
            }
        }
        break;
    }

    mDealer.Update();
    dScMgMCarlo2_c::UpdateBoard();
    return 1;
}

/* Slot 9. Draws the score, then the cards still moving, then the settled
 * ones. Both passes walk mPrev from sMCarlo2CardsTail. */
s32 dScMgMCarlo2_c::Render()
{
    short score;
    dMgMCarlo2CardObj_c *lifted;
    int i;
    int j;
    dMgMCarlo2CardObj_c *flat;

    Camera_InitDealerView(&mCamera);

    score = sMCarlo2Score;
    if (score > MG_COUNTER_MAX)
        score = MG_COUNTER_MAX;
    Mg_DrawNumber(MCARLO2_DECK_X, MCARLO2_DECK_NUMBER_Y, score, 1, -1, 0, 0);

    RenderOamMainScreen(sMCarloHudSprite, MCARLO2_DECK_X, MCARLO2_DECK_ICON_Y, -1, -1);

    if (this->mRoundState == MC2_ROUND_WAIT_TOUCH)
        DrawBlinkSprite(MCARLO2_BLINK_X, MCARLO2_BLINK_Y);

    lifted = sMCarlo2CardsTail;
    for (i = 0; i < MCARLO2_BOARD_CARDS; i++) {
        if (lifted == 0)
            break;
        if (lifted->mStep.y > 0)
            lifted->Render();
        lifted = lifted->mPrev;
    }

    flat = sMCarlo2CardsTail;
    for (j = 0; j < MCARLO2_BOARD_CARDS; j++) {
        if (flat == 0)
            break;
        if (flat->mStep.y == 0)
            flat->Render();
        flat = flat->mPrev;
    }

    mDealer.Draw();
    return 1;
}

/* Slot 3. */
s32 dScMgMCarlo2_c::CleanupResources()
{
    Mg_CommitRecords();
    return 1;
}

void dMgMCarlo2CardObj_c::Init(int slot){
    mSlot = slot;
    if (slot >= MC2_BOARD_SLOTS) {
        mDealDelay = 1;
    } else {
        mDealDelay = (((slot % MCARLO2_BOARD_COLS) << 1) + 1);
    }
    mLift = 0;
    if (slot == MC2_LAST_SLOT)
        sMCarlo2CardsTail = this;
    mVisible = 1;
    mStep.x = 0;
    mStep.y = 0;
    mState = MC2_CARD_WAITING;
    mFace = dScMgMCarlo2_c::DrawCardValue();
    mNext = 0;
    mPrev = mNext;
}

void dMgMCarlo2CardObj_c::DealIn(int slot)
{
    Vector2 delta;

    if (slot >= MC2_BOARD_SLOTS)
        return;

    if (mSlot >= MC2_BOARD_SLOTS) {
        mPos.x = (MCARLO2_DECK_PILE_X - ((sMCarlo2DeckSize >> 2) << 1)) << 12; /* the pile shifts left 2 px per 4 cards */
        mPos.y = -FX32_CONST(48);
        sMCarlo2CardsTail = this;
        mState = MC2_CARD_DEALING;
    } else if (mState == MC2_CARD_WAITING) {
        mPos.x = (MCARLO2_DECK_PILE_X - ((sMCarlo2DeckSize >> 2) << 1)) << 12; /* the pile shifts left 2 px per 4 cards */
        mPos.y = -FX32_CONST(48);
        mState = MC2_CARD_SLIDING;
        sMCarlo2CardsMoving++;
    } else {
        mState = MC2_CARD_SLIDING;
        sMCarlo2CardsMoving++;
    }

    mTarget.x = ((slot % MCARLO2_BOARD_COLS) * MCARLO2_CARD_STEP_X + MCARLO2_BOARD_LEFT) << 12;
    mTarget.y = ((slot / MCARLO2_BOARD_COLS) * MCARLO2_ROW_STEP_Y) << 12;
    mSlot = slot;

    delta.SetDiff(&mTarget, &mPos);

    mStep = delta;
    mStep.Scale(MCARLO2_DEAL_SPEED);

    if (mStep.x < 0)
        mStep.x = -mStep.x;
    if (mStep.y < 0)
        mStep.y = -mStep.y;
}

void dMgMCarlo2CardObj_c::FlipAway(int order) {
    mDealDelay = ((MCARLO2_BOARD_COLS - 1 - order % MCARLO2_BOARD_COLS) * 2);
    mState = MC2_CARD_LEAVING;
}

int dMgMCarlo2CardObj_c::IsPairWith(dMgMCarlo2CardObj_c *other)
{
    int mine, theirs, dx, dy;
    if (other->mFace == mFace) {
        theirs = other->mSlot;
        mine = mSlot;
        dx = mine % MCARLO2_BOARD_COLS - theirs % MCARLO2_BOARD_COLS;
        dy = mine / MCARLO2_BOARD_COLS - theirs / MCARLO2_BOARD_COLS;
        if (dx < 0)
            dx = -dx;
        if (dx < MCARLO2_ADJACENT) {
            if (dy < 0)
                dy = -dy;
            if (dy < MCARLO2_ADJACENT)
                return 1;
        }
    }
    return 0;
}

int dMgMCarlo2CardObj_c::HitTest()
{
    u8 idx;
    int touching;
    int dx, dy;

    if (sMCarlo2PickAllowed == 0)
        return 0;
    if (dScMgMCarlo2_c::BoardBusy() == 0) {
        touching = 0;
        idx = gActivePlayerSlot;
        if (gTouchInfo[idx].held) {
            if (gTouchInfo[idx].edge)
                touching = 1;
        }
        if (touching != 0) {
            dx = gTouchInfo[idx].x - (mPos.x >> 12);
            dy = gTouchInfo[idx].y - (mPos.y >> 12);
            if (dx > MCARLO2_TOUCH_X_MIN && dx < MCARLO2_TOUCH_X_END && dy > 0 && dy < MCARLO2_TOUCH_Y_END)
                return 1;
        }
    }
    return 0;
}

void dMgMCarlo2CardObj_c::Update(int slot)
{
    switch (mState) {
    case MC2_CARD_WAITING:
        mDealDelay--;
        if (mDealDelay != 0)
            return;
        sMCarlo2DeckSize--;
        DealIn(slot);
        return;
    case MC2_CARD_IDLE:
        if (mSlot != slot) {
            DealIn(slot);
            return;
        }
        if (HitTest() == 0)
            return;
        if (sMCarlo2FirstPick == 0) {
            sMCarlo2FirstPick = this;
            mState = MC2_CARD_PICKED;
            Sound::PlayBank2_2D(NCS_SE_MGM_C_TOUCH);
            return;
        }
        if (IsPairWith(sMCarlo2FirstPick) != 0) {
            sMCarlo2SecondPick = this;
            sMCarlo2BoardDelay[0] = MCARLO2_PAIR_DELAY_FRAMES;
            mState = MC2_CARD_PICKED;
            Sound::PlayBank2_2D(NCS_SE_MGM_C_SOROU);
            return;
        }
        sMCarlo2FirstPick->mState = MC2_CARD_IDLE;
        sMCarlo2FirstPick = 0;
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        return;
    case MC2_CARD_PICKED:
        if (HitTest() == 0)
            return;
        mState = MC2_CARD_IDLE;
        if (sMCarlo2FirstPick != this)
            return;
        if (sMCarlo2SecondPick != 0)
            return;
        Sound::PlayBank2_2D(NCS_SE_MGM_C_CANCEL);
        sMCarlo2FirstPick = 0;
        return;
    case MC2_CARD_DEALING:
    case MC2_CARD_SLIDING:
        ApproachLinear(mPos.x, mTarget.x, mStep.x);
        ApproachLinear(mPos.y, mTarget.y, mStep.y);
        ApproachLinear(mLift, FX32_CONST(4), FX32_CONST(0.1875));
        if (mPos.Dist(&mTarget) != 0)
            return;
        if (mLift != FX32_CONST(4))
            return;
        mState = MC2_CARD_IDLE;
        ApproachLinear2(sMCarlo2CardsMoving, 0, 1);
        mStep.x = 0;
        mStep.y = 0;
        return;
    case MC2_CARD_LEAVING:
        if (ApproachLinear2(mDealDelay, 0, 1) == 0)
            return;
        ApproachLinear(mPos.x, -FX32_CONST(48), FX32_CONST(16));
    }
}

void dMgMCarlo2CardObj_c::Render()
{
    unsigned char state;
    if (mVisible == 0) return;
    state = mState;
    if (state == MC2_CARD_WAITING) return;
    if (state == MC2_CARD_PICKED) {
        if ((gGlobalTimer & MCARLO2_BLINK_BIT) != 0)
            return;
    }
    {
        int idx = (mFace + 1) * MCARLO2_FLIP_FRAMES + (mLift >> 12);
        unsigned short sprite = sMCarlo2CardFrameSprites[idx];
        Hud_RenderSprite(sMCarlo2CardSprites[sprite], (mPos.x >> 12) + MCARLO2_SPRITE_CENTER, (mPos.y >> 12) + MCARLO2_SPRITE_CENTER,
                         -1, -1);
    }
}

void dScMgMCarlo2_c::SetupBoard(dMgMCarlo2CardObj_c* base)
{
    do {
        {
            s16 i = 0;
            do {
                sMCarlo2FaceCounts[i] = sMCarlo2StartFaceCounts[i];
                i = i + 1;
            } while (i < MCARLO2_NUM_FACES);
        }
        {
            s16 j = 0;
            dMgMCarlo2CardObj_c* p = base;
            do {
                p->Init(j);
                p = p + 1;
                j = j + 1;
            } while (j < MCARLO2_DECK_CARDS);
        }
        sMCarlo2CardTail = 0;
        sMCarlo2Cards = base;
        sMCarlo2CardHead = 0;
        sMCarlo2FirstPick = 0;
        sMCarlo2SecondPick = 0;
        sMCarlo2BoardDelay[0] = 0;
        sMCarlo2CardsMoving = 0;
        sMCarlo2CardsWanted = MCARLO2_DECK_CARDS;
        sMCarlo2DeckSize = MCARLO2_DECK_CARDS;
        sMCarlo2BoardStep = 0;
        sMCarlo2Score = 0;
        sMCarlo2DealProgress = 0;
        {
            s16 i = 0;
            dMgMCarlo2CardObj_c* h = base;
            do {
                dMgMCarlo2CardObj_c* t = &base[i + 1];
                dMgMCarlo2CardObj_c* save = h->mNext;
                h->mNext = t;
                t->mPrev = h;
                {
                    dMgMCarlo2CardObj_c* u = t->mNext;
                    if (u != 0) {
                        do { t = u; u = u->mNext; } while (u != 0);
                    }
                }
                t->mNext = save;
                if (t->mNext == 0)
                    sMCarlo2CardTail = t;
                h = h + 1;
                i++;
            } while (i < MCARLO2_DECK_CARDS - 1);
        }
    } while (HasRemovablePair() == 0);
}

int dScMgMCarlo2_c::HasRemovablePair()
{
    dMgMCarlo2CardObj_c *p, *q;
    p = sMCarlo2Cards;
    while (p != 0 && p->mSlot < MCARLO2_BOARD_CARDS) {
        q = p->mNext;
        while (q != 0 && q->mSlot < MCARLO2_BOARD_CARDS) {
            if (p->IsPairWith(q) != 0) return 1;
            q = q->mNext;
        }
        p = p->mNext;
    }
    return 0;
}

int dScMgMCarlo2_c::BoardBusy() {
    int ret = 1;
    int dealt = (sMCarlo2DealProgress << 4) >> 0x10;
    int wanted = sMCarlo2CardsWanted;
    if (wanted > MC2_BOARD_SLOTS) wanted = MC2_BOARD_SLOTS;
    if (dealt == wanted && sMCarlo2CardsMoving == 0) {
        if (sMCarlo2FirstPick == 0 || sMCarlo2SecondPick == 0) {
            ret = 0;
        }
    }
    return ret;
}

/* One exit on purpose: early `return 0`s cost 8 bytes. */
int dScMgMCarlo2_c::BoardReady() {
    int dealt = (sMCarlo2DealProgress << 4) >> 16;
    int ready = 0;
    int wanted = sMCarlo2CardsWanted;

    if (wanted > MC2_BOARD_SLOTS) {
        wanted = MC2_BOARD_SLOTS;
    }
    if (dealt == wanted && sMCarlo2CardsMoving == 0 &&
        (sMCarlo2FirstPick == 0 || sMCarlo2SecondPick == 0)) {
        ready = 1;
    }
    return ready;
}

int dScMgMCarlo2_c::DrawCardValue(){
    unsigned char pick = 0;
    int total = 0;
    int i;
    for (i = 0; i < MCARLO2_NUM_FACES; i++)
        total += sMCarlo2FaceCounts[i];
    total = RAND_FX_SCALE(total);
    for (i = 0; i < MCARLO2_NUM_FACES; i++) {
        total -= sMCarlo2FaceCounts[i];
        if(total < 0){
            pick = i;
            sMCarlo2FaceCounts[i]--;
            break;
        }
    }
    return pick;
}

void dScMgMCarlo2_c::FlipDealtCards(){
    dMgMCarlo2CardObj_c *node = sMCarlo2Cards;
    short i = 0;
    if ((sMCarlo2DealProgress >> 12) <= 0)
        return;
    do {
        if(node == 0) return;
        node->FlipAway(i);
        i = i+1;
        node = node->mNext;
    } while (i < (sMCarlo2DealProgress >> 12));
}

void dScMgMCarlo2_c::UpdateBoard()
{
    dMgMCarlo2CardObj_c *head = sMCarlo2Cards;

    if (sMCarlo2FirstPick != 0 && sMCarlo2SecondPick != 0) {
        sMCarlo2BoardDelay[0] -= 1;
        if (sMCarlo2BoardDelay[0] == 0) {
            dMgMCarlo2CardObj_c* first;
            dMgMCarlo2CardObj_c* second;
            dMgMCarlo2CardObj_c* tail;
            dMgMCarlo2CardObj_c* next;
            s16 secondSlot = sMCarlo2SecondPick->mSlot;
            s16 firstSlot = sMCarlo2FirstPick->mSlot;
            if (firstSlot > secondSlot)
                sMCarlo2DealProgress = secondSlot << 12;
            else
                sMCarlo2DealProgress = firstSlot << 12;

            first = sMCarlo2FirstPick;
            if (sMCarlo2Cards == first)
                sMCarlo2Cards = first->mNext;
            if (sMCarlo2CardHead == first)
                sMCarlo2CardHead = first->mNext;
            if (sMCarlo2CardsTail == first)
                sMCarlo2CardsTail = first->mPrev;
            if (sMCarlo2CardTail == first)
                sMCarlo2CardTail = first->mPrev;
            if (first->mPrev != 0) first->mPrev->mNext = first->mNext;
            if (first->mNext != 0) first->mNext->mPrev = first->mPrev;
            first->mNext = 0;
            first->mPrev = first->mNext;

            second = sMCarlo2SecondPick;
            if (sMCarlo2Cards == second)
                sMCarlo2Cards = second->mNext;
            if (sMCarlo2CardHead == second)
                sMCarlo2CardHead = second->mNext;
            if (sMCarlo2CardsTail == second)
                sMCarlo2CardsTail = second->mPrev;
            if (sMCarlo2CardTail == second)
                sMCarlo2CardTail = second->mPrev;
            if (second->mPrev != 0) second->mPrev->mNext = second->mNext;
            if (second->mNext != 0) second->mNext->mPrev = second->mPrev;
            second->mNext = 0;
            second->mPrev = second->mNext;

            first = sMCarlo2FirstPick;
            tail = sMCarlo2CardHead;
            if (tail == 0) {
                sMCarlo2CardHead = first;
            } else {
                next = tail->mNext;
                if (next != 0) {
                    do { tail = next; next = next->mNext; } while (next != 0);
                }
                tail->mNext = first;
                first->mPrev = tail;
                first->mNext = 0;
            }

            second = sMCarlo2SecondPick;
            tail = sMCarlo2CardHead;
            if (tail == 0) {
                sMCarlo2CardHead = second;
            } else {
                next = tail->mNext;
                if (next != 0) {
                    do { tail = next; next = next->mNext; } while (next != 0);
                }
                tail->mNext = second;
                second->mPrev = tail;
                second->mNext = 0;
            }

            sMCarlo2SecondPick = 0;
            sMCarlo2FirstPick = 0;
            ApproachLinear2(sMCarlo2Score, MG_COUNTER_MAX, 2); /* the score ticks up 2 a frame */
            ApproachLinear2(sMCarlo2CardsWanted, 0, 2); /* the cards-wanted gauge drops 2 a frame */
            Mg_SubmitScore(sMCarlo2Score);

            if (sMCarlo2CardsWanted <= MC2_BOARD_SLOTS) {
                {
                    int i = 0;
                    s16 idx = sMCarlo2BoardStep;
                    do {
                        sMCarlo2FaceCounts[i] += sMCarlo2BoardRows[idx][i];
                        i += 1;
                    } while (i < MCARLO2_NUM_FACES);
                }
                {
                    dMgMCarlo2CardObj_c *p = sMCarlo2CardHead;
                    if (p != 0) {
                        do {
                            dMgMCarlo2CardObj_c* nxt = p->mNext;
                            if (sMCarlo2Cards == p)
                                sMCarlo2Cards = nxt;
                            if (sMCarlo2CardHead == p)
                                sMCarlo2CardHead = p->mNext;
                            if (sMCarlo2CardsTail == p)
                                sMCarlo2CardsTail = p->mPrev;
                            if (sMCarlo2CardTail == p)
                                sMCarlo2CardTail = p->mPrev;
                            if (p->mPrev != 0) p->mPrev->mNext = p->mNext;
                            if (p->mNext != 0) p->mNext->mPrev = p->mPrev;
                            p->mNext = 0;
                            p->mPrev = p->mNext;
                            p->Init((s16)(sMCarlo2CardTail->mSlot + 1));
                            {
                                dMgMCarlo2CardObj_c *h = sMCarlo2CardTail;
                                dMgMCarlo2CardObj_c* save = h->mNext;
                                h->mNext = p;
                                p->mPrev = h;
                                /* Splice p's chain in after the tail: walk to its
                                   last card and hang the old successor off that. */
                                dMgMCarlo2CardObj_c *last;
                                for (last = p; last->mNext != 0; last = last->mNext) {
                                }
                                last->mNext = save;
                                if (last->mNext == 0)
                                    sMCarlo2CardTail = last;
                            }
                            p = nxt;
                        } while (p != 0);
                    }
                }
                ApproachLinear2(sMCarlo2BoardStep, MCARLO2_LAST_BOARD_STEP, 1);
                sMCarlo2DeckSize += MC2_BOARD_SLOTS;
                sMCarlo2CardsWanted += MC2_BOARD_SLOTS;
            }
        }
        {
            s16 i = 0;
            if ((sMCarlo2DealProgress >> 12) <= 0)
                return;
            do {
                if (head == 0) return;
                if (head->mState == MC2_CARD_DEALING)
                    head->Update(i);
                i = i + 1;
                head = head->mNext;
            } while (i < (sMCarlo2DealProgress >> 12));
        }
    } else {
        int v = sMCarlo2CardsWanted;
        if (v > MC2_BOARD_SLOTS) v = MC2_BOARD_SLOTS;
        ApproachLinear(sMCarlo2DealProgress, v << 12, FX32_CONST(0.5));
        {
            s16 i = 0;
            if ((sMCarlo2DealProgress >> 12) <= 0)
                return;
            do {
                if (head == 0) return;
                head->Update(i);
                i = i + 1;
                head = head->mNext;
            } while (i < (sMCarlo2DealProgress >> 12));
        }
    }
}

dMgMCarlo2CardObj_c::~dMgMCarlo2CardObj_c()
{
}

/* The scene's D1 and D0 are not written out: ~dScMgMCarlo2_c is inline in
 * the header, so InitResources is the key function, and the vtable emitted
 * here makes the compiler emit both out of line in cartridge order. */

/* Retail copy order is not address order. mwcc emits __sinit_d_s_mg_m_carlo2.cpp. */
OamAttr *sMCarlo2CardSprites[23] = {
    sMgCardSprites[0],  sMgCardSprites[1],  sMgCardSprites[2],  sMgCardSprites[11],
    sMgCardSprites[12], sMgCardSprites[13], sMgCardSprites[14], sMgCardSprites[3],
    sMgCardSprites[4],  sMgCardSprites[5],  sMgCardSprites[6],  sMgCardSprites[9],
    sMgCardSprites[10], sMgCardSprites[7],  sMgCardSprites[8],  sMgCardSprites[15],
    sMgCardSprites[16], sMgCardSprites[17], sMgCardSprites[18], sMgCardSprites[19],
    sMgCardSprites[20], sMgCardSprites[21], sMgCardSprites[22],
};
