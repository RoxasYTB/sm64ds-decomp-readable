enum daDemo_c_AssetId {
    ASSET_D_2D_ED_STAR_NCG_BIN = 0x022c,
    ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCG_BIN = 0x024f,
    ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCL_BIN = 0x0250,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCG_BIN = 0x0251,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCL_BIN = 0x0252,
    ASSET_D_2D_STAFF_ROLL_CAKE_BRIGHT_NSC_BIN = 0x0253,
    ASSET_D_2D_STAFF_ROLL_CAKE_DARK1_NSC_BIN = 0x0254,
    ASSET_D_2D_STAFF_ROLL_CAKE_DARK2_NSC_BIN = 0x0255,
    ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCG_BIN = 0x0256,
    ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCL_BIN = 0x0257,
    ASSET_D_2D_STAFF_ROLL_END_EUR_NCG_BIN = 0x0267,
    ASSET_D_2D_STAFF_ROLL_END_EUR_NCL_BIN = 0x0268,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_F_NCG_BIN = 0x026b,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_G_NCG_BIN = 0x026d,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_I_NCG_BIN = 0x026f,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_S_NCG_BIN = 0x0271,
    ASSET_PEACH_ED_ENTER_WAIT_BCA = 0x03d6,
    ASSET_PEACH_ED_ENTER_WAIT_BTP = 0x03d7,
    ASSET_PEACH_ED_KISS_BCA = 0x03d8,
    ASSET_PEACH_ED_KISS_BTP = 0x03d9,
    ASSET_PEACH_ED_LANDING_BCA = 0x03da,
    ASSET_PEACH_ED_LANDING_BTP = 0x03db,
    ASSET_PEACH_ED_LOOKUP_BCA = 0x03dc,
    ASSET_PEACH_ED_LOOKUP_BTP = 0x03dd,
    ASSET_PEACH_ED_LOOKUP_TO_WAIT_BCA = 0x03de,
    ASSET_PEACH_ED_LOOKUP_TO_WAIT_BTP = 0x03df,
    ASSET_PEACH_ED_LOOK_ABOUT_BCA = 0x03e0,
    ASSET_PEACH_ED_LOOK_ABOUT_BTP = 0x03e1,
    ASSET_PEACH_ED_NOTICE_MARIO_BCA = 0x03e2,
    ASSET_PEACH_ED_NOTICE_MARIO_BTP = 0x03e3,
    ASSET_PEACH_ED_NOTICE_YOSHI_BCA = 0x03e4,
    ASSET_PEACH_ED_NOTICE_YOSHI_BTP = 0x03e5,
    ASSET_PEACH_ED_STEP_UP_BCA = 0x03e6,
    ASSET_PEACH_ED_STEP_UP_BTP = 0x03e7,
    ASSET_PEACH_ED_TURN_BCA = 0x03e8,
    ASSET_PEACH_ED_TURN_BTP = 0x03e9,
    ASSET_PEACH_ED_WAIT_BCA = 0x03ea,
    ASSET_PEACH_ED_WAIT_BTP = 0x03eb,
    ASSET_PEACH_ED_WALK_BCA = 0x03ec,
    ASSET_PEACH_ED_WAVE_BCA = 0x03ed,
    ASSET_PEACH_ED_WAVE_BTP = 0x03ee,
    ASSET_PEACH_HIGH_BMD = 0x03ef,
    ASSET_PEACH_LOW_BMD = 0x03f3,
    ASSET_PEACH_OP_WAIT_BCA = 0x03f4,
    ASSET_PEACH_OP_WINK_BTP = 0x03f5,
    ASSET_PEACH_WAIT_BTP = 0x03f8,
    ASSET_PEACH_WALK_BTP = 0x03fa,
    ASSET_OBJ_DOKAN_BMD = 0x0461,
    ASSET_OBJ_KUMO_BMD = 0x0475,
    ASSET_PEACH_LETTER_US_BMD = 0x049b
};

#include "game/cutscene/cutscene_script.h"
#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "engine/heap/memory_api.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_background_control.h"
#include "game/game_common.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "game/actors/trigger/cutscene_object.h"
#include "game/cutscene/cutscene_camera_path.h"
#include "engine/file/shared_file_ref.h"
#include "engine/render/sprite_attributes.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "engine/display/fader_brightness.h"
#include "engine/render/sprite_oam.h"
#include "engine/save/save_file.h"
#include "engine/model/model_texture_pattern.h"
#include "game/camera/camera.h"
#include "game/actors/object/perched_bird.h"
#include "engine/math/course_random.h"
#include "msl/msl_core.h"
#include "engine/math/approach_helpers.h"
#include "game/game_mode.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

struct OamAttr;

#pragma defer_codegen off

typedef daDemo_c::StaffRoll StaffRoll;

typedef signed short s16;

struct OamEnt {
    s16 x;
    s16 y;
    s16 ang;
    s16 pad;
    int enabled;
};

struct ParticleCallback;

typedef void (daDemo_c::*PMF3)(unsigned char*, int, int);

typedef void (StaffRoll::*StaffRollStep)(int);
typedef void (StaffRoll::*StaffRollCue)();

struct Ent
{
  int out0;
  int out4;
  char pad8[8];
  int vx;
  char pad14[0x1a];
  u16 angle;
  char pad30[0x1c];
};

struct BMD_File;

typedef int s32;

typedef unsigned char u8;

typedef unsigned short u16;

extern "C" {
extern unsigned char gSubScreenLayers;
extern OamAttr gScrollCenterSprite;
extern void SetSubBg0Offset(int a, int b);
extern void SetSubBg1Offset(int a, int b);
extern dFdBrightness_c *gSceneFader;
extern u8 gMapIntroZooming;
extern int gGlobalTimer;
extern struct OamAttr *sSparkleSprites[];

extern const int sStarBurstTimes[];
}

extern "C" int GetOwnerLanguage(void);

enum OwnerLanguage {
    OS_LANGUAGE_FRENCH = 2,
    OS_LANGUAGE_GERMAN = 3,
    OS_LANGUAGE_ITALIAN = 4,
    OS_LANGUAGE_SPANISH = 5
};
extern "C" {
extern void OamRender10_d_a_demo(int a, struct OamAttr *attr, int x, int y, int e, int f, int g,
                                 int h, int i, int j);
extern struct OamAttr* sTheEndSpritesByLanguage[];
}

#include "menu/message/message_screen.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_RENDER 0x2

#define DEMO_LAKITU 0x12
#define DEMO_PEACH 0x13
#define DEMO_PIPE_FIRST 0x14
#define DEMO_PIPE_LAST 0x16
#define DEMO_LETTER 0x17
#define DEMO_POWER_STAR 0x18
#define DEMO_CLOUDS 0x19
#define DEMO_BIRD_FIRST 0x1a
#define DEMO_BIRD_LAST 0x2d
#define DEMO_STAFF_ROLL 0x2e
#define DEMO_SCROLL 0x2f

#define SCROLL_STATE_SLIDE_IN 0
#define SCROLL_STATE_WAIT_ZOOM 1
#define SCROLL_STATE_SCROLL_UP 2
#define SCROLL_STATE_FADE 3
#define SCROLL_STATE_WAIT_CUE 4
#define SCROLL_STATE_SCROLL_OUT 5
#define SCROLL_STATE_DONE 6

#define DEMO_PLANE_BACKDROP 0x20
#define SCROLL_BLEND_TARGET (GX_PLANEMASK_BG3 | DEMO_PLANE_BACKDROP)
#define SCROLL_STATE_BYTES 0x36
#define SCROLL_FADE_STEP_FRAMES 24
#define SCROLL_FADE_LEVELS 0x10
#define SCROLL_FINAL_ALPHA_SELF 12
#define SCROLL_FINAL_ALPHA_OTHER 4
#define SCROLL_NUM_SPRITES 3
#define SCROLL_SPRITE_RIGHT_X 0x140
#define SCROLL_SPRITE_LEFT_X (-0x40)
#define SCROLL_SPRITE_PRIORITY 2
#define SCROLL_SPRITE_BAND_HEIGHT 48
#define SCROLL_SPRITE_DELAY_STEP 0x40
#define SCROLL_CENTER_SPRITE_X 0x80
#define SCROLL_CENTER_SLIDE_START_Y (-8)
#define SCROLL_CENTER_SLIDE_END_Y 8
#define SCROLL_CENTER_SLIDE_BOTTOM_Y 0xc8
#define SCROLL_CUE_ZOOM 3
#define SCROLL_CUE_SCROLL_OUT 4
#define SCROLL_BG_FADE_Y 0x80
#define SCROLL_BG_END_Y 0xe0
#define SCROLL_BG0_START_X 0x30
#define SCROLL_BG0_START_Y 0x20

#define STAFF_NUM_SPARKLES 64
#define SPARKLE_ANG_SECOND_SPRITE 0x80
#define SPARKLE_MAX_STEP 7
#define KIRA_DEF_PARAM_MAX 0x1000
#define KIRA_SYS_PARAM_MAX 0x800
#define KIRA_PARAM_START 0x199
#define KIRA_PARAM_STEP 0x199
#define KIRA_PERIOD_FRAMES 30
#define KIRA_SYS_FIRST_PERIOD 5
#define KIRA_SYS_STEP_MASK 3
#define KIRA_SYS_PARAM_FLIGHT 0x200
#define KIRA_DEF_PARAM_DIM 0xccc
#define KIRA_SYS_PARAM_DIM 0x155
#define BURST_TIMES_MASK 3
#define BURST_NUM_PERIODS 10
#define STAFF_BURST_X 0x80
#define STAFF_BURST_Y 0x60
#define THE_END_SPRITE_FRENCH_SPANISH 2
#define THE_END_SPRITE_ITALIAN 3
#define CREDIT_HOLD_FRAMES 57
#define CREDIT_BLEND_STEP_FRAMES 2
#define CREDIT_BLEND_TARGET (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ | DEMO_PLANE_BACKDROP)
#define CREDIT_BLEND_LEVELS 0x10
#define CREDIT_FADE_FRAMES 30
#define CREDIT_START_FRAMES 30
#define CREDIT_NO_TEXT 0x15

#define STAFF_NUM_DOLLS 5
#define DOLL_LAYOUT_MIN_CHARACTERS 2
#define DOLL_SLOT_WARIO 2
#define STAFF_CHAR_LUIGI 1
#define STAFF_CHAR_WARIO 2
#define DOLL_ORIGIN_X 0xe0
#define DOLL_ORIGIN_Y 0x66
#define DOLL_LAYOUT_STRIDE 4
#define DOLL_LAYOUT_PRIORITY 2
#define DOLL_LAYOUT_FRAME 3
#define WINDOW_KIND_WIDEN 2
#define WINDOW_WIDEN_DELAY_FRAMES 0x10
#define WINDOW_STEP FX32_CONST(1.5)
#define WINDOW_CENTER_X FX32_CONST(224)
#define WINDOW_CENTER_Y FX32_CONST(102)
#define WINDOW_OPEN_LEFT FX32_CONST(128)
#define WINDOW_OPEN_MAX_TOP FX32_CONST(86)
#define WINDOW_OPEN_RIGHT FX32_CONST(252)
#define WINDOW_OPEN_BOTTOM FX32_CONST(188)
#define WINDOW_BG_START_X FX32_CONST(96)
#define WINDOW_BG_START_Y FX32_CONST(56)
#define STAFF_BG_PRIORITY_BACK 2
#define STAFF_BG_EXTPLTT_SLOT2 0x4000
#define STAFF_BG_EXTPLTT_SLOT3 0x6000
#define PALETTE_BYTES 0x200
#define SCREEN_DATA_BYTES 0x800

#define STAFF_NUM_STARS 4
#define STAFF_THREE_UNLOCKED 3
#define STAR_SLOT_THIRD 2
#define STAR_SLOT_FOURTH 3
#define STAR_STATE_ORBIT 2
#define STAR_FRAME_TICKS 4
#define STAR_FRAME_HOLD 0x10
#define STAR_NUM_FRAMES 0x20
#define STAR_CHARS_BYTES 0x4000
#define STAR_CHAR_ROWS 4
#define STAR_CHAR_ROW_STRIDE 0x800
#define STAR_TILE_COLUMN_MASK 7
#define STAR_TILE_SECOND_BANK 8
#define STAR_CHAR_BANK_BYTES 0x2000
#define STAR_OBJ_CHAR_OFFSET 0x2000
#define STAR_OBJ_SLOT_BYTES 0x100
#define STAR_OBJ_ROW_BYTES 0x400
#define STAR_TILE_COPY_BYTES 0x100
#define STAR_SWOOP_RADIUS_STEP 0x10
#define STAR_SWOOP_ACCEL FX32_CONST(0.0117)
#define STAR_SWOOP_TARGET_X 0xe0
#define STAR_SWOOP_TARGET_Y 0x46
#define STAR_APPROACH_DECEL FX32_CONST(0.0703)
#define STAR_ARRIVE_DIST 2
#define STAR_FULL_TURN DEG(360)
#define STAR_THREE_STAR_ARC DEG(270)
#define STAR_ORBIT_SPEED_MAX DEG(2.8125)
#define STAR_RETURN_ORBIT_SPEED DEG(1.40625)
#define STAR_ORBIT_ACCEL_FAST 8
#define STAR_ORBIT_ACCEL_SLOW 6
#define STAR_LEAVE_FRAMES_LONG 112
#define STAR_LEAVE_FRAMES_SHORT 96
#define STAR_RETURN_DELAY_STEP 0x40
#define STAR_FLYIN_FIRST_DELAY 0x78
#define STAR_FLYIN_DELAY 0x20

#define DEMO_NUM_COMMANDS 24
#define DEMO_CMD_INDEX 6
#define DEMO_CMD_ARGS 7
#define DEMO_NUM_CLOUDS 3u
#define DEMO_PEACH_TEXSEQ_COUNT 0x16
#define DEMO_PEACH_ENDING_ANIMS 0xD
#define DEMO_REC_POS_Y 2
#define DEMO_REC_POS_Z 4
#define DEMO_REC_AFTER_POS 6
#define DEMO_REC_ANGLE_X 6
#define DEMO_REC_ANGLE_Y 8
#define DEMO_REC_ANGLE_Z 0xa
#define DEMO_REC_MAGNITUDE 0xc
#define DEMO_SPLINE_REC_SECOND 4
#define RAND_FX12_MASK 0xfff
#define DEMO_OPACITY_FULL 0x1f
#define DEMO_STEER_SLOW 0x20
#define DEMO_STEER_FAST 8
#define DEMO_POS_SHIFT 3
#define DEMO_BLEND_LEVELS 0x10
#define ASYMPTOTIC_NO_MAX 0x7fffffff
#define DEMO_FLYOUT_TURN_FRAME 0x3c
#define DEMO_FLYOUT_STAGE2_FRAME 0x6a
#define DEMO_FLYOUT_TILT_END_FRAME 0xa9
#define DEMO_FLYOUT_TILT_DIV 0x1e
#define DEMO_ORBIT_TURN_DIV 4
#define DEMO_ORBIT_PHASE_DIV 0x14

extern "C" {
extern struct OamAttr *gStaffRollDollSprites[];
}

extern "C" {
extern const int *sDollLayoutByCharacterCount[];
}

extern "C" {
extern void SetSubBg2Offset(int a, int b);
extern StaffRollStep sWidenWindowSteps[];
extern StaffRollStep sOpenWindowSteps[];
}

extern "C" {
extern const int sStarFrameTiles[];
extern StaffRollStep sStarSwoopSteps[];
extern const unsigned short sStarStep8ArrivalHeadings[];
extern const int sStarStep7OrbitArcs[];
extern const int sStarStep7ReturnOrder[];
extern const unsigned short sStarStep6ArrivalHeadings[];
extern const int sStarStep5OrbitArcs[];
extern const int sStarStep5ReturnOrder[];
extern const unsigned short sStarStep4ArrivalHeadings[];
extern const int sStarStep3OrbitArcs[];
extern const int sStarStep3ReturnOrder[];
extern const unsigned short sStarStep2ArrivalHeadings[];
extern const int sStarStep1OrbitArcs[];
extern const int sStarStep1ReturnOrder[];
extern const unsigned short sStarOrbitStartHeadings[];
extern StaffRollStep sStarOrbitSteps[];
extern const int sStarFlyInTargets[];
extern const int sDollLayout2Characters[];
extern const int sDollLayout3Characters[];
extern const int sDollLayout4Characters[];
extern const int sStarFlyInVelocities[];
extern StaffRollStep sStarFlyInSteps[];
}

