//cpp
/* The coin stack of the betting minigames: sMgCoins, twenty coin sprites.
 * Each coin runs its own state every frame (MgCoins_Update through
 * Sprite::Update) and is drawn by MgCoins_Draw while visible; the states slide
 * a coin toward a target, then hand it the next state. Over the array runs a
 * second machine, the step function sMgCoinsStep, which MgCoins_Update calls
 * once a frame and each step replaces when it is done. A sequence starts from
 * MgCoins_Reset, MgCoins_StartPayout, MgCoins_StartLose, MgCoins_StartSpend,
 * MgCoins_StartLoseOneMore, MgCoins_StartRefund, MgCoins_RaiseBet or
 * MgCoins_PlaceBet.
 *
 * The compiler emits the functions in reverse source order, so the file
 * lists them from the last one in the cartridge to the first. */

#define MGCOINS_POOL            20  /* coin sprites in play at once */
#define MGCOINS_BET_CAP         5
#define MGCOINS_STATUS_LOSE     2
#define MGCOINS_STATUS_PAYOUT   3
#define MGCOINS_STATUS_REFUND   4
#define MGCOINS_WAIT_SHORT      0x10 /* frames between coin steps; 0x3c is one second */
#define MGCOINS_WAIT_ONE_SECOND 0x3c
#define MGCOINS_WAIT_REFUND     0x1e
#define MGCOINS_WAIT_PAYOUT     0x18
#define MGCOINS_TOUCH_W         0x40 /* a tap in the top-left corner of this size (px) places a bet coin */
#define MGCOINS_TOUCH_H         0x50
#define MGCOINS_DELTA_PLUS_SPRITE 13 /* sMgCoinsDeltaSprites entries: the + and - signs */
#define MGCOINS_DELTA_MINUS_SPRITE 14
#define MGCOINS_DELTA_PLUS_COLOR 0x14 /* last argument of Mg_DrawBigNumber, per sign */
#define MGCOINS_DELTA_MINUS_COLOR 0x28
#define MGCOINS_DELTA_ICON_X    0x6e
#define MGCOINS_DELTA_SIGN_X    0x80
#define MGCOINS_DELTA_NUMBER_X  0x92
#define MGCOINS_DELTA_Y         0x60
#define MGCOINS_BUTTON_BLINK_BIT 0x10 /* gGlobalTimer bit that alternates the two button sprites */
#define MGCOINS_BUTTON_X        0x14
#define MGCOINS_BUTTON_Y        0x30
#define MGCOINS_LANE_WIDTH      16 /* each player's column is this wide */
#define MGCOINS_LANE_CENTER     8
#define MGCOINS_SPRITE_HALF     0x10 /* coins are placed this far above the screen top */
#define MGCOINS_WAIT_LAST_RETURN 0xc
#define MGCOINS_PAYOUT_STEP     8
#define MGCOINS_PAYOUT_COLUMNS  5   /* payout coins are laid out 5 per row */
#define MGCOINS_CENTER_X        0x80
#define MGCOINS_SCORING_CREDITS 2   /* Mg_GetScoringMode: the credits are submitted as the score */
#define MGCOINS_SPRITE_DELAY    20

#include "types.h"
#include "mg_number.h"
#include "PlayerInput.h"
#include "dScMgBase_c.h"
#include "OamAttr.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "math/Approach.h"
#include "Vector2.h"
#include "sound_data.h"

/* One of the twenty records at sMgCoins. Positions are fx32
   screen pixels (Draw puts the sprite at mPos >> 12). */
struct Sprite;
typedef void (Sprite::*SpriteFn)();
struct Sprite {
    Sprite();
    ~Sprite();

    void Reset();
    void Update();
    void Draw();
    void Hide();
    void Launch(Vector2 *);
    void SendOff();
    void Spend();
    void Return();
    void PlacePayout(Vector2 *);

    /* The states Update runs through mState. */
    void Move();
    void MoveThenBank();
    void MoveThenRise();
    void Rise();
    void MoveThenRiseSpent();
    void RiseSpent();
    void MoveThenRefund();
    void FlyToCounter();

    SpriteFn mState;   /* 0x00 run every frame by Update */
    Vector2 mPos;      /* 0x08 */
    Vector2 mTarget;   /* 0x10 */
    Vector2 mStep;     /* 0x18 per-frame step toward mTarget, both positive */
    s16 mDelay;        /* 0x20 frames to wait; also the rise counter */
    u8 mVisible;       /* 0x22 drawn while nonzero */
};

typedef char Sprite_size_must_be_0x24[sizeof(Sprite) == 0x24 ? 1 : -1];


extern "C" {
extern int GetGameLanguage(void);
extern void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);

extern void Mg_GainCredits(int c);
extern void Mg_LoseCredits(int x);
extern void Mg_DrawCreditsIcon(int a, int b, int c, int d);
extern int Mg_GetTopScreenYOffset(void);
extern int Mg_GetScoringMode(void);
extern void Mg_SubmitScore(int score);
extern void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, struct Matrix2x2 *d);
extern void Mg_DrawBigNumber(int a, int b, int c, int d, int e, int f, int g);

