//cpp
/* The flower-petal minigame scene ("loves me, loves me not"): the player drags
 * petals off a flower with the stylus while a face watches. 11 functions, closing with
 * the factory and the petal record's empty constructor.
 *
 * `#pragma defer_codegen off` carries the codegen: functions are emitted in
 * source order and the destructor variants land where they are written. Do
 * not reorder.
 * The destructor is defined out of line so D1 and D0 come out in cartridge
 * order; the extra D2 is dropped at link. The factory's `new` expands the
 * inline constructor, so it also emits dScMgSingle3DBase_c's D2, likewise
 * dropped.
 *
 * The 0x16-entry petal table at 0x4f38 is an array of the Petal record from
 * dScMgFlower_c.h, and mFace is a FlowerFace member: the compiler builds and
 * tears both down. Petal's empty constructor and destructor are out of line
 * so each lands at its own cartridge address; their extra C2/D2 are dropped
 * at link.
 *
 * The FlowerFace and FallingPetal methods live in
 * src/minigames/d_mg_hosts.cpp.
 */

#define FLOWER_FACE_HAPPY       0 /* indexes sFlowerFaceSprites */
#define FLOWER_FACE_LIKE        1
#define FLOWER_FACE_IDLE        2
#define FLOWER_FACE_DISLIKE     3
#define FLOWER_FACE_SAD         4
#define FLOWER_BANNER_X         0x80
#define FLOWER_BANNER_Y         0x18
#define FLOWER_STREAK_BONUS     3 /* this many right (or wrong) petals in a row earn the big banner */
#define FLOWER_STREAK_SCORE     3 /* points for a petal on such a streak, 1 otherwise */
#define FLOWER_RESULT_FRAMES    60
#define FLOWER_TOP_SCREEN_Y_OFFSET 0x20
#define FLOWER_RARE_ROUND_ODDS 10 /* 1 round in this many has 20 or 21 petals */
#define FLOWER_BUTTON_ROW_Y 0xa0 /* retry and quit buttons share this y, px */
#define FLOWER_LAST_HOLD        20 /* mHoldTimer counts rounds 0..20; the round at 20 deals only 1-2 petals */
#define FLOWER_BLEND_PLANE1     4  /* G2S_SetBlendAlpha arguments of the sub screen */
#define FLOWER_BLEND_PLANE2     8
#define FLOWER_BLEND_EV1        6
#define FLOWER_BLEND_EV2        0xa
#define FLOWER_BG2_Y_SHIFT      8
#define FLOWER_FACE_X           128
#define FLOWER_FACE_Y           96
#define FLOWER_HINT_FRAMES      60
#define FLOWER_BG_PRIORITY      3
#define FLOWER_BG_PLTT_OFFSET   0x60
#define FLOWER_BG_PLTT_BYTES    0x1a0
#define FLOWER_OBJ_PLTT_BYTES   0x100
#define FLOWER_ATTR_KEEP_MASK   0xc1fffcff /* clears attr0 bits 8-9 and the attr1 rotation-group/flip bits */
#define FLOWER_ATTR_ROTSCALE    0x100 /* attr0 bit 8: rotation/scaling on */

#include "dScMgFlower_c.h"
#include "nitro/hw/registers.h"
#include "types.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "nitro/gx/g2.h"
#include "PlayerInput.h"
#include "Vector2.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/os/cache.h"
#include "nitro/gx/gx_load.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

#pragma defer_codegen off

/* The first two OAM attribute words, copied whole from the petal template. */
struct SpriteAttr {
    int a, b;
};
/* The petal's template. */
extern SpriteAttr *sFlowerPetalSprite;

extern "C" {
char sFlowerBgUpNcgPath[36] = "/MG/d_2d_mg_bg_flower_up_ncg.bin";
char sFlowerBgDownNcgPath[36] = "/MG/d_2d_mg_bg_flower_down_ncg.bin";
char sFlowerBgUpNscPath[36] = "/MG/d_2d_mg_bg_flower_up_nsc.bin";
char sFlowerBgDownNscPath[36] = "/MG/d_2d_mg_bg_flower_down_nsc.bin";
char sFlowerBgUpNclPath[36] = "/MG/d_2d_mg_bg_flower_up_ncl.bin";
char sFlowerBgDownNclPath[36] = "/MG/d_2d_mg_bg_flower_down_ncl.bin";
char sFlowerNcgPath[28] = "/MG/d_2d_mg_flower_ncg.bin";
char sFlowerNclPath[28] = "/MG/d_2d_mg_flower_ncl.bin";
extern void Mg_SetTopScreenYOffset(int n);
void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
int Mg_RenderSubSpriteScaled(void *a0, int a1, int a2, int a3, int a4, int a5, u16 a6);
void FreeGfxSlotsById(int a);
void *Ov004_LoadFileByPath(void *arg);
void DecompressLZ16(void *src, void *dst);
void Ov004_Deallocate(void *ptr);
extern int gFrameStep;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
}