extern "C" {
extern StaffRollStep sStarStates[];
}

extern "C" {
extern StaffRollCue sWindowCues[];
extern void SetSubBg3Offset(int a, int b);
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);
}

extern "C" void Deallocate(void *p);

extern void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
extern "C" {
extern daDemo_c::anmModel_c::AnimEntry gDemoAnimEntries[];
extern u16 gKuppaScriptFrame;
extern dCamera_c *gCamera;
extern VecFx32 sCameraFlightViewTarget;
}

extern "C" {
extern void ApproachAsymptotic(int* p, int target, int scale, int max);

extern int gFrameStep;
extern int sFlyOutCameraOffset[3];
extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
extern int sOrbitCenter[3];
extern Matrix4x3 gInvViewMtx;
extern unsigned char gGameMode;
extern ModelFile gPowerStarModelFile;
extern ModelFile gCJugemModelFile;
extern ModelFile gDemoPeachLetterModelFile;
extern ModelFile gDemoPipeModelFile;
extern ModelFile gDemoCloudModelFile;
extern ModelFile gDemoPeachHighModelFile;
extern ModelFile gDemoPeachLowModelFile;
extern SharedFilePtr *sDemoPeachOpeningTexSeqList[1];
extern SharedFilePtr *sDemoBirdAnimList[1];
extern SharedFilePtr *sDemoLakituTexSeqList[1];
extern SharedFilePtr *sDemoLakituAnimList[1];
extern SharedFilePtr *sDemoPeachOpeningAnimList[1];
extern SharedFilePtr *sDemoPeachEndingAnimList[];
extern SharedFilePtr *sDemoPeachEndingTexSeqList[];
extern int sLastCameraFlightSoundFrame;
extern TexSeqFile gCJugemWaitCTextureSequenceFile;
extern AnimFile gCJugemWaitAnimationFile;

int sOrbitOffset[3];
}

daDemo_c::~daDemo_c()
{
}

void daDemo_c::StepFade() {
    int i, v;
    if (mScroll->fadeLevel == 0)
        return;
    mScroll->fadeTimer++;
    if (mScroll->fadeTimer != SCROLL_FADE_STEP_FRAMES)
        return;
    mScroll->fadeTimer = 0;
    mScroll->fadeLevel--;
    v = mScroll->fadeLevel;
    if (v != 0) {
        G2S_SetBlendAlpha(GX_PLANEMASK_BG2, SCROLL_BLEND_TARGET, v, SCROLL_FADE_LEVELS - v);
        return;
    }
    gSubScreenLayers &= ~GX_PLANEMASK_BG2;
    GXS_SetVisiblePlane(gSubScreenLayers);
    G2S_SetBlendAlpha(0, SCROLL_BLEND_TARGET, SCROLL_FINAL_ALPHA_SELF, SCROLL_FINAL_ALPHA_OTHER);
    mScroll->state++;
    for (i = 0; i < SCROLL_NUM_SPRITES; i++) {
        mScroll->spriteDelay[i] = (i + 1) << 4;
    }
}

extern "C" struct OamAttr *gScrollSprites[];

void daDemo_c::StepSprites() {
    for (int i = 0; i < SCROLL_NUM_SPRITES; i++) {
        if (mScroll->spriteActive[i] != 0) {
            if ((gGlobalTimer & 1) == 0) {
                mScroll->spriteX[i] += mScroll->spriteVelX[i];
                RandomIntInternal(&gActorRng.value);
                if (mScroll->spriteVelX[i] >= 0) {
                    if (mScroll->spriteX[i] >= SCROLL_SPRITE_RIGHT_X) {
                        mScroll->spriteActive[i] = 0;
                        mScroll->spriteDelay[i] = (i + 1) << 5;
                    }
                } else if (mScroll->spriteX[i] <= SCROLL_SPRITE_LEFT_X) {
                    mScroll->spriteActive[i] = 0;
                    mScroll->spriteDelay[i] = (i + 1) << 5;
                }
            }
            OAM::RenderSub(gScrollSprites[i], mScroll->spriteX[i], mScroll->spriteY[i], -1, SCROLL_SPRITE_PRIORITY);
        }
    }
}

void daDemo_c::RespawnSprites() {
    int i;
    int base;
    u8 state;
    state = mScroll->state;

    if (state >= SCROLL_STATE_FADE && state > SCROLL_STATE_SCROLL_OUT) return;
    i = 0;
    base = 0;
    for (; i < SCROLL_NUM_SPRITES; i++) {
        if (mScroll->spriteDelay[i] != 0) {
            mScroll->spriteDelay[i] -= 1;
            if (mScroll->spriteDelay[i] == 0) {
                if (mScroll->spriteActive[i] == 0) {
                    unsigned int r = RandomIntInternal(&gActorRng.value);
                    if (r & 1) {
                        mScroll->spriteX[i] = SCROLL_SPRITE_LEFT_X;
                        mScroll->spriteVelX[i] = 1;
                    } else {
                        mScroll->spriteX[i] = SCROLL_SPRITE_RIGHT_X;
                        mScroll->spriteVelX[i] = -1;
                    }
                    mScroll->spriteY[i] = (u16)((r >> 16) % SCROLL_SPRITE_BAND_HEIGHT + base);
                    mScroll->spriteActive[i] = 1;
                }
            }
        }
        base += SCROLL_SPRITE_BAND_HEIGHT;
    }
}

void daDemo_c::DrawCenterSprites() {
    OAM::RenderSub(&gScrollCenterSprite, SCROLL_CENTER_SPRITE_X, mScroll->centerSpriteY[0]);
    OAM::RenderSub(&gScrollCenterSprite, SCROLL_CENTER_SPRITE_X, mScroll->centerSpriteY[1]);
}

void daDemo_c::ScrollBackgrounds() {
    mScroll->bg1X -= 1;
    mScroll->bg0X += 1;
    SetSubBg0Offset(mScroll->bg0X, mScroll->bg0Y);
    SetSubBg1Offset(mScroll->bg1X, mScroll->bg1Y);
}

int daDemo_c::FreeScroll() {
    ::operator delete(this->mScroll);
    return 1;
}

int daDemo_c::UpdateScroll() {
    switch (mScroll->state) {
    case SCROLL_STATE_SLIDE_IN:
        if (gSceneFader->IsAtStart() != 0) {
            mScroll->centerSpriteY[0]++;
            mScroll->centerSpriteY[1]--;
            if (mScroll->centerSpriteY[0] == SCROLL_CENTER_SLIDE_END_Y) {
                mScroll->state++;
            }
        }
        break;
    case SCROLL_STATE_WAIT_ZOOM:
        if (this->mCue == SCROLL_CUE_ZOOM) {
            gMapIntroZooming = 1;
            mScroll->state++;
        }
        break;
    case SCROLL_STATE_SCROLL_UP:
        if ((gGlobalTimer & 1) == 0) {
            mScroll->bg1Y++;
            mScroll->bg0Y--;
            if (mScroll->bg1Y >= SCROLL_BG_FADE_Y) {
                int i;
                int v;
                mScroll->state++;
                i = 0;
                v = 1;
                for (; i < SCROLL_NUM_SPRITES; i++) {
                    mScroll->spriteDelay[i] = v;
                    v += SCROLL_SPRITE_DELAY_STEP;
                }
            }
        }
        ScrollBackgrounds();
        StepFade();
        break;
    case SCROLL_STATE_FADE:
        StepFade();
        ScrollBackgrounds();
        break;
    case SCROLL_STATE_WAIT_CUE:
        if (this->mCue == SCROLL_CUE_SCROLL_OUT) {
            mScroll->state++;
        }
        ScrollBackgrounds();
        break;
    case SCROLL_STATE_SCROLL_OUT:
        if ((gGlobalTimer & 1) == 0) {
            mScroll->bg1Y++;
            mScroll->bg0Y--;
            if (mScroll->bg1Y >= SCROLL_BG_END_Y) {
                mScroll->state++;
                gSubScreenLayers = gSubScreenLayers & ~(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1);
                GXS_SetVisiblePlane(gSubScreenLayers);
            }
        }
        ScrollBackgrounds();
        break;
    case SCROLL_STATE_DONE:
        break;
    }

    DrawCenterSprites();
    RespawnSprites();
    StepSprites();
    return 1;
}

int daDemo_c::CreateScroll() {
    this->mScroll = (daDemo_c::ScrollState *)::operator new(SCROLL_STATE_BYTES);
    this->mScroll->bg0X = SCROLL_BG0_START_X;
    this->mScroll->bg0Y = SCROLL_BG0_START_Y;
    this->mScroll->bg1X = 0;
    this->mScroll->bg1Y = 0;
    this->mScroll->centerSpriteY[0] = (u16)SCROLL_CENTER_SLIDE_START_Y;
    this->mScroll->centerSpriteY[1] = SCROLL_CENTER_SLIDE_BOTTOM_Y;
    this->mScroll->fadeLevel = SCROLL_FADE_LEVELS;
    SetSubBg0Offset(this->mScroll->bg0X, this->mScroll->bg0Y);
    SetSubBg1Offset(this->mScroll->bg1X, this->mScroll->bg1Y);
    return 1;
}

int daDemo_c::SetCue(unsigned char *src) {
    this->mCue = src[0];
    return 1;
}

int daDemo_c::StartScroll() {
    return CreateScroll();
}

void StaffRoll::DrawSparkles() {
    struct OamEnt *e = (struct OamEnt *)this->kira.trackingRecords;
    int i;
    for (i = 0; i < STAFF_NUM_SPARKLES; i++, e++) {
        int idx;
        int s;
        if (e->enabled == 0)
            continue;
        idx = 0;
        if (e->ang & SPARKLE_ANG_SECOND_SPRITE)
            idx = 1;
        s = e->ang / 512;
        if (s >= SPARKLE_MAX_STEP)
            s = SPARKLE_MAX_STEP;
        if (s == 0)
            continue;
        OAM::Render(1, sSparkleSprites[idx], e->x, e->y, -1, 1, ((SPARKLE_MAX_STEP - s) << 10) + FX32_ONE, 0);
    }
}

void StaffRoll::SpawnSparkle(int p1, int p2, int p3, s16 p4) {
    kira.mDefinitionCallbackParam = p3;
    kira.mSystemCallbackParam = p4;
    kiraParticle = Particle::System::New(kiraParticle, kPtclEndingStarSparkle, p1 << 12, p2 << 12,
                                         0, 0, &kira);
}

int StaffRoll::UpdateBurst() {
    if (burstActive == 0)
        return burstActive;

    burstTimer += 1;

    if (burstDefParam != KIRA_DEF_PARAM_MAX) {
        if (burstTimer == sStarBurstTimes[burstPeriods & BURST_TIMES_MASK]) {
            burstDefParam += KIRA_PARAM_STEP;
            if (burstDefParam >= KIRA_DEF_PARAM_MAX)
                burstDefParam = KIRA_DEF_PARAM_MAX;
        }
    }

    if (burstSysParam != KIRA_SYS_PARAM_MAX) {
        if (burstPeriods >= KIRA_SYS_FIRST_PERIOD) {
            if ((burstTimer & KIRA_SYS_STEP_MASK) == KIRA_SYS_STEP_MASK) {
                burstSysParam += KIRA_PARAM_STEP;
                if (burstSysParam >= KIRA_SYS_PARAM_MAX)
                    burstSysParam = KIRA_SYS_PARAM_MAX;
            }
        }
    }

    SpawnSparkle(STAFF_BURST_X, STAFF_BURST_Y, burstDefParam, burstSysParam);
    SpawnSparkle(STAFF_BURST_X, STAFF_BURST_Y, burstDefParam, burstSysParam);

    if (burstTimer >= KIRA_PERIOD_FRAMES) {
        burstTimer = 0;
        burstPeriods += 1;
    }
    if (burstPeriods < BURST_NUM_PERIODS)
        return burstPeriods;
    return StopBurst();
}

void StaffRoll::StartBurst() {
    burstActive = 1;
    burstDefParam = KIRA_PARAM_START;
    burstSysParam = KIRA_PARAM_START;
    burstTimer = 0;
    burstPeriods = 0;
}

int StaffRoll::StopBurst() {
    burstActive = 0;
    return (int)this;
}

void StaffRoll::DrawTheEnd() {
    int x, y;
    int idx;

    if (endVisible == 0)
        return;

    x = endX >> 0xc;
    y = endY >> 0xc;
    idx = 0;
    if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) idx = 1;
    else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH || GetOwnerLanguage() == OS_LANGUAGE_SPANISH) idx = THE_END_SPRITE_FRENCH_SPANISH;
    else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) idx = THE_END_SPRITE_ITALIAN;

    OAM::Render(0, sTheEndSpritesByLanguage[idx], x, y, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
}

void StaffRoll::ShowTheEnd() {
    endActive = 1;
    endVisible = 1;
    endX = FX32_CONST(128);
    endY = FX32_CONST(96);
}

void StaffRoll::HideTheEnd() {
    endActive = 0;
    endVisible = 0;
}

void StaffRoll::FinishCredit(int i) {
    this->credit[i].active = 0;
}

void StaffRoll::WaitCreditBeforeFinish(int i) {
    this->credit[i].timer++;
    if (this->credit[i].timer < CREDIT_HOLD_FRAMES)
        return;
    this->credit[i].timer = 0;
    this->credit[i].step++;
}

void StaffRoll::FadeInCredit(int idx) {
    if (credit[idx].timer == 0) {
        gSubScreenLayers |= GX_PLANEMASK_BG0;
    }
    credit[idx].timer++;
    credit[idx].blendTimer++;

    if (credit[idx].blendTimer >= CREDIT_BLEND_STEP_FRAMES) {
        credit[idx].blendTimer = 0;
        credit[idx].blend++;
        unsigned char cnt = credit[idx].blend;
        G2S_SetBlendAlpha(1, CREDIT_BLEND_TARGET, cnt, CREDIT_BLEND_LEVELS - cnt);
    }

    if (credit[idx].timer < CREDIT_FADE_FRAMES) {
        return;
    }
    credit[idx].timer = 0;
    credit[idx].step++;
    G2S_BlendNone();
}

void StaffRoll::FadeOutCredit(int idx) {
    credit[idx].timer++;
    credit[idx].blendTimer++;

    if (credit[idx].blendTimer >= CREDIT_BLEND_STEP_FRAMES) {
        credit[idx].blendTimer = 0;
        credit[idx].blend++;
        unsigned char cnt = credit[idx].blend;
        G2S_SetBlendAlpha(1, CREDIT_BLEND_TARGET, CREDIT_BLEND_LEVELS - cnt, cnt);
    }

    if (credit[idx].timer < CREDIT_FADE_FRAMES) {
        return;
    }
    credit[idx].timer = 0;
    credit[idx].step++;
    credit[idx].message++;
    credit[idx].blend = 0;
    credit[idx].blendTimer = 0;
    gSubScreenLayers &= ~GX_PLANEMASK_BG0;
    Message::DisplayCreditText(credit[idx].message);
}

void StaffRoll::WaitCreditBeforeFadeOut(int i) {
    this->credit[i].timer++;
    if (this->credit[i].timer < CREDIT_HOLD_FRAMES)
        return;
    this->credit[i].timer = 0;
    this->credit[i].step++;
}

void StaffRoll::WaitCreditStart(int i) {
    this->credit[i].timer++;
    if (this->credit[i].timer < CREDIT_START_FRAMES)
        return;
    this->credit[i].timer = 0;
    this->credit[i].step++;
}

extern StaffRollStep sCreditSteps[];
void StaffRoll::UpdateCredit() {
    if (this->credit[0].active == 0)
        return;
    (this->*sCreditSteps[this->credit[0].step])(0);
}

void StaffRoll::StartCredit(int n) {
    if (n == 0) return;
    if (n == CREDIT_NO_TEXT) return;
    credit[0].active = 1;
    credit[0].step = 0;
    credit[0].timer = 0;
    credit[0].blendTimer = 0;
    credit[0].blend = 0;
    n = (n - 1) << 1;
    credit[0].message = (unsigned char)n;
    Message::ResetSubBg0ScreenMap();
    Message::DisplayCreditText(n & 0xff);
    gSubScreenLayers |= GX_PLANEMASK_BG0;
}

void StaffRoll::StopCredit() {
    credit[0].active = 0;
}

