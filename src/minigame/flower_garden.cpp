#define FLOWER_FACE_HAPPY       0
#define FLOWER_FACE_LIKE        1
#define FLOWER_FACE_IDLE        2
#define FLOWER_FACE_DISLIKE     3
#define FLOWER_FACE_SAD         4
#define FLOWER_BANNER_X         0x80
#define FLOWER_BANNER_Y         0x18
#define FLOWER_STREAK_BONUS     3
#define FLOWER_STREAK_SCORE     3
#define FLOWER_RESULT_FRAMES    60
#define FLOWER_TOP_SCREEN_Y_OFFSET 0x20
#define FLOWER_RARE_ROUND_ODDS 10
#define FLOWER_BUTTON_ROW_Y 0xa0
#define FLOWER_LAST_HOLD        20
#define FLOWER_BLEND_PLANE1     4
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
#define FLOWER_ATTR_KEEP_MASK   0xc1fffcff
#define FLOWER_ATTR_ROTSCALE    0x100

#include "minigame/flower_garden.h"
#include "nitro/hw/io_registers.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_2d.h"
#include "game/player/player_controls.h"
#include "engine/math/vector_2d.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#pragma defer_codegen off

struct SpriteAttr {
    int a, b;
};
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

dScMgFlower_c::~dScMgFlower_c() {}

dScMgFlower_c::Petal::~Petal() {}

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
        mPetalsLeft = MG_RAND(2) + 1;
    } else if (MG_RAND(FLOWER_RARE_ROUND_ODDS) == 0) {
        mPetalsLeft = MG_RAND(2) + 20;
    } else {
        mPetalsLeft = MG_RAND(8) + 8;
    }
    baseAngle = MG_RAND(DEG(360)) ;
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

void dScMgFlower_c::StartRound(int ) {
    if (mHoldTimer <= FLOWER_LAST_HOLD) {
        mHoldTimer++;
    } else {
        mHoldTimer = 0;
    }
    mFace.Reset();
    DealPetals();
}

s32 dScMgFlower_c::Render() {
    int i;

    mBgScrollPhase += DEG(1.0546875);
    {
        int off = (FX_SinIdx(mBgScrollPhase >> 4) + FX32_CONST(0.03125)) / FX32_CONST(0.0625);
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

s32 dScMgFlower_c::InitResources() {
    void *fileData;

    mScore = Mg_GetSavedRecord0();

    gFrameStep = 1;

    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x14000);
    G2_BG2Mosaic(0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(FLOWER_BG_PRIORITY);

    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x14000);
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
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

    sMgPlayAgainX = 0x40;
    sMgPlayAgainY = FLOWER_BUTTON_ROW_Y;
    sMgQuitX = 0xc0;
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

inline dScMgFlower_c::dScMgFlower_c() {}

void *dScMgFlower_c_classInit() {
    return new dScMgFlower_c;
}

dScMgFlower_c::Petal::Petal() {}