/* Written first so D1 and D0 are emitted first, as in the cartridge. The
 * body is empty: the compiler destroys mFace, then the petal table, in
 * reverse of construction; the rest of the teardown is the inlined base
 * destructors. */
dScMgFlower_c::~dScMgFlower_c() {}

/* The petal record's destructor, which __cxa_vec_cleanup runs on each of
 * mPetals. Empty, like its constructor. */
dScMgFlower_c::Petal::~Petal() {}

/* Per-frame petal update: released petals drift and fall, speeding up to
 * 0x4000, and go inactive once below the screen. mPetalsSettled stays 1 only if
 * no petal is still on the flower, held, or falling. */
void dScMgFlower_c::UpdatePetals() {
    int i;

    mPetalsSettled = 1;
    for (i = 0; i < PETAL_NUM; i++) {
        if (mPetals[i].active == 0)
            continue;
        if (mPetals[i].held == 1) {
            mPetalsSettled = 0;
            continue;
        }
        if (mPetals[i].released == 0) {
            mPetalsSettled = 0;
            continue;
        }
        if (i == mHeldPetal)
            continue;
        mPetals[i].fallSpeed += FX32_CONST(0.0625);
        if (mPetals[i].fallSpeed >= FX32_CONST(4))
            mPetals[i].fallSpeed = FX32_CONST(4);
        mPetals[i].pos.x += mPetals[i].driftX;
        mPetals[i].pos.y += mPetals[i].fallSpeed;
        if (mPetals[i].pos.y >= FX32_CONST(256))
            mPetals[i].active = 0;
        else
            mPetalsSettled = 0;
    }
}

/* Round setup, called by InitResources and by StartRound when a round
 * restarts. Clears the cursor, wipes all 0x16 petal records and rolls the
 * petal count (1-2 when the hold counter reads exactly 0x14, else a 1-in-10
 * chance of 20-21, otherwise 8-15). The petals are laid out on a circle
 * (angle = base + i * full turn / count, a (0, 3.0) offset rotated by that
 * angle and moved to (8.0, 6.0)), shuffled by swapping angle and position
 * with random partners, and the round state is reset. The rotation takes
 * the angle signed; the swap moves it as the stored u16. */
