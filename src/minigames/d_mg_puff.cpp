//cpp
/* The puff pool: three Puff records in sPuffs, the little smoke puffs of
 * the Jump and Trampoline minigames. Those scenes reset the pool through
 * Puff_ClearAll; dMgJump3DMario_c and the Trampoline Marios claim a puff
 * through Puff_Spawn. Draw, Update and Clear act on one record; the pool
 * functions call them on each puff. */
#include "units.h"
#define PUFF_COUNT 3
#define PUFF_MIN_X FX32_CONST(32) /* a puff is kept within x [32, 224] px, 20.12 */
#define PUFF_MAX_X FX32_CONST(224)
#define PUFF_FRAMES 90
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "OamAttr.h"

/* One puff sprite: position, velocity, a swaying spread that shrinks by
   mScale each frame, and a lifetime. */
struct Puff {
    Puff();
    ~Puff();

    int x;
    int y;
    int mVelX;
    int mVelY;
    int mSpread;
    int mScale;
    short mActive;
    short mIndex;
    short mAngle;
    short mTimer;

    void Draw();
    void Update();
    void Clear();
};

extern "C" {
/* local extern: arm9 C helpers with no shared header. */
int GetGameLanguage(void);
void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
}

/* sPuffSprites[language] holds one sprite list per puff slot; each of the
   fifteen lists below is three OamAttr records. */
extern "C" OamAttr sPuffGermanSprite1[3];
extern "C" OamAttr sPuffGermanSprite2[3];
extern "C" OamAttr sPuffItalianSprite1[3];
extern "C" OamAttr sPuffFrenchSprite1[3];
extern "C" OamAttr sPuffEnglishSprite0[3];
extern "C" OamAttr sPuffFrenchSprite0[3];
extern "C" OamAttr sPuffFrenchSprite2[3];
extern "C" OamAttr sPuffSpanishSprite2[3];
extern "C" OamAttr sPuffSpanishSprite1[3];
extern "C" OamAttr sPuffEnglishSprite2[3];
extern "C" OamAttr sPuffSpanishSprite0[3];
extern "C" OamAttr sPuffGermanSprite0[3];
extern "C" OamAttr sPuffEnglishSprite1[3];
extern "C" OamAttr sPuffItalianSprite0[3];
extern "C" OamAttr sPuffItalianSprite2[3];
extern "C" OamAttr *sPuffSpritesItalian[3];
extern "C" OamAttr *sPuffSpritesGerman[3];
extern "C" OamAttr *sPuffSpritesEnglish[3];
extern "C" OamAttr *sPuffSpritesSpanish[3];
extern "C" OamAttr *sPuffSpritesFrench[3];

OamAttr **sPuffSprites[5] = {
    sPuffSpritesEnglish, sPuffSpritesSpanish, sPuffSpritesFrench,
    sPuffSpritesGerman, sPuffSpritesItalian,
};

int sPuffNextIndex;
OamAttr **sPuffXTable;
Puff sPuffs[PUFF_COUNT];

void Puff_Spawn(int x, int y) {
    int i;
    int v;

    if (sPuffNextIndex >= PUFF_COUNT) {
        return;
    }
    for (i = 0; i < PUFF_COUNT; i++) {
        if (sPuffs[i].mActive != 0) {
            continue;
        }
        sPuffs[i].mIndex = sPuffNextIndex;
        sPuffs[i].x = x << 12;
        v = sPuffs[i].x;
        if (v < PUFF_MIN_X) {
            v = PUFF_MIN_X;
        } else if (v > PUFF_MAX_X) {
            v = PUFF_MAX_X;
        }
        sPuffs[i].x = v;
        sPuffs[i].y = y << 12;
        sPuffs[i].mVelX = 0;
        sPuffs[i].mVelY = -FX32_CONST(0.25);
        sPuffs[i].mActive = 1;
        sPuffs[i].mAngle = 0;
        sPuffs[i].mScale = FX32_CONST(1.0);
        sPuffs[i].mSpread = FX32_CONST(48);
        sPuffs[i].mTimer = PUFF_FRAMES;
        sPuffNextIndex++;
        return;
    }
}

void Puff::Clear() {
    mActive = 0;
}

void Puff::Update() {
    if (mActive == 0)
        return;
    mAngle += DEG(2.8125);
    mSpread = FX_MUL(mSpread, mScale);
    mVelY -= FX32_CONST(0.015625);
    ApproachLinear(mScale, FX32_CONST(0.5), FX32_CONST(0.00390625));
    if (ApproachLinear2(mTimer, 0, 1) != 0) {
        if (mIndex != PUFF_COUNT - 1)
            mActive = 0;
    } else {
        x += mVelX;
        y += mVelY;
    }
}