void StaffRoll::DrawDolls() {
    int i;
    for (i = 0; i < STAFF_NUM_DOLLS; i++) {
        if (dolls[i].visible != 0) {
            OAM::RenderSub(gStaffRollDollSprites[dolls[i].frame], dolls[i].x >> 12, dolls[i].y >> 12,
                           -1, dolls[i].priority);
        }
    }
}

void StaffRoll::MoveDolls(int a, int b) {
    int i = 0;
    do {
        if (dolls[i].active != 0) {
            dolls[i].x -= a;
            dolls[i].y -= b;
        }
        i++;
    } while (i < STAFF_NUM_DOLLS);
}

void StaffRoll::AdvanceDollFrames() {
    int i;
    for (i = 0; i < STAFF_NUM_DOLLS; i++) {
        if (dolls[i].active != 0) {
            dolls[i].frame++;
        }
    }
}

void StaffRoll::PlaceDolls(int count) {
    int i;
    int idx = CountUnlockedCharacters() - DOLL_LAYOUT_MIN_CHARACTERS;
    if (idx < 0) idx = 0;
    for (i = 0; i < count + 1; i++) {
        int ok = 0;
        if (i == 0 || i == 1 || i == STAFF_NUM_DOLLS - 1) {
            ok++;
        } else if (i == DOLL_SLOT_WARIO) {
            if (SaveData::IsCharacterUnlocked(STAFF_CHAR_WARIO))
                ok++;
        } else {
            if (SaveData::IsCharacterUnlocked(STAFF_CHAR_LUIGI))
                ok++;
        }
        if (ok) {
            const int *p;
            dolls[i].active = 1;
            dolls[i].visible = 1;
            p = sDollLayoutByCharacterCount[idx];
            dolls[i].x = (p[i * DOLL_LAYOUT_STRIDE + 0] + DOLL_ORIGIN_X) << 12;
            dolls[i].y = (p[i * DOLL_LAYOUT_STRIDE + 1] + DOLL_ORIGIN_Y) << 12;
            dolls[i].priority = (u8)p[i * DOLL_LAYOUT_STRIDE + DOLL_LAYOUT_PRIORITY];
            dolls[i].frame = (u8)p[i * DOLL_LAYOUT_STRIDE + DOLL_LAYOUT_FRAME];
        }
    }
}

void StaffRoll::ClearDolls() {
    int i;
    for (i = 0; i < STAFF_NUM_DOLLS; i++) {
        dolls[i].active = 0;
        dolls[i].visible = 0;
    }
}

void StaffRoll::WidenWindow(int i) {
    unsigned short t;
    int oldA, oldB;
    int cc, dd, ee, ff;

    t = this->window[i].delay;
    if (t != 0) {
        this->window[i].delay = t - 1;
        return;
    }

    this->window[i].left -= this->window[i].stepX;
    this->window[i].top -= this->window[i].stepY;
    this->window[i].right += this->window[i].stepX;
    this->window[i].bottom += this->window[i].stepY;

    oldA = this->window[i].bgX;
    oldB = this->window[i].bgY;
    this->window[i].bgX = oldA + this->window[i].stepX;
    this->window[i].bgY += this->window[i].stepY;

    if (this->window[i].bgX >= 0)
        this->window[i].bgX = 0;
    if (this->window[i].bgY >= 0)
        this->window[i].bgY = 0;
    if (this->window[i].left < 0)
        this->window[i].left = 0;
    if (this->window[i].top < 0)
        this->window[i].top = 0;
    if (this->window[i].right >= FX32_CONST(255))
        this->window[i].right = FX32_CONST(255);
    if (this->window[i].bottom >= FX32_CONST(192))
        this->window[i].bottom = FX32_CONST(192);
    if (this->window[i].bgX > 0)
        this->window[i].bgX = 0;
    if (this->window[i].bgY > 0)
        this->window[i].bgY = 0;

    cc = this->window[i].bgX - oldA;
    this->MoveDolls(cc, this->window[i].bgY - oldB);

    ee = this->window[i].right >> 12;
    ff = this->window[i].bottom >> 12;
    cc = this->window[i].left >> 12;
    dd = this->window[i].top >> 12;
    G2S_SetWnd1Position(cc, dd, ee, ff);
    SetSubBg1Offset(this->window[i].bgX >> 12, this->window[i].bgY >> 12);
    SetSubBg2Offset(this->window[i].bgX >> 12, this->window[i].bgY >> 12);
}

void StaffRoll::SetupWidenWindow(int i) {
    this->window[i].delay = WINDOW_WIDEN_DELAY_FRAMES;
    this->window[i].stepX = WINDOW_STEP;
    this->window[i].stepY = WINDOW_STEP;
    this->window[i].step = 1;
}

void StaffRoll::UpdateWidenWindow(int idx) {
    unsigned char sel = this->window[idx].step;
    (this->*sWidenWindowSteps[sel])(idx);
}

void StaffRoll::ShrinkWindowTopUnused(int i) {
    this->window[i].top += WINDOW_STEP;
    if (this->window[i].top >= WINDOW_CENTER_Y) {
        this->window[i].top = WINDOW_CENTER_Y;
        this->window[i].active = 0;
        this->window[i].step = 0;
    }
    int left = this->window[i].left >> 0xc;
    int right = this->window[i].right >> 0xc;
    int bottom = this->window[i].bottom >> 0xc;
    int top = this->window[i].top >> 0xc;
    G2S_SetWnd1Position(left, top, right, bottom);
}

void StaffRoll::ShrinkWindowTop(int i) {
    this->window[i].top += WINDOW_STEP;
    if (this->window[i].top >= WINDOW_CENTER_Y) {
        this->window[i].top = WINDOW_CENTER_Y;
        this->window[i].active = 0;
        this->window[i].step = 0;
    }
    int left = this->window[i].left >> 0xc;
    int right = this->window[i].right >> 0xc;
    int bottom = this->window[i].bottom >> 0xc;
    int top = this->window[i].top >> 0xc;
    G2S_SetWnd1Position(left, top, right, bottom);
}

void StaffRoll::GrowWindow(int idx) {
    int flag;
    int a, b, c, d;
    int bs, cs, ds, as_;
    this->window[idx].left -= WINDOW_STEP;
    this->window[idx].top -= WINDOW_STEP;
    this->window[idx].right += WINDOW_STEP;
    this->window[idx].bottom += WINDOW_STEP;
    flag = 0;
    if (this->window[idx].left <= WINDOW_OPEN_LEFT)
        this->window[idx].left = WINDOW_OPEN_LEFT;
    if (this->window[idx].top <= WINDOW_OPEN_MAX_TOP)
        this->window[idx].top = WINDOW_OPEN_MAX_TOP;
    if (this->window[idx].right >= WINDOW_OPEN_RIGHT)
        this->window[idx].right = WINDOW_OPEN_RIGHT;
    if (this->window[idx].bottom >= WINDOW_OPEN_BOTTOM) {
        this->window[idx].bottom = WINDOW_OPEN_BOTTOM;
        flag++;
    }
    if (flag != 0)
        this->window[idx].step++;
    a = this->window[idx].top;
    b = this->window[idx].left;
    c = this->window[idx].right;
    d = this->window[idx].bottom;
    bs = b >> 12;
    cs = c >> 12;
    ds = d >> 12;
    as_ = a >> 12;
    G2S_SetWnd1Position(bs, as_, cs, ds);
}

void StaffRoll::BeginOpenWindow(int i) {
    this->window[i].left = WINDOW_CENTER_X;
    this->window[i].top = WINDOW_CENTER_Y;
    this->window[i].right = WINDOW_CENTER_X;
    this->window[i].bottom = WINDOW_CENTER_Y;
    GXS_SetVisibleWnd(GX_WNDMASK_W1);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                               GX_WND_PLANEMASK_OBJ,
                           true);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_OBJ, true);
    {
        int a = this->window[i].left >> 12;
        int d = this->window[i].right >> 12;
        int e = this->window[i].bottom >> 12;
        int b = this->window[i].top >> 12;
        G2S_SetWnd1Position(a, b, d, e);
    }
    this->window[i].bgX = -WINDOW_BG_START_X;
    this->window[i].bgY = -WINDOW_BG_START_Y;
    SetSubBg1Offset(this->window[i].bgX >> 12, this->window[i].bgY >> 12);
    SetSubBg2Offset(this->window[i].bgX >> 12, this->window[i].bgY >> 12);
    gSubScreenLayers |= (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    this->window[i].step = this->window[i].step + 1;
}

void StaffRoll::UpdateOpenWindow(int idx) {
    unsigned char sel = this->window[idx].step;
    (this->*sOpenWindowSteps[sel])(idx);
}

void StaffRoll::ResetWindowStep(int idx) {
    this->window[idx].step = 0;
}

extern StaffRollStep sWindowSteps[];
void StaffRoll::UpdateWindow() {
    if (this->window[0].active == 0)
        return;
    (this->*sWindowSteps[this->window[0].kind])(0);
}

void StaffRoll::StartWidenWindow() {
    SetupWindow();
    window[0].active = 1;
    window[0].kind = WINDOW_KIND_WIDEN;
    window[0].step = 0;
}

void StaffRoll::SetupWindow() {
    window[0].left = WINDOW_OPEN_LEFT;
    window[0].top = WINDOW_CENTER_Y;
    window[0].right = WINDOW_OPEN_RIGHT;
    window[0].bottom = WINDOW_OPEN_BOTTOM;
    GXS_SetVisibleWnd(GX_WNDMASK_W1);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 |
                               GX_WND_PLANEMASK_OBJ,
                           true);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0, true);
    {
        int a = window[0].left >> 12;
        int d = window[0].right >> 12;
        int e = window[0].bottom >> 12;
        int b = window[0].top >> 12;
        G2S_SetWnd1Position(a, b, d, e);
    }
    window[0].bgX = -WINDOW_BG_START_X;
    window[0].bgY = -WINDOW_BG_START_Y;
    SetSubBg1Offset(window[0].bgX >> 12, window[0].bgY >> 12);
    SetSubBg2Offset(window[0].bgX >> 12, window[0].bgY >> 12);
    gSubScreenLayers |= (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
}

void StaffRoll::StartOpenWindow() {
    window[0].active = 1;
    window[0].kind = 1;
    window[0].step = 0;
}

void StaffRoll::StopWindow() {
    window[0].active = 0;
}

extern "C" {
extern OamAttr *sStarSprites[];
}

void StaffRoll::DrawStars() {
    Star *star = stars;
    int i;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        if (star->visible) {
            OAM::Render(true, sStarSprites[i], star->x >> 0xc, star->y >> 0xc, -1, 1, 0);
        }
        star++;
    }
}

void StaffRoll::UpdateStarFrame(int idx) {
    stars[idx].frameTimer++;
    if (stars[idx].frameTimer < STAR_FRAME_TICKS)
        return;
    stars[idx].frameTimer = 0;
    stars[idx].frame++;
    if (stars[idx].holdFrame != 0) {
        if (stars[idx].frame >= STAR_FRAME_HOLD)
            stars[idx].frame = STAR_FRAME_HOLD;
    } else if (stars[idx].frame >= STAR_NUM_FRAMES) {
        stars[idx].frame = 0;
    }

    for (int i = 0; i < STAR_CHAR_ROWS; i++) {
        int v = sStarFrameTiles[stars[idx].frame];
        int src = i * STAR_CHAR_ROW_STRIDE + ((v & STAR_TILE_COLUMN_MASK) << 8);
        if (v & STAR_TILE_SECOND_BANK)
            src += STAR_CHAR_BANK_BYTES;
        MI_CpuCopy16(starChars + src, (u8 *)G2S_GetOBJCharPtr() + STAR_OBJ_CHAR_OFFSET + idx * STAR_OBJ_SLOT_BYTES + i * STAR_OBJ_ROW_BYTES,
                     STAR_TILE_COPY_BYTES);
    }
}

void StaffRoll::OrbitStarAtSwoopEnd(int idx) {
    StaffRoll::Star *arr = this->stars;
    int a;
    int b;
    a = FX_SinCosTable_[((arr[idx].heading >> 4) * 2) + 1];
    b = arr[idx].radius;
    arr[idx].x = FX_MUL(a, b) + FX32_CONST(224.0);
    a = FX_SinCosTable_[(arr[idx].heading >> 4) * 2];
    b = arr[idx].radius;
    arr[idx].y = FX_MUL(a, b) + FX32_CONST(102.0);
    if (arr[idx].radius > FX32_CONST(24)) {
        arr[idx].radius = arr[idx].radius - STAR_SWOOP_RADIUS_STEP;
    }
    arr[idx].heading += DEG(2.8125);
}

void StaffRoll::FlyStarToTarget(int i) {
    int idx, dx, dy;
    unsigned short ang;
    unsigned short target;

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2 + 1];
        int spd = this->stars[i].speed;
        this->stars[i].x += FX_MUL(tv, spd);
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2];
        int spd = this->stars[i].speed;
        this->stars[i].y += FX_MUL(tv, spd);
    }

    this->stars[i].speed += STAR_SWOOP_ACCEL;

    dx = STAR_SWOOP_TARGET_X - (this->stars[i].x >> 12);
    dy = STAR_SWOOP_TARGET_Y - (this->stars[i].y >> 12);

    if (dx >= -STAR_ARRIVE_DIST && dx <= STAR_ARRIVE_DIST && dy >= -STAR_ARRIVE_DIST && dy <= STAR_ARRIVE_DIST) {
        this->stars[i].step += 1;
        this->stars[i].delay = 0;
        this->stars[i].heading = DEG(270);
        this->stars[i].radius = FX32_CONST(32);
        this->stars[i].x = FX32_CONST(224);
        this->stars[i].y = FX32_CONST(70);
        return;
    }

    target = cstd::atan2(dy, dx);
    ang = this->stars[i].heading;
    if (target > ang) {
        this->stars[i].heading += DEG(0.703125);
        if (target <= this->stars[i].heading)
            this->stars[i].heading = target;
    } else {
        if (ang <= target)
            return;
        this->stars[i].heading -= DEG(0.703125);
        if (this->stars[i].heading <= target)
            this->stars[i].heading = target;
    }
}

void StaffRoll::StartStarSwoop(int i) {
    if (this->stars[i].delay != 0) {
        this->stars[i].delay = this->stars[i].delay - 1;
        return;
    }
    this->stars[i].x = -FX32_CONST(16);
    this->stars[i].y = -FX32_CONST(16);
    this->stars[i].speed = FX32_CONST(2);
    this->stars[i].heading = 0;
    this->stars[i].delay = 0;
    this->stars[i].step = this->stars[i].step + 1;
}

void StaffRoll::UpdateStarSwoop(int idx) {
    unsigned char sel = this->stars[idx].step;
    (this->*sStarSwoopSteps[sel])(idx);
}

void StaffRoll::StarStep8FlyInAndOrbit(int i) {
    int idx, dx, dy;
    unsigned short ang;
    unsigned short target;
    unsigned short v;
    int j;

    v = this->stars[i].delay;
    if (v != 0) {
        this->stars[i].delay = v - 1;
        return;
    }

    if (this->stars[i].phase == 0) {
        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].speed;
            this->stars[i].x += FX_MUL(tv, spd);
        }

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].speed;
            this->stars[i].y += FX_MUL(tv, spd);
        }

        if (this->stars[i].speed >= FX32_CONST(2))
            this->stars[i].speed -= STAR_APPROACH_DECEL;

        dx = (this->stars[i].targetX - this->stars[i].x) >> 12;
        dy = (this->stars[i].targetY - this->stars[i].y) >> 12;

        if (dx >= -STAR_ARRIVE_DIST && dx <= STAR_ARRIVE_DIST && dy >= -STAR_ARRIVE_DIST && dy <= STAR_ARRIVE_DIST) {
            this->stars[i].phase += 1;
            this->stars[i].orbitTravel = 0;
            this->stars[i].heading = DEG(270);
            return;
        }

        target = cstd::atan2(dy, dx);
        ang = this->stars[i].heading;
        if (target > ang) {
            this->stars[i].heading += DEG(1.40625);
            if (target <= this->stars[i].heading)
                this->stars[i].heading = target;
        } else {
            if (ang <= target)
                return;
            this->stars[i].heading -= DEG(1.40625);
            if (this->stars[i].heading <= target)
                this->stars[i].heading = target;
        }
        return;
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2 + 1];
        int spd = this->stars[i].radius;
        this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
    }
    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2];
        int spd = this->stars[i].radius;
        this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
    }
    this->stars[i].heading += this->stars[i].angSpeed;
    this->stars[i].orbitTravel += this->stars[i].angSpeed;

    if (i != this->CountUnlockedCharacters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbitTravel < STAR_FULL_TURN)
        return;

    for (j = 0; j < STAFF_NUM_STARS; j++) {
        if (this->stars[j].active != 0) {
            this->stars[j].step = 1;
            this->stars[j].loops = 0;
            this->stars[j].phase = 0;
            this->stars[j].radius = FX32_CONST(56);
            this->stars[j].heading = sStarStep8ArrivalHeadings[j];
            this->stars[j].orbitTravel = 0;
            this->stars[j].angSpeed = STAR_ORBIT_SPEED_MAX;
        }
    }
}