void dScMgFlower_c::DealPetals() {
    int shuffleIndex;
    int petalIndex;
    int clearIndex;
    int baseAngle;

    mCursor.x = 0;
    mCursor.y = 0;
    mPrevCursor.x = mCursor.x;
    mPrevCursor.y = mCursor.y;
    Mg_SetTopScreenYOffset(FLOWER_TOP_SCREEN_Y_OFFSET);
    for (clearIndex = 0; clearIndex < PETAL_NUM; clearIndex++) {
        mPetals[clearIndex].active = 0;
        mPetals[clearIndex].held = 0;
        mPetals[clearIndex].released = 0;
        mPetals[clearIndex].counted = 0;
        mPetals[clearIndex].pos.x = 0;
        mPetals[clearIndex].pos.y = 0;
        mPetals[clearIndex].touchStartX = 0;
        mPetals[clearIndex].touchStartY = 0;
        mPetals[clearIndex].driftX = 0;
        mPetals[clearIndex].fallSpeed = 0;
    }
    if (mHoldTimer == FLOWER_LAST_HOLD) {
        mPetalsLeft = MG_RAND(2) + 1; /* 1 or 2 petals */
    } else if (MG_RAND(FLOWER_RARE_ROUND_ODDS) == 0) {
        mPetalsLeft = MG_RAND(2) + 20; /* 1 round in 10: 20 or 21 petals */
    } else {
        mPetalsLeft = MG_RAND(8) + 8; /* otherwise 8 to 15 */
    }
    baseAngle = MG_RAND(DEG(360)) /* a random start angle over the full turn */;
    for (petalIndex = 0; petalIndex < mPetalsLeft; petalIndex++) {
        mPetals[petalIndex].angle = baseAngle + petalIndex * 0x10000 / mPetalsLeft;
        mPetals[petalIndex].pos.x = 0;
        mPetals[petalIndex].pos.y = FX32_CONST(48);
        mPetals[petalIndex].pos.Rotate(mPetals[petalIndex].angle);
        mPetals[petalIndex].pos.x += FX32_CONST(128);
        mPetals[petalIndex].pos.y += FX32_CONST(96);
        mPetals[petalIndex].active = 1;
    }
    for (shuffleIndex = 0; shuffleIndex < mPetalsLeft; shuffleIndex++) {
        int swapIndex;
        swapIndex = MG_RAND(mPetalsLeft);
        if (swapIndex != shuffleIndex) {
            u16 savedAngle;
            /* Vector2's empty destructor gives this local the 8-byte stack
               home that makes DealPetals's frame 0x1c (0x14 without it; a
               plain POD pair, an int[2] and two scalar temps all lose the
               slot -- measured, 2004/b56). */
            Vector2 savedPosition;
            savedAngle = mPetals[shuffleIndex].angle;
            mPetals[shuffleIndex].angle = mPetals[swapIndex].angle;
            mPetals[swapIndex].angle = savedAngle;
            savedPosition.x = mPetals[shuffleIndex].pos.x;
            savedPosition.y = mPetals[shuffleIndex].pos.y;
            mPetals[shuffleIndex].pos.x = mPetals[swapIndex].pos.x;
            mPetals[shuffleIndex].pos.y = mPetals[swapIndex].pos.y;
            mPetals[swapIndex].pos.x = savedPosition.x;
            mPetals[swapIndex].pos.y = savedPosition.y;
        }
    }
    mHeldPetal = -1;
    mPetalToggle = 0;
    mState = 0;
    mHintTimer = 0;
    mResultTimer = 0;
    mFaceSprite = FLOWER_FACE_IDLE;
    mPetalsSettled = 0;
    mBgScrollPhase = 0;
    G2_BlendNone();
    G2S_SetBlendAlpha(FLOWER_BLEND_PLANE1, FLOWER_BLEND_PLANE2, FLOWER_BLEND_EV1, FLOWER_BLEND_EV2);
}

/* Slot 18: bump mHoldTimer (reset once it passes 0x14), reset the face
 * object mFace and restart the round. */
void dScMgFlower_c::StartRound(int /* arg */) {
    if (mHoldTimer <= FLOWER_LAST_HOLD) {
        mHoldTimer++;
    } else {
        mHoldTimer = 0;
    }
    mFace.Reset();
    DealPetals();
}

/* Slot 9. Scrolls the two sub-screen background layers off the sine table
 * (mBgScrollPhase steps 0xc0 a frame), draws the face, then one sprite per
 * live petal; the held petal gets a different palette. */
s32 dScMgFlower_c::Render() {
    int i;

    mBgScrollPhase += DEG(1.0546875);
    {
        int off = (FX_SinIdx(mBgScrollPhase >> 4) + FX32_CONST(0.03125)) / FX32_CONST(0.0625); /* sine scaled down to a +/-16 px scroll, rounded */
        SetSubBg2Offset(off, off + FLOWER_BG2_Y_SHIFT);
    }
    {
        int off = (FX32_CONST(0.03125) - FX_SinIdx(mBgScrollPhase >> 4)) / FX32_CONST(0.0625);
        SetSubBg3Offset(off, off);
    }
    Mg_RenderSpriteBoth(sFlowerFaceSprites[mFaceSprite], FLOWER_FACE_X, FLOWER_FACE_Y, -1, 1);

    for (i = 0; i < PETAL_NUM; i++) {
        if (mPetals[i].active != 0) {
            SpriteAttr *spriteTemplate = sFlowerPetalSprite;
            struct SpriteAttr attr = *spriteTemplate;
            int palette = 1;
            attr.a = (attr.a & FLOWER_ATTR_KEEP_MASK) | FLOWER_ATTR_ROTSCALE;
            if (mHeldPetal == i)
                palette = 0;
            Mg_RenderSubSpriteScaled(&attr, mPetals[i].pos.x >> 12, mPetals[i].pos.y >> 12, -1,
                                     palette, FX32_CONST(1.0), (s16)(mPetals[i].angle + DEG(180)));
        }
    }

    Camera_InitFlowerView(&mCamera);
    mFace.Draw();
    return 1;
}