/* const folds Coin_Rise and Coin_RiseSpent. This int has to stay a load, in .rodata. */
#pragma define_section coinframes ".rodata" ".rodata" ".rodata" far_data
#pragma section coinframes begin
int sMgCoinRiseFrames = 20;
#pragma section coinframes end
int sMgCoinsBetCap = MGCOINS_BET_CAP;    /* cap MgCoins_AddBetCoin raises the count to */
int gMgCoinsShowDelta = 1; /* nonzero: sequences also show their count */
extern OamAttr *sMgCoinsButtonSpritesEnglish[];
extern OamAttr *sMgCoinsButtonSpritesSpanish[];
extern OamAttr *sMgCoinsButtonSpritesFrench[];
extern OamAttr *sMgCoinsButtonSpritesGerman[];
extern OamAttr *sMgCoinsButtonSpritesItalian[];
OamAttr **sMgCoinsButtonSprites[] = {
    sMgCoinsButtonSpritesEnglish, sMgCoinsButtonSpritesSpanish, sMgCoinsButtonSpritesFrench,
    sMgCoinsButtonSpritesGerman, sMgCoinsButtonSpritesItalian,
};
extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sMgCoinsDeltaSprites[] = {
    sMgTextSpritesEnglish, sMgTextSpritesSpanish, sMgTextSpritesFrench,
    sMgTextSpritesGerman,  sMgTextSpritesItalian,
};
short gMgCoinsStatus;      /* 1 when a sequence finishes; 2, 3, 4 while one runs */
int sMgCoinsDelta;         /* the count MgCoins_DrawDelta shows */
int sMgCoinsBetPlaced;     /* set once by MgCoins_PlaceBet */
int sMgCoinsSoundPending;  /* the sequence's sound is still to play */
int sMgCoinsLastLostAlt;   /* last sprite MgCoins_StepLoseOneMore stepped */
int sMgCoinsPayoutLeft;    /* count MgCoins_StartPayout lays out */
int sMgCoinsToStep;        /* sprites still to step */
int sMgCoinsIndex;         /* index of the sprite being stepped */
int sMgCoinsWait;          /* frames until the next step */
int sMgCoinsLastReturned;  /* last sprite MgCoins_StepRefund stepped */
int sMgCoinsLastSpent;     /* last sprite MgCoins_StepSpend stepped */
int sMgCoinsLaunchPending; /* a MgCoins_StepLaunchQuick run is pending */
int sMgCoinsLastLost;      /* last sprite MgCoins_StepLose stepped */
int gMgCoinsInPlay;        /* sprites in play */
int sMgCoinsSlowLaunches;  /* MgCoins_StepLaunchQuick steps this many with a delay */
void (*sMgCoinsStep)();    /* the current step; 0 when idle */
int sMgCoinsDeltaShown;    /* nonzero: MgCoins_Draw shows the count */
/* The address of sMgCoins[0].mVisible; the ROM indexes the
   array's visible bytes from it. */
extern unsigned char sMgCoinsVisible[];
extern int gGlobalTimer;
}
extern void MgCoins_StepPayoutFinish(void);
extern void MgCoins_StepPayoutNext(void);
extern void MgCoins_StepPayoutLayout(void);
extern void MgCoins_StepSpendHold(void);
extern void MgCoins_StepSpend(void);
extern void MgCoins_StepHoldThenFinish(void);
extern void MgCoins_StepLoseOneMore(void);
extern void MgCoins_StepLose(void);
extern void MgCoins_StepRefund(void);
extern void MgCoins_StepLaunchQuick(void);
extern void MgCoins_StepLaunch(void);
extern void MgCoins_AddBetCoin(void);
extern void MgCoins_DrawDelta(int arg);

/* The twenty sprites. mwcc builds them in this file's static initializer
 with __cxa_vec_ctor and registers their cleanup
   thunk, __arraydtor, which it emits after the initializer. */
Sprite sMgCoins[0x14];

/* Reset every sprite and the sequence state. */
void MgCoins_Reset(void) {
    int i;
    for (i = 0; i < MGCOINS_POOL; i++)
        sMgCoins[i].Reset();
    sMgCoinsIndex = 0;
    gMgCoinsInPlay = 0;
    sMgCoinsBetCap = MGCOINS_BET_CAP;
    sMgCoinsToStep = 0;
    sMgCoinsPayoutLeft = 0;
    sMgCoinsWait = 0;
    gMgCoinsStatus = 0;
    sMgCoinsBetPlaced = 0;
    sMgCoinsLaunchPending = 0;
    sMgCoinsSoundPending = 0;
    sMgCoinsDelta = 0;
    sMgCoinsDeltaShown = 0;
    gMgCoinsShowDelta = 0;
    sMgCoinsStep = 0;
}