void StaffRoll::StarStep7OrbitAndLeave(int i) {
    if (this->stars[i].frame == 0) {
        if (this->stars[i].frameTimer == 0) {
            this->stars[i].loops += 1;
        }
    }

    if (this->stars[i].phase == 0) {
        int idx;
        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].radius;
            this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
        }
        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].radius;
            this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
        }

        this->stars[i].heading -= this->stars[i].angSpeed;
        this->stars[i].orbitTravel += this->stars[i].angSpeed;

        if (this->stars[0].phase != 0) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_FAST;
        } else {
            if (this->stars[i].angSpeed < STAR_ORBIT_SPEED_MAX) {
                this->stars[i].angSpeed += STAR_ORBIT_ACCEL_SLOW;
                if (this->stars[i].angSpeed > STAR_ORBIT_SPEED_MAX)
                    this->stars[i].angSpeed = STAR_ORBIT_SPEED_MAX;
            }
        }

        if ((unsigned int)this->stars[i].orbitTravel >= (unsigned int)sStarStep7OrbitArcs[i] &&
            this->holdOrbit == 0) {
            this->stars[i].phase += 1;
            this->stars[i].flyTimer = 0;
            this->stars[i].speed = FX32_CONST(2);
        }

        if (this->CountUnlockedCharacters() != STAFF_THREE_UNLOCKED)
            return;
        if ((unsigned int)this->stars[i].orbitTravel < STAR_THREE_STAR_ARC)
            return;
        if (i != STAR_SLOT_THIRD)
            return;
        if (this->holdOrbit != 0)
            return;
        this->stars[i].phase += 1;
        this->stars[i].flyTimer = 0;
        this->stars[i].speed = FX32_CONST(2);
        return;
    }

    this->stars[i].flyTimer += 1;
    this->stars[i].x += this->stars[i].speed;
    this->stars[i].speed += FX32_CONST(0.1875);
    if (this->stars[0].flyTimer < STAR_LEAVE_FRAMES_LONG)
        return;
    {
        this->stars[i].step += 1;
        this->stars[i].loops = 0;
        this->stars[i].phase = 0;
        this->stars[i].radius = FX32_CONST(56);
        this->stars[i].heading = 0;
        this->stars[i].delay = sStarStep7ReturnOrder[i] << 6;
        this->stars[i].x = -FX32_CONST(16);
        this->stars[i].y = 0;
        this->stars[i].angSpeed = STAR_RETURN_ORBIT_SPEED;
        this->stars[i].speed = FX32_CONST(5.5);
        this->stars[i].targetX = FX32_CONST(128);
        this->stars[i].targetY = FX32_CONST(40);
    }
}

void StaffRoll::StarStep6FlyInAndOrbit(int idx) {
    {
        unsigned short v = this->stars[idx].delay;
        if (v != 0) {
            this->stars[idx].delay = v - 1;
            return;
        }
    }
    if (this->stars[idx].phase == 0) {
        int idxa;
        short tv;
        int spd;
        idxa = this->stars[idx].heading >> 4;
        {
            tv = FX_SinCosTable_[idxa * 2 + 1];
            spd = this->stars[idx].speed;
            this->stars[idx].x += FX_MUL(tv, spd);
        }
        idxa = this->stars[idx].heading >> 4;
        {
            tv = FX_SinCosTable_[idxa * 2];
            spd = this->stars[idx].speed;
            this->stars[idx].y += FX_MUL(tv, spd);
        }
        if (this->stars[idx].speed <= -FX32_CONST(2))
            this->stars[idx].speed += STAR_APPROACH_DECEL;
        {
            int dx = (this->stars[idx].targetX - this->stars[idx].x) >> 12;
            int dy = (this->stars[idx].targetY - this->stars[idx].y) >> 12;
            if (dx >= -STAR_ARRIVE_DIST && dx <= STAR_ARRIVE_DIST && dy >= -STAR_ARRIVE_DIST && dy <= STAR_ARRIVE_DIST) {
                this->stars[idx].phase++;
                this->stars[idx].orbitTravel = 0;
                this->stars[idx].heading = DEG(270);
                return;
            }
            {
                unsigned short a = (unsigned short)cstd::atan2(dy, dx);
                unsigned short cur = this->stars[idx].heading;
                if (a > cur) {
                    unsigned short nv;
                    this->stars[idx].heading += DEG(1.40625);
                    nv = this->stars[idx].heading;
                    if (a <= nv)
                        this->stars[idx].heading = a;
                    return;
                }
                if (cur > a) {
                    unsigned short nv2;
                    this->stars[idx].heading -= DEG(1.40625);
                    nv2 = this->stars[idx].heading;
                    if (nv2 <= a)
                        this->stars[idx].heading = a;
                    return;
                }
                return;
            }
        }
    }
    {
        int idxa;
        short tv;
        int spd;
        idxa = this->stars[idx].heading >> 4;
        {
            tv = FX_SinCosTable_[idxa * 2 + 1];
            spd = this->stars[idx].radius;
            this->stars[idx].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
        }
        idxa = this->stars[idx].heading >> 4;
        {
            tv = FX_SinCosTable_[idxa * 2];
            spd = this->stars[idx].radius;
            this->stars[idx].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
        }
        this->stars[idx].heading -= this->stars[idx].angSpeed;
        this->stars[idx].orbitTravel += this->stars[idx].angSpeed;
    }
    if (idx != this->CountUnlockedCharacters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbitTravel < (unsigned int)STAR_FULL_TURN)
        return;
    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = sStarStep6ArrivalHeadings[j];
                if (this->CountUnlockedCharacters() == STAFF_THREE_UNLOCKED) {
                    if (j == STAR_SLOT_THIRD)
                        this->stars[j].heading = 0;
                }
                this->stars[j].orbitTravel = 0;
            }
        }
    }
}

void StaffRoll::StarStep5OrbitAndLeave(int i) {
    if (this->stars[i].phase == 0) {
        int idx;

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].radius;
            this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
        }

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].radius;
            this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
        }

        this->stars[i].heading -= this->stars[i].angSpeed;
        this->stars[i].orbitTravel += this->stars[i].angSpeed;

        if (this->stars[0].phase != 0) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_FAST;
        } else if (this->stars[i].angSpeed < STAR_ORBIT_SPEED_MAX) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_SLOW;
            if (this->stars[i].angSpeed > STAR_ORBIT_SPEED_MAX)
                this->stars[i].angSpeed = STAR_ORBIT_SPEED_MAX;
        }

        if ((u32)this->stars[i].orbitTravel < (u32)sStarStep5OrbitArcs[i])
            return;
        if (this->holdOrbit != 0)
            return;

        this->stars[i].phase++;
        this->stars[i].flyTimer = 0;

        if (i == 0 || i == STAR_SLOT_FOURTH) {
            this->stars[i].speed = FX32_CONST(2);
        } else {
            this->stars[i].speed = -FX32_CONST(2);
        }

        if (this->CountUnlockedCharacters() != STAFF_THREE_UNLOCKED)
            return;
        if (i != STAR_SLOT_THIRD)
            return;
        if (this->holdOrbit == 0)
            this->stars[i].speed = FX32_CONST(2);
        return;
    }

    this->stars[i].flyTimer++;
    this->stars[i].x += this->stars[i].speed;

    if (this->CountUnlockedCharacters() == STAFF_THREE_UNLOCKED && i == STAR_SLOT_THIRD) {
        this->stars[i].speed += FX32_CONST(0.1875);
    } else if (i == 0 || i == STAR_SLOT_FOURTH) {
        this->stars[i].speed += FX32_CONST(0.1875);
    } else {
        this->stars[i].speed -= FX32_CONST(0.1875);
    }

    if (this->stars[0].flyTimer < STAR_LEAVE_FRAMES_SHORT)
        return;

    {
        this->stars[i].step++;
        this->stars[i].loops = 0;
        this->stars[i].phase = 0;
        this->stars[i].radius = FX32_CONST(56);
        this->stars[i].heading = DEG(180);
        this->stars[i].delay = (u16)(sStarStep5ReturnOrder[i] << 6);

        if (this->CountUnlockedCharacters() == STAFF_THREE_UNLOCKED) {
            if (i == STAR_SLOT_THIRD)
                this->stars[i].delay = STAR_RETURN_DELAY_STEP;
        }
    }

    this->stars[i].x = FX32_CONST(272);
    this->stars[i].y = 0;
    this->stars[i].angSpeed = STAR_RETURN_ORBIT_SPEED;
    this->stars[i].speed = FX32_CONST(5.5);
    this->stars[i].targetX = FX32_CONST(128);
    this->stars[i].targetY = FX32_CONST(40);
}

void StaffRoll::StarStep4FlyInAndOrbit(int i) {
    int idx, dx, dy;
    unsigned short ang;
    unsigned short target;
    unsigned short v;

    v = this->stars[i].delay;
    if (v != 0) {
        this->stars[i].delay = v - 1;
        return;
    }

    if (this->stars[i].phase == 0) {
        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].speed;
            this->stars[i].x += FX_MUL(tv, spd);
        }

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].speed;
            this->stars[i].y += FX_MUL(tv, spd);
        }

        if (this->stars[i].speed <= -FX32_CONST(2))
            this->stars[i].speed += STAR_APPROACH_DECEL;

        dx = (this->stars[i].targetX - this->stars[i].x) >> 12;
        dy = (this->stars[i].targetY - this->stars[i].y) >> 12;

        if (dx >= -STAR_ARRIVE_DIST && dx <= STAR_ARRIVE_DIST && dy >= -STAR_ARRIVE_DIST && dy <= STAR_ARRIVE_DIST) {
            this->stars[i].phase++;
            this->stars[i].orbitTravel = 0;
            this->stars[i].heading = DEG(270);
            return;
        }

        {
            int raw = cstd::atan2(dy, dx);
            ang = this->stars[i].heading;
            target = raw;
        }
        if (target > ang) {
            unsigned short nv;
            this->stars[i].heading += DEG(1.40625);
            nv = this->stars[i].heading;
            if (target <= nv)
                this->stars[i].heading = target;
            return;
        }
        if (ang > target) {
            unsigned short nv2;
            this->stars[i].heading -= DEG(1.40625);
            nv2 = this->stars[i].heading;
            if (nv2 <= target)
                this->stars[i].heading = target;
            return;
        }
        return;
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2 + 1];
        int spd = this->stars[i].radius;
        this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2];
        int spd = this->stars[i].radius;
        this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
    }

    this->stars[i].heading -= this->stars[i].angSpeed;
    this->stars[i].orbitTravel += this->stars[i].angSpeed;

    if (i != this->CountUnlockedCharacters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbitTravel < STAR_FULL_TURN)
        return;

    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = sStarStep4ArrivalHeadings[j];
                if (this->CountUnlockedCharacters() == STAFF_THREE_UNLOCKED) {
                    if (j == STAR_SLOT_THIRD)
                        this->stars[j].heading = 0;
                }
                this->stars[j].orbitTravel = 0;
            }
        }
    }
}

void StaffRoll::StarStep3OrbitAndLeave(int i) {
    if (this->stars[i].frame == 0) {
        if (this->stars[i].frameTimer == 0)
            this->stars[i].loops++;
    }

    if (this->stars[i].phase == 0) {
        int idx;

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].radius;
            this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
        }

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].radius;
            this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
        }

        this->stars[i].heading += this->stars[i].angSpeed;
        this->stars[i].orbitTravel += this->stars[i].angSpeed;

        if (this->stars[0].phase != 0) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_FAST;
        } else {
            if (this->stars[i].angSpeed < STAR_ORBIT_SPEED_MAX) {
                this->stars[i].angSpeed += STAR_ORBIT_ACCEL_SLOW;
                if (this->stars[i].angSpeed > STAR_ORBIT_SPEED_MAX)
                    this->stars[i].angSpeed = STAR_ORBIT_SPEED_MAX;
            }
        }

        if ((u32)this->stars[i].orbitTravel < (u32)sStarStep3OrbitArcs[i])
            return;

        if (this->holdOrbit != 0)
            return;

        this->stars[i].phase++;
        this->stars[i].flyTimer = 0;
        this->stars[i].speed = -FX32_CONST(2);
        return;
    }

    this->stars[i].flyTimer++;
    this->stars[i].x += this->stars[i].speed;
    this->stars[i].speed -= FX32_CONST(0.1875);

    if (this->stars[0].flyTimer < STAR_LEAVE_FRAMES_LONG)
        return;

    {
        this->stars[i].step++;
        this->stars[i].radius = FX32_CONST(56);
        this->stars[i].heading = DEG(180);
        this->stars[i].phase = 0;
        this->stars[i].loops = 0;
        this->stars[i].delay = sStarStep3ReturnOrder[i] << 6;

        if (this->CountUnlockedCharacters() == STAFF_THREE_UNLOCKED) {
            if (i == STAR_SLOT_THIRD)
                this->stars[i].delay = STAR_RETURN_DELAY_STEP;
        }
    }

    this->stars[i].x = FX32_CONST(272);
    this->stars[i].y = 0;
    this->stars[i].angSpeed = STAR_RETURN_ORBIT_SPEED;
    this->stars[i].speed = FX32_CONST(5.5);
    this->stars[i].targetX = FX32_CONST(128);
    this->stars[i].targetY = FX32_CONST(40);
}

void StaffRoll::StarStep2FlyInAndOrbit(int i) {
    int idx, dx, dy;
    unsigned short ang;
    unsigned short target;
    unsigned short v;

    v = this->stars[i].delay;
    if (v != 0) {
        this->stars[i].delay = v - 1;
        return;
    }

    if (this->stars[i].phase == 0) {
        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].speed;
            this->stars[i].x += FX_MUL(tv, spd);
        }

        idx = this->stars[i].heading >> 4;
        {
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].speed;
            this->stars[i].y += FX_MUL(tv, spd);
        }

        if (this->stars[i].speed >= FX32_CONST(2))
            this->stars[i].speed -= STAR_APPROACH_DECEL;

        dx = (this->stars[i].targetX - this->stars[i].x) >> 12;
        dy = (this->stars[i].targetY - this->stars[i].y) >> 12;

        if (dx >= -STAR_ARRIVE_DIST && dx <= STAR_ARRIVE_DIST && dy >= -STAR_ARRIVE_DIST && dy <= STAR_ARRIVE_DIST) {
            this->stars[i].phase++;
            this->stars[i].orbitTravel = 0;
            this->stars[i].heading = DEG(270);
            return;
        }

        {
            int raw = cstd::atan2(dy, dx);
            ang = this->stars[i].heading;
            target = raw;
        }
        if (target > ang) {
            unsigned short nv;
            this->stars[i].heading += DEG(1.40625);
            nv = this->stars[i].heading;
            if (target <= nv)
                this->stars[i].heading = target;
            return;
        }
        if (ang > target) {
            unsigned short nv2;
            this->stars[i].heading -= DEG(1.40625);
            nv2 = this->stars[i].heading;
            if (nv2 <= target)
                this->stars[i].heading = target;
            return;
        }
        return;
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2 + 1];
        int spd = this->stars[i].radius;
        this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
    }

    idx = this->stars[i].heading >> 4;
    {
        short tv = FX_SinCosTable_[idx * 2];
        int spd = this->stars[i].radius;
        this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
    }

    this->stars[i].heading += this->stars[i].angSpeed;
    this->stars[i].orbitTravel += this->stars[i].angSpeed;

    if (i != this->CountUnlockedCharacters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbitTravel < STAR_FULL_TURN)
        return;

    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = sStarStep2ArrivalHeadings[j];
                this->stars[j].orbitTravel = 0;
            }
        }
    }
}