/* Slot 6, the whole minigame: pick up a petal within the stylus radius, drag it,
 * drop it, flip "loves me" and "loves me not", and run the end-of-round
 * results. */
s32 dScMgFlower_c::Behavior() {
    int releaseIndex;
    int playerSlot;
    int newlyCounted;
    Vector2 toCursor;
    Vector2 toCursor2;
    Vector2 drag;

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    if (mHintTimer > 0) {
        if (mHeldPetal == -1) {
            mHintTimer -= 1;
            if (mHintTimer <= 0) {
                if (mPetalsLeft >= 1)
                    mFaceSprite = FLOWER_FACE_IDLE;
            }
        } else {
            mHintTimer = FLOWER_HINT_FRAMES;
        }
    }
    switch (mState) {
    case 0:
        mPrevCursor.x = mCursor.x;
        mPrevCursor.y = mCursor.y;
        playerSlot = gActivePlayerSlot;
        if (gTouchInfo[playerSlot].held != 0) {
            int touchY = gTouchInfo[playerSlot].y;
            int touchX = gTouchInfo[playerSlot].x;
            mCursor.x = touchX << 12;
            mCursor.y = touchY << 12;
        }
        if (mHoldTimer > FLOWER_LAST_HOLD) {
            if (mPetalsLeft > 0) {
                for (releaseIndex = 0; releaseIndex < mPetalsLeft; releaseIndex++) {
                    mPetals[releaseIndex].released = 1;
                    mPetals[releaseIndex].counted = 1;
                }
                mPetalsLeft = 0;
                Sound::PlayBank2_2D(NCS_SE_MGH_CHIGIRU_ALL);
                FreeGfxSlotsById(MG_BANNER_NONE);
            }
        } else if (mHeldPetal < 0) {
            int touchPressed;
            if (gTouchInfo[playerSlot].held != 0 && gTouchInfo[playerSlot].edge != 0)
                touchPressed = 1;
            else
                touchPressed = 0;
            /* Prefer attached petals; then allow re-grabbing a falling petal. */
            if (touchPressed != 0) {
                int attachedIndex;
                for (attachedIndex = 0; attachedIndex < PETAL_NUM; attachedIndex++) {
                    if (mPetals[attachedIndex].active != 0 && mPetals[attachedIndex].held != 1 &&
                        mPetals[attachedIndex].released != 1) {
                        int withinGrabRadius;
                        toCursor.SetDiff(&mPetals[attachedIndex].pos, &mCursor);
                        withinGrabRadius = toCursor.Len() < FX32_CONST(24);
                        if (withinGrabRadius != 0) {
                            Sound::PlayBank2_2D(NCS_SE_MGH_HANA_CHIGIRU);
                            mPetals[attachedIndex].held = 1;
                            mPetals[attachedIndex].driftX = 0;
                            mPetals[attachedIndex].fallSpeed = 0;
                            mHeldPetal = attachedIndex;
                            mPetals[attachedIndex].touchStartX = mCursor.x;
                            mPetals[attachedIndex].touchStartY = mCursor.y;
                            FreeGfxSlotsById(MG_BANNER_NONE);
                            mFaceSprite = FLOWER_FACE_IDLE;
                            break;
                        }
                    }
                }
                if (mHeldPetal < 0) {
                    int freeIndex;
                    for (freeIndex = 0; freeIndex < PETAL_NUM; freeIndex++) {
                        if (mPetals[freeIndex].active != 0 && mPetals[freeIndex].held != 1) {
                            int withinGrabRadius2;
                            toCursor2.SetDiff(&mPetals[freeIndex].pos, &mCursor);
                            withinGrabRadius2 = toCursor2.Len() < FX32_CONST(24);
                            if (withinGrabRadius2 != 0) {
                                mPetals[freeIndex].held = 1;
                                mPetals[freeIndex].driftX = 0;
                                mPetals[freeIndex].fallSpeed = 0;
                                mHeldPetal = freeIndex;
                                mPetals[freeIndex].touchStartX = mCursor.x;
                                mPetals[freeIndex].touchStartY = mCursor.y;
                                break;
                            }
                        }
                    }
                }
            }
        } else {
            newlyCounted = 0;
            if (gTouchInfo[playerSlot].held != 0) {
                drag.SetDiff(&mCursor, &mPrevCursor);
                Vector2 *pos = &mPetals[mHeldPetal].pos;
                pos->x += drag.x;
                pos->y += drag.y;
            } else {
                if (mPetals[mHeldPetal].released == 0) {
                    mPetals[mHeldPetal].released = 1;
                    if (mPetals[mHeldPetal].counted == 0) {
                        newlyCounted = 1;
                        mPetals[mHeldPetal].counted = 1;
                        mFace.PlayPetalPulled();
                    }
                }
                mPetals[mHeldPetal].held = 0;
                mHeldPetal = -1;
            }
            if (newlyCounted != 0) {
                mPetalsLeft -= 1;
                if (mPetalToggle == 1) {
                    mPetalToggle = 0;
                    if (mPetalsLeft >= 1) {
                        FreeGfxSlotsById(MG_BANNER_NONE);
                        Mg_ShowBanner(MG_BANNER_DISLIKE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                        mFaceSprite = FLOWER_FACE_DISLIKE;
                        Sound::PlayBank2_2D(NCS_SE_MGH_HANA_REL_KIRAI);
                    }
                } else {
                    mPetalToggle = 1;
                    if (mPetalsLeft >= 1) {
                        FreeGfxSlotsById(MG_BANNER_NONE);
                        Mg_ShowBanner(MG_BANNER_LIKE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                        mFaceSprite = FLOWER_FACE_LIKE;
                        Sound::PlayBank2_2D(NCS_SE_MGH_HANA_REL_SUKI);
                    }
                }
                mHintTimer = FLOWER_HINT_FRAMES;
            }
        }
        if (mPetalsLeft <= 0 && mPetalsSettled == 1) {
            if (mResultTimer > 0) {
                mResultTimer -= 1;
                if (mResultTimer <= 0) {
                    mState = 1;
                    Mg_SetSharedState(MG_STATE_RETRY_PROMPT_WIDE);
                }
                if (mFace.IsIdle() != 0) {
                    if (mPetalToggle == 1)
                        mFace.PlayLike();
                    else
                        mFace.PlayHate();
                }
            } else {
                FreeGfxSlotsById(MG_BANNER_NONE);
                if (mHoldTimer > FLOWER_LAST_HOLD) {
                    if (mPetalsSettled == 1) {
                        Sound::PlayBank2_2D(NCS_SE_MGH_HANA_KIRAI2);
                        mFaceSprite = FLOWER_FACE_SAD;
                        mResultTimer = FLOWER_RESULT_FRAMES;
                    }
                } else {
                    if (mPetalToggle == 1) {
                        mFaceSprite = FLOWER_FACE_HAPPY;
                        mWinStreak += 1;
                        mLoseStreak = 0;
                        if (mWinStreak >= FLOWER_STREAK_BONUS) {
                            Mg_ShowBanner(MG_BANNER_LOVE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                            Sound::PlayBank2_2D(NCS_SE_MGH_HANA_SUKI);
                            mScore += FLOWER_STREAK_SCORE;
                            if (mScore > MG_COUNTER_MAX)
                                mScore = MG_COUNTER_MAX;
                        } else {
                            Mg_ShowBanner(MG_BANNER_LIKE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                            Sound::PlayBank2_2D(NCS_SE_MGH_HANA_SUKI2);
                            mScore += 1;
                            if (mScore > MG_COUNTER_MAX)
                                mScore = MG_COUNTER_MAX;
                        }
                    } else {
                        mFaceSprite = FLOWER_FACE_SAD;
                        mLoseStreak += 1;
                        mWinStreak = 0;
                        if (mLoseStreak >= FLOWER_STREAK_BONUS) {
                            Mg_ShowBanner(MG_BANNER_HATE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                            Sound::PlayBank2_2D(NCS_SE_MGH_HANA_KIRAI);
                        } else {
                            Mg_ShowBanner(MG_BANNER_DISLIKE, FLOWER_BANNER_X, FLOWER_BANNER_Y, 0, -1, MG_BANNER_STYLE_AUTO);
                            Sound::PlayBank2_2D(NCS_SE_MGH_HANA_KIRAI2);
                        }
                    }
                    mResultTimer = FLOWER_RESULT_FRAMES;
                }
            }
        }
        UpdatePetals();
        break;
    case 1:
        if (mFace.IsIdle() != 0) {
            if (mPetalToggle == 1)
                mFace.PlayLike();
            else
                mFace.PlayHate();
        }
        mPromptEnabled = 0;
        UpdatePetals();
        break;
    default:
        break;
    }
    mFace.Update();
    return 1;
}

/* Slot 0. Sets up BG2 and BG3 on both screens, decompresses their tiles and
 * maps, loads the palettes and the OBJ tiles, then starts the first round.
 * 0x06400000 and 0x06600000 are the two OBJ VRAM banks. */
s32 dScMgFlower_c::InitResources() {
    void *fileData;

    mScore = Mg_GetSavedRecord0();

    gFrameStep = 1;

    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x14000);
    G2_BG2Mosaic(0);
    G2_SetBG2Offset(0, 0); /* BG2OFS */
    G2_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0); /* DB_BG2OFS */
    G2S_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0); /* DB_BG3OFS */
    G2S_SetBG3Priority(FLOWER_BG_PRIORITY);

    fileData = Ov004_LoadFileByPath(&sFlowerBgUpNcgPath);
    DecompressLZ16(fileData, G2_GetBG2CharPtr());
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerBgDownNcgPath);
    DecompressLZ16(fileData, G2S_GetBG2CharPtr());
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerBgUpNscPath);
    DecompressLZ16(fileData, G2_GetBG2ScrPtr());
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerBgDownNscPath);
    DecompressLZ16(fileData, G2S_GetBG2ScrPtr());
    DecompressLZ16(fileData, G2S_GetBG3ScrPtr());
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerBgUpNclPath);
    DC_FlushRange(fileData, FLOWER_BG_PLTT_BYTES);
    GX_LoadBGPltt(fileData, FLOWER_BG_PLTT_OFFSET, FLOWER_BG_PLTT_BYTES);
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerBgDownNclPath);
    DC_FlushRange(fileData, FLOWER_BG_PLTT_BYTES);
    GXS_LoadBGPltt(fileData, FLOWER_BG_PLTT_OFFSET, FLOWER_BG_PLTT_BYTES);
    Ov004_Deallocate(fileData);

    G2_BlendNone();
    G2S_SetBlendAlpha(FLOWER_BLEND_PLANE1, FLOWER_BLEND_PLANE2, FLOWER_BLEND_EV1, FLOWER_BLEND_EV2);

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    gSubScreenLayers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;

    fileData = Ov004_LoadFileByPath(&sFlowerNcgPath);
    DecompressLZ16(fileData, G2_GetOBJCharPtr());
    DecompressLZ16(fileData, G2S_GetOBJCharPtr());
    Ov004_Deallocate(fileData);

    fileData = Ov004_LoadFileByPath(&sFlowerNclPath);
    DC_FlushRange(fileData, FLOWER_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(fileData, 0, FLOWER_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(fileData, 0, FLOWER_OBJ_PLTT_BYTES);
    Ov004_Deallocate(fileData);

    sMgPlayAgainX = 0x40; /* retry button, px */
    sMgPlayAgainY = FLOWER_BUTTON_ROW_Y;
    sMgQuitX = 0xc0; /* quit button, px */
    sMgQuitY = FLOWER_BUTTON_ROW_Y;

    mWinStreak = 0;
    mLoseStreak = 0;
    mHoldTimer = 0;
    DealPetals();

    gMainScreenLayers |= DISPLAY_LAYER_BG0;
    G2_SetBG0Priority(1);
    mFace.Load();
    Camera_InitFlowerView(&mCamera);

    return 1;
}

/* The factory unit: the factory and the empty constructor of the petal
 * records, which follows it in the ROM. */
/* The body is empty: the compiler builds the petal table (through
 * __cxa_vec_ctor with Petal's own constructor and destructor), then mFace;
 * ~dScMgFlower_c() above tears them down in the reverse order. Everything
 * before them (dScMgBase_c's C2, dScMgSingle3DBase_c's vptr and mParticle,
 * then this class's own vptr) is the compiler's inlining of the base
 * constructors. */
inline dScMgFlower_c::dScMgFlower_c() {}

void *dScMgFlower_c_classInit() {
    return new dScMgFlower_c;
}

/* The petal record's constructor, which __cxa_vec_ctor runs on each of
 * mPetals. Empty, like its destructor. */
dScMgFlower_c::Petal::Petal() {}