void Puff::Draw() {
    OamAttr *sprite;
    int sine;
    int offsetX;
    int drawX;
    if (mActive == 0)
        return;
    if (sPuffXTable != 0) {
        sprite = sPuffXTable[mIndex];
    } else {
        int language = GetGameLanguage();
        sprite = sPuffSprites[language][mIndex];
    }
    sine = FX_SinIdx((unsigned short)mAngle >> 4);
    offsetX = FX_MUL(mSpread, sine);
    drawX = x + offsetX;
    Hud_RenderSprite(sprite, drawX >> 12, y >> 12, -1, -1);
}

void Puff_ClearAll(int nextIndex, OamAttr **xTable) {
    int i;
    for (i = 0; i < PUFF_COUNT; i++) {
        sPuffs[i].Clear();
    }
    sPuffNextIndex = nextIndex;
    sPuffXTable = xTable;
}

void Puff_UpdateAll(void) {
    int i;
    for (i = 0; i < PUFF_COUNT; i++) {
        sPuffs[i].Update();
    }
}

void Puff_DrawAll(void) {
    int i;
    for (i = PUFF_COUNT - 1; i >= 0; i--) {
        sPuffs[i].Draw();
    }
}

inline Puff::~Puff() {}

inline Puff::Puff() {}

/* The fifteen sprite lists, three per language. attr3 == 0xffff ends each. */
OamAttr sPuffGermanSprite1[3] = {
    {0x00f8, 0x4018, 0x001a, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffGermanSprite2[3] = {
    {0x00f8, 0x4018, 0x001c, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffItalianSprite1[3] = {
    {0x00f8, 0x4018, 0x001a, 0x0000},
    {0x40f8, 0x81d8, 0x0040, 0x0000},
    {0x40f8, 0x81f8, 0x0044, 0xffff},
};
OamAttr sPuffFrenchSprite1[3] = {
    {0x00f8, 0x4018, 0x001a, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffEnglishSprite0[3] = {
    {0x00f8, 0x4018, 0x0018, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffFrenchSprite0[3] = {
    {0x00f8, 0x4018, 0x0018, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffFrenchSprite2[3] = {
    {0x00f8, 0x4018, 0x001c, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffSpanishSprite2[3] = {
    {0x00f8, 0x41d8, 0x001c, 0x0000},
    {0x40f8, 0x81e8, 0x0040, 0x0000},
    {0x40f8, 0x8008, 0x0044, 0xffff},
};
OamAttr sPuffSpanishSprite1[3] = {
    {0x00f8, 0x41d8, 0x001a, 0x0000},
    {0x40f8, 0x81e8, 0x0040, 0x0000},
    {0x40f8, 0x8008, 0x0044, 0xffff},
};
OamAttr sPuffEnglishSprite2[3] = {
    {0x00f8, 0x4018, 0x001c, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffSpanishSprite0[3] = {
    {0x00f8, 0x41d8, 0x0018, 0x0000},
    {0x40f8, 0x81e8, 0x0000, 0x0000},
    {0x40f8, 0x8008, 0x0004, 0xffff},
};
OamAttr sPuffGermanSprite0[3] = {
    {0x00f8, 0x4018, 0x0018, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffEnglishSprite1[3] = {
    {0x00f8, 0x4018, 0x001a, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffItalianSprite0[3] = {
    {0x00f8, 0x4018, 0x0018, 0x0000},
    {0x40f8, 0x81d8, 0x0000, 0x0000},
    {0x40f8, 0x81f8, 0x0004, 0xffff},
};
OamAttr sPuffItalianSprite2[3] = {
    {0x00f8, 0x4018, 0x001c, 0x0000},
    {0x40f8, 0x81d8, 0x0040, 0x0000},
    {0x40f8, 0x81f8, 0x0044, 0xffff},
};

/* One table per language, in its ROM order. */
OamAttr *sPuffSpritesItalian[3] = {
    sPuffItalianSprite0,
    sPuffItalianSprite1,
    sPuffItalianSprite2,
};
OamAttr *sPuffSpritesGerman[3] = {
    sPuffGermanSprite0,
    sPuffGermanSprite1,
    sPuffGermanSprite2,
};
OamAttr *sPuffSpritesEnglish[3] = {
    sPuffEnglishSprite0,
    sPuffEnglishSprite1,
    sPuffEnglishSprite2,
};
OamAttr *sPuffSpritesSpanish[3] = {
    sPuffSpanishSprite0,
    sPuffSpanishSprite1,
    sPuffSpanishSprite2,
};
OamAttr *sPuffSpritesFrench[3] = {
    sPuffFrenchSprite0,
    sPuffFrenchSprite1,
    sPuffFrenchSprite2,
};

/* The goal-row halfword read by d_mg_trmpln2_mario. Two trailing bytes pad to the next BSS claim. */
short sTrmpGoalRow[2];