/* One frame. A fresh touch inside the top-left 0x40 x 0x50 box adds a
   sprite (MgCoins_AddBetCoin) while that is allowed; then every sprite
   runs its state and the current step runs. */
void MgCoins_Update(void) {
    int i;
    Sprite *p;

    if (sMgCoinsBetPlaced == 0 && gMgCoinsInPlay != 0) {
        int idx = gActivePlayerSlot;
        int flag = gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0;
        if (flag) {
            int a = gTouchInfo[idx].x;
            int b = gTouchInfo[idx].y;
            if (a < MGCOINS_TOUCH_W && b < MGCOINS_TOUCH_H) { /* the corner of the screen that adds a bet coin */
                MgCoins_AddBetCoin();
            }
        }
    }

    p = sMgCoins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        p->Update();
        p++;
    }

    if (sMgCoinsStep != 0) {
        sMgCoinsStep();
    }
}

/* Draw the signed count on row 0x60: the sprite icon (Mg_DrawCreditsIcon)
   at x 0x6e, the per-language +0x34 graphic for arg >= 0 or +0x38 for
   arg < 0 at x 0x80, then |arg| at x 0x92. */
void MgCoins_DrawDelta(int arg) {
    int absv;
    int r4;
    OamAttr *gfx;

    if (arg < 0) absv = -arg; else absv = arg;

    if (arg >= 0) {
        int idx = GetGameLanguage();
        r4 = MGCOINS_DELTA_PLUS_COLOR;
        gfx = sMgCoinsDeltaSprites[idx][MGCOINS_DELTA_PLUS_SPRITE];
    } else {
        int idx = GetGameLanguage();
        r4 = MGCOINS_DELTA_MINUS_COLOR;
        gfx = sMgCoinsDeltaSprites[idx][MGCOINS_DELTA_MINUS_SPRITE];
    }

    Mg_DrawCreditsIcon(MGCOINS_DELTA_ICON_X, MGCOINS_DELTA_Y, 0, -1);
    Mg_RenderSubSpriteMtx(gfx, MGCOINS_DELTA_SIGN_X, MGCOINS_DELTA_Y, 0);
    Mg_DrawBigNumber(MGCOINS_DELTA_NUMBER_X, MGCOINS_DELTA_Y, absv, 0, -1, MG_BIGNUM_START, r4);
}

/* Draw: the touch button at (0x14, 0x30) while MgCoins_Update would
   take a touch, the count while sMgCoinsDeltaShown is set, then every
   sprite. */
void MgCoins_Draw(void) {
    int i;
    Sprite *p;
    if (sMgCoinsBetPlaced == 0 && gMgCoinsInPlay != 0) {
        if (gGlobalTimer & MGCOINS_BUTTON_BLINK_BIT) {
            Hud_RenderSprite(sMgCoinsButtonSprites[GetGameLanguage()][0], MGCOINS_BUTTON_X, MGCOINS_BUTTON_Y, -1, -1);
        } else {
            Hud_RenderSprite(sMgCoinsButtonSprites[GetGameLanguage()][1], MGCOINS_BUTTON_X, MGCOINS_BUTTON_Y, -1, -1);
        }
        Hud_RenderSprite(sMgCoinsButtonSprites[GetGameLanguage()][2], MGCOINS_BUTTON_X, MGCOINS_BUTTON_Y, -1, -1);
    }
    if (sMgCoinsDeltaShown != 0) {
        MgCoins_DrawDelta(sMgCoinsDelta);
    }
    for (p = sMgCoins, i = 0; i < MGCOINS_POOL; i++) {
        p->Draw();
        p++;
    }
}

/* Once: add up to n sprites, capped by the scene's mCredits, and start
   launching them (MgCoins_StepLaunch). */
void MgCoins_PlaceBet(int n) {
    dScMgBase_c *p;
    int v;
    if (sMgCoinsBetPlaced != 0)
        return;
    p = gMgScene;
    v = p ? p->mCredits : 0;
    if (n <= v)
        v = n;
    gMgCoinsInPlay += v;
    sMgCoinsStep = MgCoins_StepLaunch;
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_AUTOBET);
    sMgCoinsBetPlaced = 1;
}

/* Raise the count toward 5 by c and launch, the first c with a delay. */
void MgCoins_RaiseBet(int c) {
    sMgCoinsBetCap = MGCOINS_BET_CAP;
    ApproachLinear(gMgCoinsInPlay, MGCOINS_BET_CAP, c);
    sMgCoinsIndex = 0;
    sMgCoinsSlowLaunches = c;
    sMgCoinsLaunchPending = 1;
    sMgCoinsWait = 0;
    sMgCoinsStep = MgCoins_StepLaunchQuick;
}

/* Add one sprite and launch it, or play sound 0xe when the scene's mCredits
   is 0, the count is at its cap, or MgCoins_PlaceBet has run. Does
   nothing while a launch is pending (sMgCoinsLaunchPending). */