void StaffRoll::StarStep1OrbitAndLeave(int i) {
    if (this->stars[i].phase == 0) {
        int idx;
        {
            idx = this->stars[i].heading >> 4;
            short tv = FX_SinCosTable_[idx * 2 + 1];
            int spd = this->stars[i].radius;
            this->stars[i].x = FX_MUL(tv, spd) + FX32_CONST(128.0);
        }
        {
            idx = this->stars[i].heading >> 4;
            short tv = FX_SinCosTable_[idx * 2];
            int spd = this->stars[i].radius;
            this->stars[i].y = FX_MUL(tv, spd) + FX32_CONST(96.0);
        }

        this->stars[i].heading += this->stars[i].angSpeed;
        this->stars[i].orbitTravel += this->stars[i].angSpeed;

        if (this->stars[0].phase != 0) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_FAST;
        } else if (this->stars[i].angSpeed < STAR_ORBIT_SPEED_MAX) {
            this->stars[i].angSpeed += STAR_ORBIT_ACCEL_SLOW;
            if (this->stars[i].angSpeed > STAR_ORBIT_SPEED_MAX)
                this->stars[i].angSpeed = STAR_ORBIT_SPEED_MAX;
        }

        if ((unsigned int)this->stars[i].orbitTravel < (unsigned int)sStarStep1OrbitArcs[i])
            return;
        if (this->holdOrbit != 0)
            return;

        this->stars[i].phase += 1;
        this->stars[i].flyTimer = 0;

        if (i == 1 || i == STAR_SLOT_FOURTH) {
            this->stars[i].speed = FX32_CONST(2);
        } else {
            this->stars[i].speed = -FX32_CONST(2);
        }
        return;
    }

    this->stars[i].flyTimer += 1;
    this->stars[i].x += this->stars[i].speed;
    if (i == 1 || i == STAR_SLOT_FOURTH) {
        this->stars[i].speed += FX32_CONST(0.1875);
    } else {
        this->stars[i].speed -= FX32_CONST(0.1875);
    }

    if (this->stars[0].flyTimer < STAR_LEAVE_FRAMES_SHORT)
        return;

    {
        this->stars[i].step += 1;
        this->stars[i].loops = 0;
        this->stars[i].phase = 0;
        this->stars[i].radius = FX32_CONST(56);
        this->stars[i].heading = 0;
        this->stars[i].delay = (unsigned short)(sStarStep1ReturnOrder[i] << 6);
        this->stars[i].x = -FX32_CONST(16);
        this->stars[i].y = 0;
        this->stars[i].angSpeed = STAR_RETURN_ORBIT_SPEED;
        this->stars[i].speed = FX32_CONST(5.5);
        this->stars[i].targetX = FX32_CONST(128);
        this->stars[i].targetY = FX32_CONST(40);
    }
}

void StaffRoll::RearmStarOrbit(int i) {
    if (this->stars[i].frame != STAR_FRAME_HOLD)
        return;
    this->stars[i].step++;
    this->stars[i].radius = FX32_CONST(56);
    this->stars[i].heading = sStarOrbitStartHeadings[i];
    this->stars[i].phase = 0;
    this->stars[i].loops = 0;
    this->stars[i].orbitTravel = 0;
    this->stars[i].angSpeed = STAR_ORBIT_SPEED_MAX;
    this->stars[i].kiraDefParam = KIRA_DEF_PARAM_MAX;
    this->stars[i].kiraSysParam = KIRA_SYS_PARAM_FLIGHT;
}

void StaffRoll::UpdateStarOrbit(int idx) {
    unsigned char sel = this->stars[idx].step;
    (this->*sStarOrbitSteps[sel])(idx);
}

void StaffRoll::DimStarSparkle(int i) {
    StaffRoll::Star *e = this->stars + i;
    e->kiraDefParam = KIRA_DEF_PARAM_DIM;
    e->kiraSysParam = KIRA_SYS_PARAM_DIM;
}

void StaffRoll::MoveStarToTarget(int i) {
    int ax;
    int by;
    int tx;
    int ty;

    if (this->stars[i].delay != 0) {
        this->stars[i].delay = this->stars[i].delay - 1;
        return;
    }

    this->stars[i].kiraDefParam = KIRA_DEF_PARAM_MAX;
    this->stars[i].kiraSysParam = KIRA_SYS_PARAM_FLIGHT;

    this->stars[i].x = this->stars[i].x + this->stars[i].speed;
    this->stars[i].y = this->stars[i].y + this->stars[i].speedY;

    tx = sStarFlyInTargets[i * 2];
    ty = sStarFlyInTargets[i * 2 + 1];
    ax = this->stars[i].x >> 12;
    by = this->stars[i].y >> 12;

    if (this->stars[i].speed > 0) {
        if (ax > tx)
            this->stars[i].x = tx << 12;
    } else {
        if (ax < tx)
            this->stars[i].x = tx << 12;
    }

    if (this->stars[i].speedY > 0) {
        if (by > ty)
            this->stars[i].y = ty << 12;
    } else {
        if (by < ty)
            this->stars[i].y = ty << 12;
    }

    ax = this->stars[i].x >> 12;
    by = this->stars[i].y >> 12;

    if (ax == tx && by == ty)
    {
        this->stars[i].step = this->stars[i].step + 1;
    }
}

void StaffRoll::StartStarFlyIn(int idx) {
    StaffRoll::Star *arr = this->stars;
    if (arr[idx].frame != 0)
        return;
    if (arr[idx].frameTimer != 0)
        return;
    arr[idx].sparkling = 1;
    arr[idx].visible = 1;
    arr[idx].step++;
    arr[idx].speed = sStarFlyInVelocities[idx * 2];
    arr[idx].speedY = sStarFlyInVelocities[idx * 2 + 1];
    if (idx == 0)
        arr[idx].delay = STAR_FLYIN_FIRST_DELAY;
    else
        arr[idx].delay = STAR_FLYIN_DELAY;
}

void StaffRoll::UpdateStarFlyIn(int idx) {
    unsigned char sel = this->stars[idx].step;
    (this->*sStarFlyInSteps[sel])(idx);
}

void StaffRoll::EaseStarSparkle(int i) {
    if (i != 0) return;
    this->stars[i].kiraTimer++;
    if (this->stars[i].kiraDefParam != KIRA_DEF_PARAM_MAX) {
        unsigned short v = this->stars[i].kiraTimer;
        if (v == KIRA_PERIOD_FRAMES / 2 || v == KIRA_PERIOD_FRAMES) {
            this->stars[i].kiraDefParam += KIRA_PARAM_STEP;
            if (this->stars[i].kiraDefParam >= KIRA_DEF_PARAM_MAX)
                this->stars[i].kiraDefParam = KIRA_DEF_PARAM_MAX;
        }
    }
    if (this->stars[i].kiraSysParam != KIRA_SYS_PARAM_MAX) {
        if (this->stars[i].kiraPeriods >= KIRA_SYS_FIRST_PERIOD) {
            if ((this->stars[i].kiraTimer & KIRA_SYS_STEP_MASK) == KIRA_SYS_STEP_MASK) {
                this->stars[i].kiraSysParam += KIRA_PARAM_STEP;
                if (this->stars[i].kiraSysParam >= KIRA_SYS_PARAM_MAX)
                    this->stars[i].kiraSysParam = KIRA_SYS_PARAM_MAX;
            }
        }
    }
    if (this->stars[i].kiraTimer < KIRA_PERIOD_FRAMES)
        return;
    this->stars[i].kiraTimer = 0;
    this->stars[i].kiraPeriods++;
}

void StaffRoll::UpdateStars() {
    int i;
    this->kiraStar++;
    this->kiraStar &= STAFF_NUM_STARS - 1;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        if (this->stars[i].active == 0)
            continue;
        (this->*sStarStates[this->stars[i].state])(i);
        this->UpdateStarFrame(i);
        if (this->stars[i].sparkling == 0)
            continue;
        if (i != this->kiraStar)
            continue;
        this->SpawnSparkle((s16)(this->stars[i].x >> 12), (s16)(this->stars[i].y >> 12),
                           this->stars[i].kiraDefParam, this->stars[i].kiraSysParam);
    }
}

void StaffRoll::DeactivateStars() {
    Star *star = stars;
    int i;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        star->active = 0;
        star->visible = 0;
        star->holdFrame = 0;
        star++;
    }
}

int StaffRoll::CountUnlockedCharacters() {
    unsigned char count = 0;
    int i;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        if (SaveData::IsCharacterUnlocked(i))
            count = count + 1;
    }
    return count;
}

void StaffRoll::Reset() {
    unusedWordA = 0;
    unusedWordB = 0;
    kiraStar = 0;
    holdOrbit = 0;
    this->DeactivateStars();
    this->StopWindow();
    this->ClearDolls();
    this->StopCredit();
    this->HideTheEnd();
    this->StopBurst();
}

void StaffRoll::EndStaffRoll() {
    gSubScreenLayers &= ~(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    gSubScreenLayers |= GX_PLANEMASK_BG3;
    AdvanceDollFrames();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    this->window[0].active = 0;
    ShowTheEnd();
}

void StaffRoll::EmptyStarCue11() {}

void StaffRoll::EmptyStarCue10() {}

void StaffRoll::EmptyStarCue9() {}

void StaffRoll::EmptyStarCue8() {}

void StaffRoll::SetHoldOrbit() {
    this->holdOrbit = 1;
}

void StaffRoll::OrbitActiveStars() {
    StaffRoll::Star *e = this->stars;
    int i;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        if (e->active != 0) {
            e->state = STAR_STATE_ORBIT;
            e->step = 0;
            e->holdFrame = 0;
        }
        e++;
    }
}

void StaffRoll::HoldStarFrames() {
    int i;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        if (this->stars[i].active)
            this->stars[i].holdFrame = 1;
    }
}

void StaffRoll::CenterStar3() {
    if (this->stars[3].active == 0)
        return;
    this->stars[3].x = FX32_CONST(128);
    this->stars[3].y = FX32_CONST(96);
    this->stars[3].delay = 0;
    this->stars[3].state = 1;
    this->stars[3].kiraDefParam = KIRA_DEF_PARAM_DIM;
    this->stars[3].kiraSysParam = KIRA_SYS_PARAM_DIM;
}

void StaffRoll::CenterStar2() {
    if (!this->stars[2].active)
        return;
    this->stars[2].x = FX32_CONST(128);
    this->stars[2].y = FX32_CONST(96);
    this->stars[2].delay = 0;
    this->stars[2].state = 1;
    this->stars[2].kiraDefParam = KIRA_DEF_PARAM_DIM;
    this->stars[2].kiraSysParam = KIRA_SYS_PARAM_DIM;
}

void StaffRoll::CenterStar1() {
    if (this->stars[1].active == 0)
        return;
    this->stars[1].x = FX32_CONST(128);
    this->stars[1].y = FX32_CONST(96);
    this->stars[1].delay = 0;
    this->stars[1].state = 1;
    this->stars[1].kiraDefParam = KIRA_DEF_PARAM_DIM;
    this->stars[1].kiraSysParam = KIRA_SYS_PARAM_DIM;
}

void StaffRoll::CenterStar0() {
    StaffRoll::Star *c = this->stars;
    int i;
    if (c->active == 0)
        return;
    c->x = FX32_CONST(128);
    c->y = FX32_CONST(96);
    c->delay = 0;
    c->state = 1;
    c->kiraDefParam = KIRA_DEF_PARAM_DIM;
    c->kiraSysParam = KIRA_SYS_PARAM_DIM;
    for (i = 0; i < STAFF_NUM_STARS; i++) {
        c->frame = 0;
        c->frameTimer = 0;
        c++;
    }
}

void StaffRoll::ActivateStars() {
    int n = this->CountUnlockedCharacters();
    int i;
    for (i = 0; i < n; i++) {
        this->stars[i].active = 1;
        this->stars[i].visible = 0;
        this->stars[i].heading = 0;
        this->stars[i].pad_38 = 0;
        this->stars[i].x = FX32_CONST(128);
        this->stars[i].y = FX32_CONST(96);
        this->stars[i].delay = i << 6;
        this->stars[i].frameTimer = 0;
        this->stars[i].kiraTimer = 0;
        this->stars[i].kiraPeriods = 0;
        this->stars[i].kiraDefParam = KIRA_PARAM_START;
        this->stars[i].kiraSysParam = KIRA_PARAM_START;
        this->stars[i].pad_38 = 0;
        this->stars[i].state = 0;
        this->stars[i].step = 0;
        this->stars[i].sparkling = 0;
    }
    this->StartBurst();
}

extern StaffRollCue sStarCues[];
void StaffRoll::SetCue(int idx) {
    (this->*sStarCues[idx])();
}

void StaffRoll::WidenWindowPlaceDolls4() {
    this->StartWidenWindow();
    this->PlaceDolls(4);
}

void StaffRoll::SetupWindowPlaceDolls4() {
    this->SetupWindow();
    this->PlaceDolls(4);
}

void StaffRoll::SetupWindowPlaceDolls3() {
    this->SetupWindow();
    this->PlaceDolls(3);
}

void StaffRoll::SetupWindowPlaceDolls2() {
    this->SetupWindow();
    this->PlaceDolls(2);
}

void StaffRoll::SetupWindowPlaceDolls1() {
    this->SetupWindow();
    this->PlaceDolls(1);
}

void StaffRoll::SetupWindowPlaceDolls0() {
    this->SetupWindow();
    this->PlaceDolls(0);
}

void StaffRoll::SetupWindowCue3() {
    this->SetupWindow();
}

void StaffRoll::SetupWindowCue2() {
    this->SetupWindow();
}

void StaffRoll::OpenWindowCue() {
    this->StartOpenWindow();
}

void StaffRoll::LoadFontCue() {
    LoadFont(0);
}

void StaffRoll::ApplyCue(int idx) {
    (this->*sWindowCues[idx])();
    this->StartCredit(idx);
}

void StaffRoll::FreeStarChars() {
    void *p = starChars;
    if (p == 0)
        return;
    ::operator delete(p);
    starChars = 0;
}

void StaffRoll::Draw() {
    DrawSparkles();
    DrawStars();
    DrawDolls();
    DrawTheEnd();
}

int StaffRoll::Update() {
    UpdateStars();
    UpdateWindow();
    UpdateCredit();
    return UpdateBurst();
}

void StaffRoll::Init() {
    void *f;
    void *r5;

    SetSubBg0Offset(0, 0);
    SetSubBg1Offset(0, 0);
    SetSubBg2Offset(0, 0);
    SetSubBg3Offset(0, 0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    gSubScreenLayers &= ~GX_PLANEMASK_ALL;

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_END_EUR_NCG_BIN);
    DecompressLZ16(f, G2_GetOBJCharPtr());
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_END_EUR_NCL_BIN);
    GX_LoadOBJPltt(f, 0, PALETTE_BYTES);
    Deallocate(f);

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                         GX_BG_CHARBASE_0x00000);
    G2S_SetBG0Priority(0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x7000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCG_BIN);
    DecompressLZ16(f, (void *)G2S_GetBG1CharPtr());
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCL_BIN);
    GX_LoadBGPltt(f, 0, 2); ;
    GXS_LoadBGPltt(f, 0, PALETTE_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_DARK1_NSC_BIN);
    GXS_LoadBG1Scr(f, 0, SCREEN_DATA_BYTES);
    Deallocate(f);

    G2S_SetBG3Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x6000,
                          GX_BG_CHARBASE_0x10000);

    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_S_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_I_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_G_NCG_BIN);
    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_F_NCG_BIN);
    } else {
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCG_BIN);
    }

    DecompressLZ16(r5, (void *)G2S_GetBG3CharPtr());
    Deallocate(r5);

    r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCL_BIN);
    DC_FlushRange(r5, PALETTE_BYTES);
    GX_SetBankForSubBGExtPltt(GX_VRAM_SUB_BGEXTPLTT_0123_H);
    GXS_BeginLoadBGExtPltt();
    GXS_LoadBGExtPltt(r5, STAFF_BG_EXTPLTT_SLOT2, PALETTE_BYTES);
    GXS_LoadBGExtPltt(r5, STAFF_BG_EXTPLTT_SLOT3, PALETTE_BYTES);
    GXS_EndLoadBGExtPltt();
    Deallocate(r5);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_BRIGHT_NSC_BIN);
    GXS_LoadBG3Scr(f, 0, SCREEN_DATA_BYTES);
    Deallocate(f);

    G2S_SetBG2Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x5000,
                          GX_BG_CHARBASE_0x10000);

    f = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_DARK2_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, SCREEN_DATA_BYTES);
    Deallocate(f);

    gSubScreenLayers |= GX_PLANEMASK_OBJ;

    {
        void *f6 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCG_BIN);
        r5 = LoadFile(ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCL_BIN);
        DecompressLZ16(f6, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(r5, 0, PALETTE_BYTES);
        Deallocate(f6);
        Deallocate(r5);
    }

    starChars = 0;
    if (starChars == 0) {
        starChars = (u8 *)::operator new[](STAR_CHARS_BYTES);
    }
    f = LoadFile(ASSET_D_2D_ED_STAR_NCG_BIN);
    DecompressLZ16(f, starChars);
    Deallocate(f);

    Reset();
}