void MgCoins_AddBetCoin(void) {
    int x;
    if (gMgScene != 0) {
        x = gMgScene->mCredits;
    } else {
        x = 0;
    }
    if (x == 0) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        return;
    }
    if (sMgCoinsBetPlaced != 0 || gMgCoinsInPlay >= sMgCoinsBetCap) {
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
        return;
    }
    if (sMgCoinsLaunchPending != 0) {
        return;
    }
    sMgCoinsLaunchPending = 1;
    ApproachLinear(gMgCoinsInPlay, sMgCoinsBetCap, 1);
    sMgCoinsIndex = gMgCoinsInPlay - 1;
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_BET);
    sMgCoinsStep = MgCoins_StepLaunchQuick;
}

/* Step: every 0x18 frames send the next sprite to
   (index * 16 + 8, -Mg_GetTopScreenYOffset() - 16) until all sprites in play
   are out. */
void MgCoins_StepLaunch(void) {
    Vector2 in;
    int n;
    int idx;
    if (gMgCoinsInPlay <= sMgCoinsIndex) return;
    if (ApproachLinear(sMgCoinsWait, 0, 1) == 0) return;
    n = -Mg_GetTopScreenYOffset();
    idx = sMgCoinsIndex;
    n = (n - MGCOINS_SPRITE_HALF) << 12;
    in.x = (idx * 16 + 8) << 12; /* centres of 16 px slots */
    in.y = n;
    sMgCoins[idx].Launch(&in);
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_AUTOBET);
    {
        int b = sMgCoinsIndex;
        if (b == gMgCoinsInPlay - 1) {
            gMgCoinsStatus = 1;
            sMgCoinsStep = 0;
            return;
        }
        sMgCoinsIndex = b + 1;
        sMgCoinsWait = MGCOINS_WAIT_PAYOUT;
    }
}

/* Step: as MgCoins_StepLaunch, but only the first sMgCoinsSlowLaunches
   sprites wait 0x18 frames and play the sound; the rest go one per frame,
   with no wait or sound. */
void MgCoins_StepLaunchQuick(void) {
    Vector2 inA;
    Vector2 inB;
    if (gMgCoinsInPlay <= sMgCoinsIndex)
        return;
    if (sMgCoinsIndex < sMgCoinsSlowLaunches) {
        if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
            return;
        {
            int v1 = (-Mg_GetTopScreenYOffset() - MGCOINS_SPRITE_HALF) << 12;
            int v0 = (sMgCoinsIndex * MGCOINS_LANE_WIDTH + MGCOINS_LANE_CENTER) << 12;
            inA.x = v0;
            inA.y = v1;
        }
        sMgCoins[sMgCoinsIndex].Launch(&inA);
        Sound::PlayBank2_2D(NCS_SE_MGM_COIN_AUTOBET);
        sMgCoinsWait = MGCOINS_WAIT_PAYOUT;
        if (sMgCoinsIndex == gMgCoinsInPlay - 1) {
            sMgCoinsLaunchPending = 0;
            gMgCoinsStatus = 1;
            sMgCoinsStep = 0;
            return;
        }
        sMgCoinsIndex = sMgCoinsIndex + 1;
        return;
    }
    {
        int v1 = (-Mg_GetTopScreenYOffset() - MGCOINS_SPRITE_HALF) << 12;
        int v0 = (sMgCoinsIndex * MGCOINS_LANE_WIDTH + MGCOINS_LANE_CENTER) << 12;
        inB.x = v0;
        inB.y = v1;
        sMgCoins[sMgCoinsIndex].Launch(&inB);
    }
    sMgCoinsLaunchPending = 0;
    if (sMgCoinsIndex == gMgCoinsInPlay - 1) {
        gMgCoinsStatus = 1;
        sMgCoinsStep = 0;
        return;
    }
    sMgCoinsIndex = sMgCoinsIndex + 1;
}

/* Start MgCoins_StepLose over every sprite in play. */
void MgCoins_StartLose(void) {
    gMgCoinsStatus = MGCOINS_STATUS_LOSE;
    sMgCoinsWait = 0;
    sMgCoinsToStep = gMgCoinsInPlay;
    if (gMgCoinsShowDelta != 0) {
        sMgCoinsDelta = -gMgCoinsInPlay;
        sMgCoinsDeltaShown = 1;
    }
    sMgCoinsSoundPending = 1;
    sMgCoinsStep = MgCoins_StepLose;
}

/* Start MgCoins_StepSpend over x sprites. */
void MgCoins_StartSpend(int x) {
    int cond = gMgCoinsShowDelta;
    gMgCoinsStatus = MGCOINS_STATUS_LOSE;
    sMgCoinsWait = 0;
    sMgCoinsToStep = x;
    if (cond != 0) {
        sMgCoinsDelta = -x;
        sMgCoinsDeltaShown = 1;
    }
    sMgCoinsSoundPending = 1;
    sMgCoinsStep = MgCoins_StepSpend;
}

/* Start MgCoins_StepLoseOneMore with one more sprite still to step
   (sMgCoinsToStep + 1; 1 after a finished run). */
void MgCoins_StartLoseOneMore(void) {
    gMgCoinsStatus = MGCOINS_STATUS_LOSE;
    sMgCoinsWait = 0;
    sMgCoinsToStep = sMgCoinsToStep + 1;
    sMgCoinsSoundPending = 1;
    sMgCoinsStep = MgCoins_StepLoseOneMore;
}

/* Start MgCoins_StepRefund over every sprite in play, after 0x1e frames. */
void MgCoins_StartRefund(void) {
    gMgCoinsStatus = MGCOINS_STATUS_REFUND;
    sMgCoinsWait = MGCOINS_WAIT_REFUND;
    sMgCoinsToStep = gMgCoinsInPlay;
    sMgCoinsStep = MgCoins_StepRefund;
}

/* Step: every 0x10 frames send the current sprite off with
   Sprite::SendOff, walking the index down; then wait until the last
   one is hidden (mVisible 0) and hold 0x3c frames (MgCoins_StepHoldThenFinish). */
void MgCoins_StepLose(void) {
    if (sMgCoinsToStep > 0) {
        if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
            return;
        sMgCoins[sMgCoinsIndex].SendOff();
        if (sMgCoinsSoundPending != 0) {
            int t = gMgScene ? gMgScene->mCredits : 0;
            if (t != 0)
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN);
            else
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN2);
            sMgCoinsSoundPending = 0;
        }
        sMgCoinsLastLost = sMgCoinsIndex;
        ApproachLinear(sMgCoinsIndex, 0, 1);
        if (ApproachLinear(sMgCoinsToStep, 0, 1) == 0)
            sMgCoinsWait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (sMgCoins[sMgCoinsLastLost].mVisible != 0)
        return;
    sMgCoinsWait = MGCOINS_WAIT_ONE_SECOND;
    sMgCoinsStep = MgCoins_StepHoldThenFinish;
}

/* Step: MgCoins_StepLose with a different sound rule. */
void MgCoins_StepLoseOneMore(void) {
    if (sMgCoinsToStep > 0) {
        if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
            return;
        sMgCoins[sMgCoinsIndex].SendOff();
        if (sMgCoinsSoundPending != 0) {
            int t = gMgScene ? gMgScene->mCredits : 0;
            if (t == 0 && sMgCoinsIndex == 0)
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN2);
            else
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN);
            sMgCoinsSoundPending = 0;
        }
        sMgCoinsLastLostAlt = sMgCoinsIndex;
        ApproachLinear(sMgCoinsIndex, 0, 1);
        if (ApproachLinear(sMgCoinsToStep, 0, 1) == 0)
            sMgCoinsWait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (sMgCoins[sMgCoinsLastLostAlt].mVisible != 0)
        return;
    sMgCoinsWait = MGCOINS_WAIT_ONE_SECOND;
    sMgCoinsStep = MgCoins_StepHoldThenFinish;
}

/* Step: wait out sMgCoinsWait, then finish. */
void MgCoins_StepHoldThenFinish(void) {
    if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
        return;
    gMgCoinsStatus = 1;
    sMgCoinsStep = 0;
}

/* Step: every 0x10 frames bring a sprite in with Sprite::Spend,
   walking the index up and wrapping at 0x14, while the scene's mCredits is
   nonzero; then wait until the last one is hidden (mVisible 0) and hold
   0x3c frames (MgCoins_StepSpendHold). */
void MgCoins_StepSpend(void) {
    if (sMgCoinsToStep > 0 && (gMgScene ? gMgScene->mCredits : 0) != 0) {
        if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
            return;
        if (sMgCoinsSoundPending != 0) {
            int t = gMgScene ? gMgScene->mCredits : 0;
            if (t <= sMgCoinsToStep)
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN2);
            else
                Sound::PlayBank2_2D(NCS_SE_MGM_COIN_HYUN);
            sMgCoinsSoundPending = 0;
        }
        sMgCoins[sMgCoinsIndex].Spend();
        sMgCoinsLastSpent = sMgCoinsIndex;
        if (ApproachLinear(sMgCoinsIndex, MGCOINS_POOL, 1) != 0)
            sMgCoinsIndex = 0;
        if (ApproachLinear(sMgCoinsToStep, 0, 1) == 0)
            sMgCoinsWait = MGCOINS_WAIT_SHORT;
        return;
    }
    if (sMgCoins[sMgCoinsLastSpent].mVisible != 0)
        return;
    sMgCoinsWait = MGCOINS_WAIT_ONE_SECOND;
    sMgCoinsStep = MgCoins_StepSpendHold;
}

/* Step: wait out sMgCoinsWait, then finish. */
void MgCoins_StepSpendHold(void) {
    if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
        return;
    gMgCoinsStatus = 1;
    sMgCoinsStep = 0;
}