int daDemo_c::FreeStaffRoll() {
    this->mStaffRoll->FreeStarChars();
    if (this->mStaffRoll != 0) {
        ::operator delete(this->mStaffRoll);
        this->mStaffRoll = 0;
    }
    return 1;
}

int daDemo_c::UpdateStaffRoll() {
    this->mStaffRoll->Update();
    this->mStaffRoll->Draw();
    return 1;
}

int daDemo_c::SetStaffRollCue(unsigned char *src) {
    this->mCue = *src;
    this->mStaffRoll->SetCue(this->mCue);
    return 1;
}

int daDemo_c::ApplyStaffRollCue() {
    this->mStaffRoll->ApplyCue(this->mCue);
    return 1;
}

int daDemo_c::CreateStaffRoll(unsigned char *src) {
    StaffRoll *p;
    this->mCue = *src;
    p = new StaffRoll;
    this->mStaffRoll = p;
    if (this->mStaffRoll == 0)
        return 0;
    this->mStaffRoll->Init();
    return ApplyStaffRollCue();
}

void daDemo_c::anmModel_c::UpdateAnim(const AnimEntry *table) {
    Advance();
    if (!Finished())
        return;
    s8 next = table[mAnimEntry].next;
    if (next < 0)
        return;
    SetAnimEntry(table, next);
}

void daDemo_c::anmModel_c::SetAnimEntry(const AnimEntry *table, unsigned char entry) {
    const AnimEntry *e;
    int flags;
    mAnimEntry = entry;
    e = &table[mAnimEntry];
    flags = (e->loop == 0) ? ANIM_PLAY_ONCE : 0;
    ((dExtAnmModel_c *)this)->SetAnim((BCA_File *)(mAnimFiles[e->anim]->filePtr), flags, FX32_ONE, 0);
    {
        dExtAnmTexPat_c *ts = mTexSeq;
        s8 idx;
        if (ts == 0) return;
        idx = e->texSeq;
        if (idx < 0) return;
        ts->SetFile(*(BTP_File *)mTexSeqFiles[idx]->filePtr, flags, FX32_ONE, 0);
    }
}

void daDemo_c::anmModel_c::UpdateTexSeq() {
    if (mTexSeq == 0)
        return;
    mTexSeq->Update(data);
}

void daDemo_c::anmModel_c::AdvanceTexSeq() {
    if (mTexSeq != 0)
        mTexSeq->Advance();
}

int daDemo_c::anmModel_c::LoadFiles(SharedFilePtr *mdl, int nAnims, SharedFilePtr **anims,
                                    int snapToFloor, unsigned char texByte, SharedFilePtr **texs,
                                    int tsData) {
    int i;
    mModelFile = mdl;
    if (SetFile(dExtSimpleModel_c::LoadFile(*mModelFile), 1, tsData) == 0)
        return 0;
    mNumAnimFiles = (u8)nAnims;
    mAnimFiles = anims;
    for (i = 0; i < mNumAnimFiles; i++) {
        dExtFrameCtrl_c::LoadFile(*mAnimFiles[i]);
    }
    SetAnim((BCA_File *)(mAnimFiles[0]->filePtr), ANIM_LOOP, FX32_ONE, 0);
    if (texByte) {
        mTexSeq = new dExtAnmTexPat_c;
        if (mTexSeq == 0)
            return 0;
        mNumTexSeqFiles = texByte;
        mTexSeqFiles = texs;
        for (i = 0; i < mNumTexSeqFiles; i++) {
            void *bmd = mModelFile->filePtr;
            BTP_File *btp = dExtAnmTexPat_c::LoadFile(*mTexSeqFiles[i]);
            dExtAnmTexPat_c::Prepare(*(BMD_File *)bmd, *btp);
        }
        mTexSeq->SetFile(*(BTP_File *)mTexSeqFiles[0]->filePtr, ANIM_LOOP, FX32_ONE, 0);
    }
    mSnapToFloor = (u8)snapToFloor;
    return 1;
}

daDemo_c::anmModel_c::~anmModel_c()
{
    SharedFilePtr *file;
    int i;

    file = mModelFile;
    if (file != 0)
        file->Release();
    for (i = 0; i < mNumAnimFiles; i++) {
        file = mAnimFiles[i];
        if (file != 0)
            file->Release();
    }
    if (mTexSeq != 0) {
        for (i = 0; i < mNumTexSeqFiles; i++) {
            file = mTexSeqFiles[i];
            if (file != 0)
                file->Release();
        }
        delete mTexSeq;
    }
}

int daDemo_c::simpleModel_c::LoadModel(SharedFilePtr *fp, int n) {
    mFile = fp;
    BMD_File *f = dExtSimpleModel_c::LoadFile(*mFile);
    return ((dExtModel_c *)this)->SetFile(f, 1, n) != 0;
}

#pragma defer_codegen on
daDemo_c::simpleModel_c::~simpleModel_c()
{
    SharedFilePtr *file = mFile;
    if (file != 0) {
        file->Release();
    }
}
#pragma defer_codegen off

daDemo_c::param_c::param_c() {
    mScale[0].x = 0;
    mScale[0].y = 0;
    mScale[0].z = 0;
}

int daDemo_c::Despawn() {
    MarkForDestruction();
    return 1;
}

int daDemo_c::PlayBank1Sound(unsigned char *p) {
    unsigned int id = ReadUnalignedInt(p);
    Sound::Play(NCS_SEQARC_VOICE, id, mCamSpacePos);
    return 1;
}

int daDemo_c::PlayLongSound(unsigned char *p) {
    unsigned int id = ReadUnalignedInt(p);
    mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, id, mCamSpacePos, 0);
    return 1;
}

int daDemo_c::PlayBank3Sound(unsigned char *p) {
    unsigned int v = ReadUnalignedInt(p);
    PlayBank3SoundAtPosition(v, &mCamSpacePos);
    return 1;
}

int daDemo_c::FaceTargetAndMove(unsigned char *p) {
    Vector3 target;
    int y, z;
    z = ReadUnalignedShort(p + DEMO_REC_POS_Z) << 12;
    y = ReadUnalignedShort(p + DEMO_REC_POS_Y) << 12;
    target.x = ReadUnalignedShort(p) << 12;
    target.y = y;
    target.z = z;
    this->mAngle.y = Vec3_HorzAngle(&this->mPos, &target);
    this->mPrevAngle.y = this->mAngle.y;
    this->mHorzSpeed = ReadUnalignedShort(p + DEMO_REC_AFTER_POS);
    return 1;
}

s32 daDemo_c::SetPoseFromRecord(unsigned char *data) {
    s32 x, y, z;
    z = ReadUnalignedShort(data + DEMO_REC_POS_Z) << 12;
    y = ReadUnalignedShort(data + DEMO_REC_POS_Y) << 12;
    x = ReadUnalignedShort(data) << 12;
    this->mPos.x = x;
    this->mPos.y = y;
    this->mPos.z = z;
    this->mAngle.y = ReadUnalignedShort(data + DEMO_REC_AFTER_POS);
    this->mPrevAngle.y = this->mAngle.y;
    return 1;
}

int daDemo_c::SetOpacity(unsigned char *src) {
    this->mOpacity = src[0];
    return 1;
}

int daDemo_c::PlayAnimationEntry(unsigned char *src) {
    unsigned char v = *src;
    ((anmModel_c *)this->mAnmModel)->SetAnimEntry(gDemoAnimEntries, v);
    return 1;
}

extern "C" {
inline unsigned int inline_fn(unsigned int value) {
    return value;
}
}

int daDemo_c::FlyFromCamera(void *src, int first, int last) {
    u8 *flag = (u8 *)src;
    Vector3 v;
    if (first == gKuppaScriptFrame) {
        if ((*flag) != 0) {
            int r = (inline_fn(RandomIntInternal(&gActorRng.value)) >> 20) & RAND_FX12_MASK;
            int m = FX_MUL(r, FX32_CONST(10));
            this->mMagnitude = m + FX32_CONST(25);
        }
        VEC_Add(&this->mPos, &gCamera->pos, &this->mPos);
        if (first > 700) {
            this->mPos.y -= FX32_CONST(150);
        }
        if (first != sLastCameraFlightSoundFrame) {
            PlayBank3SoundAt(NCS_SE_SCT_BIRD_FLY, &this->mCamSpacePos);
            sLastCameraFlightSoundFrame = first;
        }
    }
    if (last == gKuppaScriptFrame) {
        this->mOpacity = 0;
        return 1;
    }
    this->mOpacity = DEMO_OPACITY_FULL;
    if ((*flag) == 0) {
        static __attribute__((aligned(8))) Vector3 sLookTarget(-FX32_CONST(554), FX32_CONST(3044), FX32_CONST(686));
        SteerTowardPoint(&sLookTarget, DEMO_STEER_SLOW);
    } else {
        MTX_MultVec43(&sCameraFlightViewTarget, &gInvViewMtx, &v);
        Vec3_LslInPlace(&v, DEMO_POS_SHIFT);
        SteerTowardPoint(&v, DEMO_STEER_FAST);
    }
    this->mPrevAngle.x = this->mAngle.x;
    this->mPrevAngle.y = this->mAngle.y;
    this->mPrevAngle.z = this->mAngle.z;
    return 1;
}

int daDemo_c::PlaceFromRecord(unsigned char *p) {
    int b;
    int c0;
    int d;
    int e;
    int a;
    int f;
    int rv;
    a = ReadUnalignedShort(p + DEMO_REC_POS_Z) << 12;
    b = ReadUnalignedShort(p + DEMO_REC_POS_Y) << 12;
    c0 = ReadUnalignedShort(p) << 12;
    this->mPos.x = c0;
    this->mPos.y = b;
    this->mPos.z = a;
    d = ReadUnalignedShort(p + DEMO_REC_ANGLE_Z);
    e = ReadUnalignedShort(p + DEMO_REC_ANGLE_Y);
    f = ReadUnalignedShort(p + DEMO_REC_ANGLE_X);
    this->mAngle.x = (short)f;
    this->mAngle.y = (short)e;
    this->mAngle.z = (short)d;
    this->mPrevAngle.x = this->mAngle.x;
    this->mPrevAngle.y = this->mAngle.y;
    this->mPrevAngle.z = this->mAngle.z;
    this->mMagnitude = p[DEMO_REC_MAGNITUDE] << 12;
    this->mScale.x = FX32_CONST(0.7);
    this->mScale.y = FX32_CONST(0.7);
    this->mScale.z = FX32_CONST(0.7);
    rv = mAnmModel->numFramesAndFlags;
    u32 rnd = RandomIntInternal(&gActorRng.value);
    mAnmModel->currFrame = ((unsigned short)(FX_MUL((int)((rnd >> 20) & RAND_FX12_MASK), rv) >> 12)) << 12;
    return 1;
}

void daDemo_c::SteerTowardPoint(struct Vector3 *v, int amt) {
    Matrix4x3 *m;
    ApproachAngle(&this->mAngle.x, Vec3_VertAngle((&this->mPos), v), amt, DEG(90), 0);
    ApproachAngle(&this->mAngle.y, Vec3_HorzAngle((&this->mPos), v), amt, DEG(90), 0);
    m = &this->mAnmModel->mat4x3;
    this->mSpeed.x = FX_MUL(this->mMagnitude, m->r.m[2][0]);
    this->mSpeed.y = FX_MUL(this->mMagnitude, m->r.m[2][1]);
    this->mSpeed.z = FX_MUL(this->mMagnitude, m->r.m[2][2]);
}

int daDemo_c::DisableRenderClip() {
    this->mFlags &= ~MFLAG_CLIP_RENDER;
    return 1;
}