/* Step: every 0xc frames send the current sprite back to the corner with
   Sprite::Return, walking the index down; finish when the last one
   reaches the corner. */
void MgCoins_StepRefund() {
    if (sMgCoinsToStep > 0) {
        if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
            return;
        sMgCoins[sMgCoinsIndex].Return();
        sMgCoinsLastReturned = sMgCoinsIndex;
        ApproachLinear(sMgCoinsIndex, 0, 1);
        if (ApproachLinear(sMgCoinsToStep, 0, 1) == 0) {
            sMgCoinsWait = MGCOINS_WAIT_LAST_RETURN;
        }
        return;
    }
    if (sMgCoins[sMgCoinsLastReturned].mVisible != 0)
        return;
    gMgCoinsStatus = 1;
    sMgCoinsStep = 0;
}

/* Hide every sprite and lay out count of them (MgCoins_StepPayoutLayout). */
void MgCoins_StartPayout(int count) {
    int i;
    int cond;
    Sprite* it = sMgCoins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        it->Hide();
        it++;
    }
    cond = gMgCoinsShowDelta;
    sMgCoinsPayoutLeft = count;
    sMgCoinsWait = 0;
    gMgCoinsStatus = MGCOINS_STATUS_PAYOUT;
    if (cond != 0) {
        sMgCoinsDelta = count;
        sMgCoinsDeltaShown = 1;
    }
    sMgCoinsStep = MgCoins_StepPayoutLayout;
}

/* Step: place up to 20 sprites on a grid five wide (rows 16 pixels apart,
   centred when fewer than five), each with a growing start delay, then
   hand over to MgCoins_StepPayoutNext. */
void MgCoins_StepPayoutLayout(void) {
    int step, idx, n, limit;
    int cx, rx;
    Vector2 sp;
    Sprite* e;
    int delay;
    if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
        return;
    step = MGCOINS_PAYOUT_STEP;
    n = sMgCoinsPayoutLeft;
    if (n > MGCOINS_POOL) limit = MGCOINS_POOL; else limit = n;
    if (n > MGCOINS_POOL) step >>= 1;
    idx = 0;
    if (limit > 0) {
        e = sMgCoins;
        delay = idx;
        do {
            int row = idx / MGCOINS_PAYOUT_COLUMNS;
            int col = idx % MGCOINS_PAYOUT_COLUMNS;
            cx = col << 0x10;
            rx = -(row << 0x10);
            {
                int ret = -Mg_GetTopScreenYOffset();
                sp.y = (ret - MGCOINS_SPRITE_HALF) << 12;
            }
            sp.x = FX32_CONST(96);
            {
                int c2 = sMgCoinsPayoutLeft;
                if (c2 < MGCOINS_PAYOUT_COLUMNS)
                    sp.x = (MGCOINS_CENTER_X - ((c2 - 1) << 3)) << 12;
            }
            sp.x = sp.x + cx;
            sp.y = sp.y + rx;
            e->PlacePayout(&sp);
            e->mDelay += delay;
            idx++;
            e++;
            delay += step;
        } while (idx < limit);
    }
    sMgCoinsWait = 0;
    sMgCoinsStep = MgCoins_StepPayoutNext;
}

/* Step: once no sprite is visible, lay out the next batch the same way
   (the count is decremented as sprites reach the corner); when none are
   left, hold 0x3c frames and go to MgCoins_StepPayoutFinish. */
void MgCoins_StepPayoutNext(void) {
    int step, i, idx, n, limit;
    Sprite* e;
    Vector2 sp;

    e = sMgCoins;
    for (i = 0; i < MGCOINS_POOL; i++) {
        if (e->mVisible != 0)
            return;
        e++;
    }

    n = sMgCoinsPayoutLeft;
    if (n > 0) {
        if (n > MGCOINS_POOL)
            limit = MGCOINS_POOL;
        else
            limit = n;
        step = MGCOINS_PAYOUT_STEP;
        if (n > MGCOINS_POOL)
            step >>= 1;
        /* idx counts the sprites placed; i is the next start delay */
        idx = 0;
        if (limit > 0) {
            e = sMgCoins;
            i = idx;
            do {
                int row = idx / MGCOINS_PAYOUT_COLUMNS;
                int col = idx % MGCOINS_PAYOUT_COLUMNS;
                int cx = col << 0x10;
                int rx = -(row << 0x10);
                int ret = -Mg_GetTopScreenYOffset();
                sp.y = (ret - MGCOINS_SPRITE_HALF) << 12;
                sp.x = FX32_CONST(96);
                {
                    int c2 = sMgCoinsPayoutLeft;
                    if (c2 < MGCOINS_PAYOUT_COLUMNS) {
                        sp.x = (MGCOINS_CENTER_X - ((c2 - 1) << 3)) << 12;
                    }
                }
                sp.x = sp.x + cx;
                sp.y = sp.y + rx;
                e->PlacePayout(&sp);
                e->mDelay = i;
                idx++;
                e++;
                i += step;
            } while (idx < limit);
        }
        sMgCoinsWait = 0;
        return;
    }
    sMgCoinsWait = MGCOINS_WAIT_ONE_SECOND;
    sMgCoinsStep = MgCoins_StepPayoutFinish;
}

/* Step: after sMgCoinsWait frames, report the scene's mCredits
   through Mg_SubmitScore when Mg_GetScoringMode returns 2, then
   finish. */
void MgCoins_StepPayoutFinish(void) {
    if (ApproachLinear(sMgCoinsWait, 0, 1) == 0)
        return;
    if (Mg_GetScoringMode() == MGCOINS_SCORING_CREDITS) {
        dScMgBase_c *p = gMgScene;
        Mg_SubmitScore(p ? p->mCredits : 0);
    }
    sMgCoinsWait = 0;
    gMgCoinsStatus = 1;
    sMgCoinsStep = 0;
}

/* Reset one sprite: hidden, no delay, plain movement state. */
void Sprite::Reset() {
    Hide();
    mDelay = 0;
    mState = &Sprite::Move;
}

void Sprite::Update() {
    (this->*mState)();
}

void Sprite::Draw() {
    if (mVisible == 0)
        return;
    Mg_DrawCreditsIcon(mPos.x >> 12, mPos.y >> 12, -1, -1);
}

/* State: move toward the target and stay. */
void Sprite::Move() {
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
}

/* State: move; on arrival call Mg_GainCredits(1), hide, and stop. */
void Sprite::MoveThenBank() {
    Vector2 out;
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
    out.SetDiff(&mTarget, &mPos);
    if (out.x != 0)
        return;
    if (out.y != 0)
        return;
    Mg_GainCredits(1);
    Hide();
    mState = &Sprite::Move;
}

void Sprite::Hide() {
    mVisible = 0;
}

/* Launch from the corner (12, 12) to `in`, at 1/16 of the distance per
   frame. Unless the sprite is already in Sprite::MoveThenBank, call
   Mg_LoseCredits(1). */
void Sprite::Launch(Vector2 *in) {
    Vector2 loc0;
    Vector2 loc2;
    mVisible = 1;
    mPos.x = FX32_CONST(12);
    mPos.y = FX32_CONST(12);
    mTarget.x = in->x;
    mTarget.y = in->y;
    loc0.SetDiff(&mTarget, &mPos);
    loc2.SetScaled(&loc0, FX32_CONST(0.0625));
    mStep.x = loc2.x;
    mStep.y = loc2.y;
    {
        int v = mStep.x;
        if (v < 0) v = -v;
        mStep.x = v;
    }
    {
        int v = mStep.y;
        if (v < 0) v = -v;
        mStep.y = v;
    }
    if (mState != &Sprite::MoveThenBank)
        Mg_LoseCredits(1);
    mState = &Sprite::Move;
}

/* Send the sprite to x = 128 at 0xc0/0x1000 of the distance per frame
   (move state Sprite::MoveThenRise, then the rise in Sprite::Rise). */
void Sprite::SendOff() {
    Vector2 a;
    Vector2 b;
    mTarget.x = FX32_CONST(128);
    a.SetDiff(&mTarget, &mPos);
    b.SetScaled(&a, FX32_CONST(0.046875));
    mStep.x = b.x;
    mStep.y = b.y;
    {
        int x = mStep.x;
        if (x < 0) x = -x;
        mStep.x = x;
    }
    {
        int y = mStep.y;
        if (y < 0) y = -y;
        mStep.y = y;
    }
    mDelay = MGCOINS_SPRITE_DELAY;
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_LOST);
    mState = &Sprite::MoveThenRise;
}

/* State: move; on arrival rise (Sprite::Rise). */
void Sprite::MoveThenRise() {
    Vector2 v;
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
    v.SetDiff(&mTarget, &mPos);
    if (v.x != 0)
        return;
    if (v.y == 0)
        mState = &Sprite::Rise;
}

/* State: rise. g = sMgCoinRiseFrames is 0x14 in the ROM; for mDelay
   0x14 down to 1, y changes by -3.5 px a frame, 0.2 px less each frame,
   ending near +0.3 px (about 32 px up in all). When mDelay reaches 0 the
   sprite leaves play and resets. */
void Sprite::Rise() {
    int g = sMgCoinRiseFrames;
    int n = -((mDelay - (g >> 1)) << 12);
    mPos.y += FX_MUL(n / g - FX32_CONST(0.375), FX32_CONST(4.0));
    if (ApproachLinear2(mDelay, 0, 1) == 0)
        return;
    ApproachLinear(gMgCoinsInPlay, 0, 1);
    Reset();
}