int daDemo_c::UpdateDescent(int a, int arg) {
    if (arg == gKuppaScriptFrame) {
        mParticleID[0] = 0;
        mParticleID[1] = 0;
        mParticleID[2] = 0;
    }
    if (this->mPos.y >= FX32_CONST(1300)) {
        if (mRate < FX32_CONST(60)) {
            mRate += FX32_CONST(5);
        }
    } else {
        if (mRate > FX32_CONST(26)) {
            mRate -= FX32_CONST(2);
        }
    }
    {
        anmModel_c *obj = (anmModel_c *)this->mAnmModel;
        if (obj->mAnimEntry == 0 && (this->mGroundFlags & 1)) {
            obj->SetAnimEntry(gDemoAnimEntries, 1);
        }
    }
    this->mPos.y -= FX_MUL(mRate, FX32_CONST(0.0999));
    {
        struct Vector3 pos;
        int z = this->mPos.z;
        int x = this->mPos.x;
        int y = this->mPos.y + FX32_CONST(80);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mParticleID[0] =
            Particle::System::New(mParticleID[0], kPtclDemoDescendA, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[1] =
            Particle::System::New(mParticleID[1], kPtclDemoDescendB, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[2] =
            Particle::System::New(mParticleID[2], kPtclDemoDescendC, pos.x, pos.y, pos.z, 0, 0);
    }
    return 1;
}

int daDemo_c::UpdateFadeIn(int a, int arg) {
    if (arg == 0) {
        if (arg == gKuppaScriptFrame) {
            this->mMagnitude = FX32_CONST(16);
        }
        ApproachLinear(this->mMagnitude, FX32_CONST(31), FX32_CONST(0.243));
        this->mOpacity = this->mMagnitude >> 12;
    }
    {
        struct Vector3 pos;
        int z = this->mPos.z;
        int x = this->mPos.x;
        int y = this->mPos.y + FX32_CONST(80);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mParticleID[0] =
            Particle::System::New(mParticleID[0], kPtclDemoFadeInA, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[1] =
            Particle::System::New(mParticleID[1], kPtclDemoFadeInB, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[2] =
            Particle::System::New(mParticleID[2], kPtclDemoFadeInC, pos.x, pos.y, pos.z, 0, 0);
    }
    return 1;
}

int daDemo_c::UpdateSpin() {
    this->mScale.x = FX32_CONST(3);
    this->mScale.y = FX32_CONST(3);
    this->mScale.z = FX32_CONST(3);
    this->mAngle.y += DEG(5.625);
    this->mOpacity = DEMO_OPACITY_FULL;

    mParticleID[0] =
        Particle::System::New(mParticleID[0], kPtclDemoSpinA, mPos.x, mPos.y, mPos.z, 0, 0);
    mParticleID[1] =
        Particle::System::New(mParticleID[1], kPtclDemoSpinB, mPos.x, mPos.y, mPos.z, 0, 0);
    mParticleID[2] =
        Particle::System::New(mParticleID[2], kPtclDemoSpinC, mPos.x, mPos.y, mPos.z, 0, 0);
    return 1;
}

int daDemo_c::UpdateRiseOrSink(unsigned char *flag, int val) {
    if (*flag != 0) {
        if (val == gKuppaScriptFrame)
            Sound_PlayBank2_2D(NCS_SE_SYS_POWER_UP);
        ApproachLinear(this->mPos.y, FX32_CONST(250), FX32_CONST(10));
        this->mOpacity = DEMO_OPACITY_FULL;
    } else {
        if (val == gKuppaScriptFrame)
            Sound_PlayBank2_2D(NCS_SE_SYS_DOKAN_IN);
        if (ApproachLinear(this->mPos.y, FX32_CONST(50), FX32_CONST(5)) != 0)
            this->mOpacity = 0;
    }
    return 1;
}

int daDemo_c::UpdateViewSpaceMessage(unsigned char *in, int sel) {
    int a = in[0] << 12;
    int b = in[1] << 8;
    int t;
    if (a != 0 && sel == gKuppaScriptFrame) {
        Vector3 *p = ((simpleModel_c *)this->mModel)->mScale;
        p->x = -FX32_CONST(5.8125);
        p->y = FX32_CONST(1.5);
        p->z = -FX32_CONST(22);
        this->mAngle.x = 0;
        this->mAngle.y = -DEG(107.227);
        this->mAngle.z = 0;
        Message::OpenDemoMessage();
    }
    MTX_MultVec43(((simpleModel_c *)this->mModel)->mScale, &gInvViewMtx, (&this->mPos));
    Vec3_LslInPlace(&this->mPos, DEMO_POS_SHIFT);
    if (ApproachLinear(this->mMagnitude, a, b) != 0 && a == 0 && b != 0)
        Message::CloseDemoMessage();
    this->mOpacity = this->mMagnitude >> 12;
    {
        unsigned char r = *(&this->mOpacity);
        if (r != 0 || a != 0) {
            t = (r * FX32_CONST(0.625)) >> 12;
            if (t > DEMO_BLEND_LEVELS) t = DEMO_BLEND_LEVELS;
            G2_SetBlendAlpha(GX_PLANEMASK_BG3, GX_PLANEMASK_BG0, t, DEMO_BLEND_LEVELS - t);
        }
    }
    return 1;
}

int daDemo_c::UpdateViewSpaceSlide(unsigned char *src, int first) {
    int a = src[0];
    int b = src[1];
    int f1 = a << 0xc;
    int f2 = b << 8;
    const Vector3 *base;
    int scale;
    Vector3 delta, diff, scaled, sum;

    if (f1 != 0 && first == gKuppaScriptFrame) {
        this->mAngle.x = DEG(18.28);
        this->mAngle.y = -DEG(161.72);
        this->mAngle.z = DEG(66.094);
        this->mRate = 0;
    }

    static Vector3 sViewStart(FX32_CONST(2.5), -FX32_CONST(17.4375), -FX32_CONST(4.125));
    static Vector3 sViewEnd(FX32_CONST(3.1875), -FX32_CONST(17.4375), -FX32_CONST(5.875));
    static Vector3 sViewIdle(FX32_CONST(4.75), -FX32_CONST(15.125), -FX32_CONST(15.9375));

    if (f1 != 0) {
        base = &sViewStart;
        scale = FX32_CONST(1.0);
    } else {
        base = &sViewIdle;
        scale = 0;
    }

    ApproachAsymptotic(&this->mRate, scale, FX32_CONST(0.015625), FX32_CONST(0.0625));
    Vec3_Sub(&diff, &sViewEnd, base);
    delta.x = diff.x;
    delta.y = diff.y;
    delta.z = diff.z;
    Vec3_MulScalar(&scaled, &delta, this->mRate);
    Vec3_Add(&sum, base, &scaled);

    {
        Vector3 *dp = ((anmModel_c *)this->mAnmModel)->mScale;
        dp->x = sum.x;
        dp->y = sum.y;
        dp->z = sum.z;
    }
    MTX_MultVec43(((anmModel_c *)this->mAnmModel)->mScale, &gInvViewMtx, &this->mPos);
    Vec3_LslInPlace(&this->mPos, DEMO_POS_SHIFT);
    ApproachLinear(this->mMagnitude, f1, f2);
    this->mOpacity = this->mMagnitude >> 0xc;
    return 1;
}

int daDemo_c::FlyOutBehindPlayer(void *unused, int mode)
{
    dCamera_c *cam = gCamera;

    if (mode == gKuppaScriptFrame) {
        if (mode == 0) {
            gFrameStep = 3;
            return 1;
        }

        {
            Vector3 v;
            unsigned char idx;
            v.x = sFlyOutCameraOffset[0];
            v.y = sFlyOutCameraOffset[1];
            v.z = sFlyOutCameraOffset[2];

            idx = gLocalPlayerId;
            {
                short ang = ((dActor_c *)gPlayers[idx])->mAngle.y;

                Vec3_RotateYAndTranslate(&this->mPos, &cam->pos, (ang + DEG(180)), &v);
            }
        }

        this->mPrevAngle.x = DEG(22.5);
        this->mPrevAngle.y = -DEG(157.5);
        this->mAngle.y = this->mPrevAngle.y;
        this->mOpacity = DEMO_OPACITY_FULL;
    } else {
        short state = *&this->mPhase;
        if (state <= DEMO_FLYOUT_STAGE2_FRAME) {
            if (state > DEMO_FLYOUT_TURN_FRAME) {
                ApproachAsymptotic(&this->mMagnitude, -FX32_CONST(10), FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX);
                this->mPrevAngle.y += DEG(0.66);
                this->mPrevAngle.x += DEG(0.35);

                short h = Vec3_HorzAngle((&this->mPos), &cam->pos);
                ApproachLinear2(this->mAngle.y, h, DEG(2.812));
            }

            state = *&this->mPhase;
            if (state > DEMO_FLYOUT_STAGE2_FRAME - 1) {
                this->mPrevAngle.x = DEG(19.688);
            }
        } else {
            ApproachAsymptotic(&this->mMagnitude, FX32_CONST(60), FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX);

            short h = Vec3_HorzAngle((&this->mPos), &cam->pos);
            ApproachLinear2(this->mAngle.y, h, DEG(2.812));

            state = *&this->mPhase;
            if (state < DEMO_FLYOUT_TILT_END_FRAME) {
                UpdateAngle(this->mPrevAngle.y, DEG(33.75), DEMO_FLYOUT_TILT_DIV, DEG(90));
            }
            ApproachLinear(this->mPrevAngle.x, -DEG(67.5), DEG(0.615));
        }
    }

    {
        unsigned short a = this->mPrevAngle.x;
        int t = this->mMagnitude;
        short s0 = FX_SinCosTable_[((a >> 4) << 1) + 1];
        this->mHorzSpeed = FX_MUL(t, s0);
    }
    {
        unsigned short a = this->mPrevAngle.x;
        int t = this->mMagnitude;
        int s1 = -FX_SinCosTable_[(a >> 4) << 1];
        this->mSpeed.y = FX_MUL(t, s1);
    }

    this->mPhase++;

    return 1;
}

int daDemo_c::UpdateOrbit(void *unused, int mode) {
    if (mode == gKuppaScriptFrame) {
        this->mMagnitude = FX32_CONST(1400);
        *&this->mPhase = -DEG(22.5);
        *&this->mPhaseStep = DEG(11.25);
        this->mRate = -FX32_CONST(200);
        this->mPrevAngle.y = -DEG(180);
        this->mAngle.y = -DEG(90);
        this->mPrevAngle.x = DEG(11.25);
        this->mOpacity = DEMO_OPACITY_FULL;
    } else {
        Vector3 v;
        Vector3 w;
        int h;
        int t;

        this->mPrevAngle.y += DEG(2.812);
        ApproachAsymptotic(&this->mMagnitude, FX32_CONST(100), FX32_CONST(0.0298), ASYMPTOTIC_NO_MAX);

        this->mAngle.x = cstd::atan2(this->mPos.y - FX32_CONST(400.0), FX32_CONST(200));

        ApproachAngle(&this->mAngle.y, (short)(this->mPrevAngle.y + DEG(180)), DEMO_ORBIT_TURN_DIV, DEG(90), 0);

        sOrbitOffset[2] = this->mMagnitude;
        v.x = sOrbitCenter[0];
        v.y = sOrbitCenter[1];
        v.z = sOrbitCenter[2];
        w.x = sOrbitOffset[0];
        w.y = sOrbitOffset[1];
        w.z = sOrbitOffset[2];
        Vec3_RotateYAndTranslate(&this->mPos, &v, this->mPrevAngle.y, &w);

        h = (unsigned short)this->mPhase;
        t = FX_SinCosTable_[(h >> 4) * 2 + 1];
        this->mPos.y += FX_MUL(t, FX32_CONST(150));

        this->mPhase += this->mPhaseStep;
        ApproachAngle(&this->mPhaseStep, DEG(2.8125), DEMO_ORBIT_PHASE_DIV, DEG(90), 0);

        this->mPos.x += this->mRate;
        ApproachAsymptotic(&this->mRate, 0, FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX);
    }
    return 1;
}

int daDemo_c::MoveAlongSplines(unsigned char *p, u16 id) {
    Vector3 v0, v1;
    Vector3 src;
    fx32 dist;
    s16 vertAngle, heading;
    dCamera_c *cam;
    unsigned int tbl1, tbl2;
    int i;

    this->mOpacity = 0;
    if (id == gKuppaScriptFrame) {
        this->mMagnitude = 0;
        this->mPhase = 0;
    }

    tbl1 = ReadUnalignedInt(p);
    tbl2 = ReadUnalignedInt(p + DEMO_SPLINE_REC_SECOND);

    if (MovePointAlongSpline(&v1, &this->mPhase, &this->mMagnitude, (CutsceneSpline *)tbl1) != 0) {
        return 0;
    }
    if (MovePointAlongSpline(&v0, &this->mPhase, &this->mMagnitude, (CutsceneSpline *)tbl2) != 0) {
        return 0;
    }

    this->mOpacity = DEMO_OPACITY_FULL;
    cam = gCamera;

    VEC_Add(&v0, &cam->pos, &v0);
    dist = Vec3_Dist(&v0, &cam->pos);

    {
        s16 t1 = cam->mAngleX;
        vertAngle = Vec3_VertAngle(&v0, &cam->pos);
        vertAngle += t1;
    }
    {
        s16 t2 = cam->mAngleY;
        heading = Vec3_HorzAngle(&v0, &cam->pos);
        heading += t2;
    }

    src.x = 0;
    src.y = FX_MUL(dist, FX_SinCosTable_[(((u16)vertAngle) >> 4) * 2]);
    src.z = FX_MUL(dist, FX_SinCosTable_[(((u16)vertAngle) >> 4) * 2 + 1]);

    Vec3_RotateYAndTranslate(&this->mPos, &cam->pos, heading, &src);

    this->mAngle.x = cstd::atan2(v1.y, Vec3_HorzLen(&v1));
    this->mAngle.y = cstd::atan2(v1.x, v1.z);

    return 1;
}

void daDemo_c::RunCommand(unsigned char *command, int first, int last) {
    static PMF3 sCommandTable[DEMO_NUM_COMMANDS] = {
        (PMF3)&daDemo_c::MoveAlongSplines,
        (PMF3)&daDemo_c::UpdateOrbit,
        (PMF3)&daDemo_c::FlyOutBehindPlayer,
        (PMF3)&daDemo_c::UpdateViewSpaceSlide,
        (PMF3)&daDemo_c::UpdateViewSpaceMessage,
        (PMF3)&daDemo_c::UpdateRiseOrSink,
        (PMF3)&daDemo_c::UpdateSpin,
        (PMF3)&daDemo_c::UpdateFadeIn,
        (PMF3)&daDemo_c::UpdateDescent,
        (PMF3)&daDemo_c::DisableRenderClip,
        (PMF3)&daDemo_c::PlaceFromRecord,
        (PMF3)&daDemo_c::FlyFromCamera,
        (PMF3)&daDemo_c::PlayAnimationEntry,
        (PMF3)&daDemo_c::SetOpacity,
        (PMF3)&daDemo_c::SetPoseFromRecord,
        (PMF3)&daDemo_c::FaceTargetAndMove,
        (PMF3)&daDemo_c::PlayBank3Sound,
        (PMF3)&daDemo_c::PlayLongSound,
        (PMF3)&daDemo_c::PlayBank1Sound,
        (PMF3)&daDemo_c::Despawn,
        (PMF3)&daDemo_c::CreateStaffRoll,
        (PMF3)&daDemo_c::SetStaffRollCue,
        (PMF3)&daDemo_c::StartScroll,
        (PMF3)&daDemo_c::SetCue,
    };
    (this->*sCommandTable[command[DEMO_CMD_INDEX]])(command + DEMO_CMD_ARGS, first, last);
}

int daDemo_c::CleanupResources()
{
    int r1 = param1;
    if (r1 == DEMO_STAFF_ROLL)
        return FreeStaffRoll();
    if (r1 == DEMO_SCROLL)
        return FreeScroll();
    if (mModel)
        delete mModel;
    if (mAnmModel)
        delete mAnmModel;
    return 1;
}

void daDemo_c::OnPendingDestroy()
{
}

int daDemo_c::Render() {
    if (param1 == DEMO_CLOUDS) {
        struct {
            Matrix4x3 *p;
            Matrix4x3 *cur;
            Matrix4x3 *src;
        } s;
        s.src = &gInvViewMtx;
        s.p = &mModel->mat4x3;
        s.cur = s.p;
        *s.cur = *s.src;
        int *tbl = sDemoCloudViewPositions;
        int i = 0;
        do {
            s.p->t.x = tbl[0];
            s.p->t.y = tbl[1];
            s.p->t.z = tbl[2];
            mModel->Render(0);
            tbl += 3;
            i++;
        } while ((unsigned)i < DEMO_NUM_CLOUDS);
        return 1;
    }
    unsigned char op = mOpacity;
    if (op == 0)
        return 1;
    if (mModel != 0) {
        mModel->ApplyOpacity(op, 0);
        mModel->Render(&mScale);
    } else if (mAnmModel != 0) {
        ((anmModel_c *)mAnmModel)->UpdateTexSeq();
        mAnmModel->ApplyOpacity(mOpacity, 0);
        mAnmModel->Render(&mScale);
    }
    return 1;
}

int daDemo_c::Behavior()
{
    Vector3 v;
    Vector3 asr;

    u32 t;
    t = this->param1;
    if (t == DEMO_STAFF_ROLL) {
        return UpdateStaffRoll();
    }
    if (t == DEMO_SCROLL) {
        return UpdateScroll();
    }
    if ((t >= DEMO_BIRD_FIRST) && (t <= DEMO_BIRD_LAST)) {
        UpdatePosWithOnlySpeed(0);
    } else {
        UpdatePos(0);
    }
    {
        anmModel_c *g = (anmModel_c *)this->mAnmModel;
        if ((g != 0) && (g->mSnapToFloor != 0)) {
            {
                s32 xx = this->mPos.x;
                s32 yy = this->mPos.y;
                s32 zz = this->mPos.z;
                s32 probeY = yy + FX32_CONST(150);
                v.x = xx;
                v.y = probeY;
                v.z = zz;
            }
            dBgCh_Gnd ground;
            ground.SetObjAndPos(v, 0);
            if (ground.DetectClsn() != 0) {
                s32 h = ground.clsnY;
                if ((this->mPos.y) < h) {
                    this->mPos.y = h;
                    this->mGroundFlags |= 1;
                }
            }
        }
    }
    Vec3_Asr(&asr, &this->mPos, DEMO_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, asr.x, asr.y, asr.z);
    t = this->param1;
    if ((t >= DEMO_BIRD_FIRST) && (t <= DEMO_BIRD_LAST)) {
        Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                               this->mAngle.z);
    } else {
        Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                               this->mAngle.z);
    }
    if (this->mModel != 0) {
        this->mModel->mat4x3 = gScratchMtx;
    }
    if (this->mAnmModel != 0) {
        this->mAnmModel->mat4x3 = gScratchMtx;
        (((anmModel_c *)this->mAnmModel))->UpdateAnim(gDemoAnimEntries);
        (((anmModel_c *)this->mAnmModel))->AdvanceTexSeq();
    }
    return 1;
}

int daDemo_c::InitResources()
{
    int t;

    if (param1 == DEMO_LAKITU) {
        this->mAnmModel = new anmModel_c;
        if (this->mAnmModel == 0)
            return 0;
        if (((anmModel_c *)this->mAnmModel)
                ->LoadFiles(&gCJugemModelFile, 1, sDemoLakituAnimList, 1, 1, sDemoLakituTexSeqList,
                            -1) == 0)
            return 0;
    } else if (param1 == DEMO_PEACH) {
        this->mAnmModel = new anmModel_c;
        if (this->mAnmModel == 0)
            return 0;
        t = (gGameMode == GAME_MODE_CASTLE_FALL);
        if (t == 0) {
            if (((anmModel_c *)this->mAnmModel)
                    ->LoadFiles(&gDemoPeachHighModelFile, 1, sDemoPeachOpeningAnimList, 1, 1,
                                sDemoPeachOpeningTexSeqList, DEMO_PEACH_TEXSEQ_COUNT) == 0)
                return 0;
        } else {
            if (((anmModel_c *)this->mAnmModel)
                    ->LoadFiles(&gDemoPeachLowModelFile, DEMO_PEACH_ENDING_ANIMS, sDemoPeachEndingAnimList, 1, DEMO_PEACH_ENDING_ANIMS,
                                sDemoPeachEndingTexSeqList, DEMO_PEACH_TEXSEQ_COUNT) == 0)
                return 0;
        }
    } else if (param1 >= DEMO_PIPE_FIRST && param1 <= DEMO_PIPE_LAST) {
        this->mModel = new simpleModel_c;
        if (this->mModel == 0) return 0;
        if (((simpleModel_c *)this->mModel)->LoadModel(&gDemoPipeModelFile, -1) == 0)
            return 0;
    } else if (param1 == DEMO_LETTER) {
        this->mModel = new simpleModel_c;
        if (this->mModel == 0) return 0;
        if (((simpleModel_c *)this->mModel)->LoadModel(&gDemoPeachLetterModelFile, 0x19)  == 0)
            return 0;
    } else if (param1 == DEMO_POWER_STAR) {
        this->mModel = new simpleModel_c;
        if (this->mModel == 0) return 0;
        if (((simpleModel_c *)this->mModel)->LoadModel(&gPowerStarModelFile, -1) == 0)
            return 0;
    } else if (param1 == DEMO_CLOUDS) {
        this->mModel = new simpleModel_c;
        if (this->mModel == 0) return 0;
        if (((simpleModel_c *)this->mModel)->LoadModel(&gDemoCloudModelFile, 0x13)  == 0)
            return 0;
    } else if (param1 >= DEMO_BIRD_FIRST && param1 <= DEMO_BIRD_LAST) {
        this->mAnmModel = new anmModel_c;
        if (this->mAnmModel == 0)
            return 0;
        if (((anmModel_c *)this->mAnmModel)
                ->LoadFiles(&gBirdModelFile, 1, sDemoBirdAnimList, 0, 0, 0, -1) == 0)
            return 0;
    }
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    return 1;
}

daDemo_c *daDemo_c_classInit(void) {
    return new daDemo_c;
}

extern "C" {
OamAttr sStarSprite0[1] = {{0x20f0, 0x81f0, 0x0100, 0xffff}};
OamAttr sStarSprite3[1] = {{0x20f0, 0x81f0, 0x0118, 0xffff}};
OamAttr sSparkleSprite0[1] = {{0x00f8, 0x41f8, 0x701e, 0xffff}};
OamAttr sSparkleSprite1[1] = {{0x00f8, 0x41f8, 0x705e, 0xffff}};
}

struct OamAttr *sSparkleSprites[2] = {sSparkleSprite0, sSparkleSprite1};
extern "C" {
ModelFile gDemoPeachLetterModelFile(ASSET_PEACH_LETTER_US_BMD);
ModelFile gDemoPeachHighModelFile(ASSET_PEACH_HIGH_BMD);
ModelFile gDemoPeachLowModelFile(ASSET_PEACH_LOW_BMD);
AnimFile gDemoPeachOpeningWaitAnimationFile(ASSET_PEACH_OP_WAIT_BCA);
AnimFile gDemoPeachEndingEnterWaitAnimationFile(ASSET_PEACH_ED_ENTER_WAIT_BCA);
AnimFile gDemoPeachEndingLandingAnimationFile(ASSET_PEACH_ED_LANDING_BCA);
AnimFile gDemoPeachEndingWaitAnimationFile(ASSET_PEACH_ED_WAIT_BCA);
AnimFile gDemoPeachEndingLookAboutAnimationFile(ASSET_PEACH_ED_LOOK_ABOUT_BCA);
AnimFile gDemoPeachEndingNoticeMarioAnimationFile(ASSET_PEACH_ED_NOTICE_MARIO_BCA);
AnimFile gDemoPeachEndingNoticeYoshiAnimationFile(ASSET_PEACH_ED_NOTICE_YOSHI_BCA);
AnimFile gDemoPeachEndingLookupAnimationFile(ASSET_PEACH_ED_LOOKUP_BCA);
AnimFile gDemoPeachEndingLookupToWaitAnimationFile(ASSET_PEACH_ED_LOOKUP_TO_WAIT_BCA);
AnimFile gDemoPeachEndingStepUpAnimationFile(ASSET_PEACH_ED_STEP_UP_BCA);
AnimFile gDemoPeachEndingKissAnimationFile(ASSET_PEACH_ED_KISS_BCA);
AnimFile gDemoPeachEndingTurnAnimationFile(ASSET_PEACH_ED_TURN_BCA);
AnimFile gDemoPeachEndingWalkAnimationFile(ASSET_PEACH_ED_WALK_BCA);
AnimFile gDemoPeachEndingWaveAnimationFile(ASSET_PEACH_ED_WAVE_BCA);
TexSeqFile gDemoPeachEndingEnterWaitTextureSequenceFile(ASSET_PEACH_ED_ENTER_WAIT_BTP);
TexSeqFile gDemoPeachEndingKissTextureSequenceFile(ASSET_PEACH_ED_KISS_BTP);
TexSeqFile gDemoPeachEndingLandingTextureSequenceFile(ASSET_PEACH_ED_LANDING_BTP);
TexSeqFile gDemoPeachEndingLookupTextureSequenceFile(ASSET_PEACH_ED_LOOKUP_BTP);
TexSeqFile gDemoPeachEndingLookupToWaitTextureSequenceFile(ASSET_PEACH_ED_LOOKUP_TO_WAIT_BTP);
TexSeqFile gDemoPeachEndingLookAboutTextureSequenceFile(ASSET_PEACH_ED_LOOK_ABOUT_BTP);
TexSeqFile gDemoPeachEndingNoticeMarioTextureSequenceFile(ASSET_PEACH_ED_NOTICE_MARIO_BTP);
TexSeqFile gDemoPeachEndingNoticeYoshiTextureSequenceFile(ASSET_PEACH_ED_NOTICE_YOSHI_BTP);
TexSeqFile gDemoPeachEndingStepUpTextureSequenceFile(ASSET_PEACH_ED_STEP_UP_BTP);
TexSeqFile gDemoPeachEndingTurnTextureSequenceFile(ASSET_PEACH_ED_TURN_BTP);
TexSeqFile gDemoPeachEndingWaitTextureSequenceFile(ASSET_PEACH_ED_WAIT_BTP);
TexSeqFile gDemoPeachEndingWaveTextureSequenceFile(ASSET_PEACH_ED_WAVE_BTP);
TexSeqFile gDemoPeachOpeningWinkTextureSequenceFile(ASSET_PEACH_OP_WINK_BTP);
TexSeqFile gDemoPeachWaitTextureSequenceFile(ASSET_PEACH_WAIT_BTP);
TexSeqFile gDemoPeachWalkTextureSequenceFile(ASSET_PEACH_WALK_BTP);
ModelFile gDemoPipeModelFile(ASSET_OBJ_DOKAN_BMD);
ModelFile gDemoCloudModelFile(ASSET_OBJ_KUMO_BMD);

SharedFilePtr *sDemoPeachOpeningTexSeqList[1] = {&gDemoPeachOpeningWinkTextureSequenceFile};
SharedFilePtr *sDemoBirdAnimList[1] = {&gBirdFlyAnimationFile};
SharedFilePtr *sDemoLakituTexSeqList[1] = {&gCJugemWaitCTextureSequenceFile};
SharedFilePtr *sDemoLakituAnimList[1] = {&gCJugemWaitAnimationFile};
SharedFilePtr *sDemoPeachOpeningAnimList[1] = {&gDemoPeachOpeningWaitAnimationFile};
int sLastCameraFlightSoundFrame = -1;
OamAttr sStarSprite1[1] = {{0x20f0, 0x81f0, 0x0108, 0xffff}};
OamAttr sStarSprite2[1] = {{0x20f0, 0x81f0, 0x0110, 0xffff}};

StaffRollCue sWindowCues[22] = {&StaffRoll::LoadFontCue,
                                        &StaffRoll::OpenWindowCue,
                                        &StaffRoll::SetupWindowCue2,
                                        &StaffRoll::SetupWindowCue3,
                                        &StaffRoll::SetupWindowPlaceDolls0,
                                        &StaffRoll::SetupWindowPlaceDolls1,
                                        &StaffRoll::SetupWindowPlaceDolls1,
                                        &StaffRoll::SetupWindowPlaceDolls1,
                                        &StaffRoll::SetupWindowPlaceDolls1,
                                        &StaffRoll::SetupWindowPlaceDolls2,
                                        &StaffRoll::SetupWindowPlaceDolls2,
                                        &StaffRoll::SetupWindowPlaceDolls2,
                                        &StaffRoll::SetupWindowPlaceDolls2,
                                        &StaffRoll::SetupWindowPlaceDolls3,
                                        &StaffRoll::SetupWindowPlaceDolls3,
                                        &StaffRoll::SetupWindowPlaceDolls3,
                                        &StaffRoll::SetupWindowPlaceDolls3,
                                        &StaffRoll::SetupWindowPlaceDolls4,
                                        &StaffRoll::SetupWindowPlaceDolls4,
                                        &StaffRoll::SetupWindowPlaceDolls4,
                                        &StaffRoll::SetupWindowPlaceDolls4,
                                        &StaffRoll::WidenWindowPlaceDolls4};
StaffRollCue sStarCues[13] = {
    &StaffRoll::ActivateStars,       &StaffRoll::CenterStar0,
    &StaffRoll::CenterStar1,         &StaffRoll::CenterStar2,
    &StaffRoll::CenterStar3,         &StaffRoll::HoldStarFrames,
    &StaffRoll::OrbitActiveStars,    &StaffRoll::SetHoldOrbit,
    &StaffRoll::EmptyStarCue8, &StaffRoll::EmptyStarCue9,
    &StaffRoll::EmptyStarCue10, &StaffRoll::EmptyStarCue11,
    &StaffRoll::EndStaffRoll};
StaffRollStep sStarStates[4] = {&StaffRoll::EaseStarSparkle, &StaffRoll::UpdateStarFlyIn,
                                        &StaffRoll::UpdateStarOrbit, &StaffRoll::UpdateStarSwoop};
StaffRollStep sStarFlyInSteps[3] = {&StaffRoll::StartStarFlyIn, &StaffRoll::MoveStarToTarget,
                                        &StaffRoll::DimStarSparkle};
StaffRollStep sStarOrbitSteps[9] = {
    &StaffRoll::RearmStarOrbit,      &StaffRoll::StarStep1OrbitAndLeave,
    &StaffRoll::StarStep2FlyInAndOrbit, &StaffRoll::StarStep3OrbitAndLeave,
    &StaffRoll::StarStep4FlyInAndOrbit, &StaffRoll::StarStep5OrbitAndLeave,
    &StaffRoll::StarStep6FlyInAndOrbit, &StaffRoll::StarStep7OrbitAndLeave,
    &StaffRoll::StarStep8FlyInAndOrbit};
StaffRollStep sStarSwoopSteps[3] = {&StaffRoll::StartStarSwoop, &StaffRoll::FlyStarToTarget,
                                        &StaffRoll::OrbitStarAtSwoopEnd};
StaffRollStep sWindowSteps[3] = {&StaffRoll::ResetWindowStep, &StaffRoll::UpdateOpenWindow,
                                        &StaffRoll::UpdateWidenWindow};
StaffRollStep sOpenWindowSteps[4] = {&StaffRoll::BeginOpenWindow, &StaffRoll::GrowWindow,
                                        &StaffRoll::ShrinkWindowTop,
                                        &StaffRoll::ShrinkWindowTopUnused};
StaffRollStep sWidenWindowSteps[2] = {&StaffRoll::SetupWidenWindow, &StaffRoll::WidenWindow};
StaffRollStep sCreditSteps[6] = {
    &StaffRoll::WaitCreditStart, &StaffRoll::WaitCreditBeforeFadeOut, &StaffRoll::FadeOutCredit,
    &StaffRoll::FadeInCredit,    &StaffRoll::WaitCreditBeforeFinish,  &StaffRoll::FinishCredit};
}

const unsigned short sStarStep6ArrivalHeadings[4] = {0xc000, 0x4000, 0x8000, 0x0};
const unsigned short sStarStep8ArrivalHeadings[4] = {0xc000, 0x4000, 0x8000, 0x0};
const unsigned short sStarStep4ArrivalHeadings[4] = {0xc000, 0x4000, 0x8000, 0x0};
const unsigned short sStarStep2ArrivalHeadings[4] = {0xc000, 0x4000, 0x8000, 0x0};
const unsigned short sStarOrbitStartHeadings[4] = {0xc000, 0x4000, 0x8000, 0x0};
const int sStarStep3OrbitArcs[4] = {0x8000, 0x10000, 0xc000, 0x14000};
const int sStarStep3ReturnOrder[4] = {0, 2, 3, 1};
const int sStarStep5OrbitArcs[4] = {0xc000, 0xc000, 0x10000, 0x10000};
const int sStarStep5ReturnOrder[4] = {0, 2, 3, 1};
const int sStarStep7OrbitArcs[4] = {0x8000, 0x10000, 0x14000, 0xc000};
const int sStarStep7ReturnOrder[4] = {0, 2, 1, 3};
const int sStarBurstTimes[4] = {45, 30, 15, 0};
const int sStarStep1OrbitArcs[4] = {0xc000, 0xc000, 0x10000, 0x10000};
const int sStarStep1ReturnOrder[4] = {0, 2, 1, 3};
const int sStarFlyInVelocities[8] = {0x0, -0x1000, 0x0, 0x1000, -0x1000, 0x0, 0x1000, 0x0};
const int sStarFlyInTargets[8] = {128, 40, 128, 152, 72, 96, 184, 96};
const int sDollLayout2Characters[20] = {
    -19, 36, 1, 0, 19, 36, 1, 2, 0, 36, 1, 4, 0, 36, 1, 6, 0, 36, 1, 8,
};
const int sDollLayout3Characters[20] = {
    -21, 32, 2, 0, 10, 40, 1, 2, 22, 32, 2, 4, 22, 32, 2, 6, -6, 41, 1, 8,
};
const int sDollLayout4Characters[20] = {
    -12, 40, 1, 0, 11, 40, 1, 2, 23, 32, 2, 4, -24, 32, 2, 6, 0, 32, 2, 8,
};
const int sStarFrameTiles[32] = {
    0,  1,  2,  3,  4,  5,  6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5,  4,  3,  2,  1,  0,
};
VecFx32 sCameraFlightViewTarget = {-0x29dc00, 0x0, -0x650c00};
int sOrbitCenter[3] = {-0x468000, 0x230000, 0x1a08000};
int sFlyOutCameraOffset[3] = {-0x64000, 0x64000, -0x12c000};
const int *sDollLayoutByCharacterCount[3] = {
    sDollLayout2Characters,
    sDollLayout3Characters,
    sDollLayout4Characters,
};
OamAttr sTheEndSpritesFrenchSpanish[3] = {
    {0x00f0, 0x81df, 0x1019, 0x0000},
    {0x80f0, 0x81f8, 0x101d, 0x0000},
    {0x00f0, 0x8000, 0x1011, 0xffff},
};
OamAttr sTheEndSpritesGerman[4] = {
    {0x00f0, 0x81d1, 0x100d, 0x0000},
    {0x00f0, 0x81e5, 0x1011, 0x0000},
    {0x00f0, 0x81fa, 0x1015, 0x0000},
    {0x00f0, 0x800f, 0x100d, 0xffff},
};
OamAttr sTheEndSpritesItalian[4] = {
    {0x00f0, 0x81d5, 0x1019, 0x0000},
    {0x80f0, 0x81ee, 0x101d, 0x0000},
    {0x00f0, 0x81f6, 0x1011, 0x0000},
    {0x00f0, 0x800b, 0x100d, 0xffff},
};
OamAttr sTheEndSpritesEnglish[4] = {
    {0x40f8, 0x81cc, 0x0000, 0x0000},
    {0x40f8, 0x81ec, 0x0004, 0x0000},
    {0x40f8, 0x800c, 0x0008, 0x0000},
    {0x80f8, 0x002c, 0x000c, 0xffff},
};
OamAttr *sTheEndSpritesByLanguage[4] = {
    sTheEndSpritesEnglish,
    sTheEndSpritesGerman,
    sTheEndSpritesFrenchSpanish,
    sTheEndSpritesItalian,
};
OamAttr *sStarSprites[4] = {
    sStarSprite0,
    sStarSprite1,
    sStarSprite2,
    sStarSprite3,
};