/* Bring a sprite from the corner (12, 12) to
   (128, -Mg_GetTopScreenYOffset() - 16) (move state Sprite::MoveThenRiseSpent,
   then the rise in Sprite::RiseSpent). */
void Sprite::Spend() {
    Vector2 a;
    Vector2 b;
    Mg_LoseCredits(1);
    mVisible = 1;
    mPos.x = FX32_CONST(12);
    mPos.y = FX32_CONST(12);
    mTarget.x = FX32_CONST(128);
    mTarget.y = ((-Mg_GetTopScreenYOffset()) - MGCOINS_SPRITE_HALF) << 12;
    a.SetDiff(&mTarget, &mPos);
    b.SetScaled(&a, FX32_CONST(0.046875));
    mStep.x = b.x;
    mStep.y = b.y;
    {
        int x = mStep.x;
        if (x < 0) x = -x;
        mStep.x = x;
    }
    {
        int y = mStep.y;
        if (y < 0) y = -y;
        mStep.y = y;
    }
    mDelay = MGCOINS_SPRITE_DELAY;
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_LOST);
    mState = &Sprite::MoveThenRiseSpent;
}

/* State: move; on arrival rise (Sprite::RiseSpent). */
void Sprite::MoveThenRiseSpent() {
    Vector2 v;
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
    v.SetDiff(&mTarget, &mPos);
    if (v.x != 0)
        return;
    if (v.y == 0)
        mState = &Sprite::RiseSpent;
}

/* State: the same rise as Sprite::Rise. */
void Sprite::RiseSpent() {
    int g = sMgCoinRiseFrames;
    int n = -((mDelay - (g >> 1)) << 12);
    mPos.y += FX_MUL(n / g - FX32_CONST(0.375), FX32_CONST(4.0));
    if (ApproachLinear2(mDelay, 0, 1) == 0)
        return;
    ApproachLinear(gMgCoinsInPlay, 0, 1);
    Reset();
}

/* Send the sprite back to the corner (12, 12) at 0xc0/0x1000 of the
   distance per frame (Sprite::MoveThenRefund). */
void Sprite::Return() {
    Vector2 v1;
    Vector2 v2;
    int a, b;
    mTarget.x = FX32_CONST(12);
    mTarget.y = FX32_CONST(12);
    v1.SetDiff(&mTarget, &mPos);
    v2.SetScaled(&v1, FX32_CONST(0.046875));
    mStep.x = v2.x;
    mStep.y = v2.y;
    a = mStep.x;
    if (a < 0)
        a = -a;
    mStep.x = a;
    b = mStep.y;
    if (b < 0)
        b = -b;
    mStep.y = b;
    mState = &Sprite::MoveThenRefund;
}

/* State: move; on arrival leave play, call Mg_GainCredits(1), reset. */
void Sprite::MoveThenRefund() {
    Vector2 v;
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
    v.SetDiff(&mTarget, &mPos);
    if (v.x != 0)
        return;
    if (v.y != 0)
        return;
    ApproachLinear(gMgCoinsInPlay, 0, 1);
    Mg_GainCredits(1);
    Reset();
}

/* Place a sprite at `in`, visible, aimed at the corner (12, 12) at 1/16 of
   the distance per frame (Sprite::FlyToCounter). */
void Sprite::PlacePayout(Vector2 *in) {
    Vector2 a;
    Vector2 b;
    mPos.x = in->x;
    mPos.y = in->y;
    mDelay = 0;
    mVisible = 1;
    mTarget.x = FX32_CONST(12);
    mTarget.y = FX32_CONST(12);
    a.SetDiff(&mTarget, &mPos);
    b.SetScaled(&a, FX32_CONST(0.0625));
    mStep.x = b.x;
    mStep.y = b.y;
    {
        int x = mStep.x;
        if (x < 0)
            x = -x;
        mStep.x = x;
    }
    {
        int y = mStep.y;
        if (y < 0)
            y = -y;
        mStep.y = y;
    }
    mState = &Sprite::FlyToCounter;
}

/* State: wait out mDelay, then move; on arrival play sound 0x149, call
   Mg_GainCredits(1), take one from the layout count, and reset. */
void Sprite::FlyToCounter() {
    Vector2 t;
    if (ApproachLinear2(mDelay, 0, 1) == 0)
        return;
    ApproachLinear(mPos.x, mTarget.x, mStep.x);
    ApproachLinear(mPos.y, mTarget.y, mStep.y);
    t.SetDiff(&mTarget, &mPos);
    if (t.x != 0)
        return;
    if (t.y != 0)
        return;
    if (ApproachLinear2(mDelay, 0, 1) == 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_GET);
    Mg_GainCredits(1);
    ApproachLinear(sMgCoinsPayoutLeft, 0, 1);
    Reset();
}

/* The constructor and destructor are empty and inline: mwcc emits their used
   bodies at the end of the object, after __arraydtor, which is where the
   cartridge has D1 and then C1. */
inline Sprite::~Sprite() {}

inline Sprite::Sprite() {}
