//cpp
/* The MG_3DESP minigame scene (scene 0x185): dScMg3DEsp_c and
 * the two helper classes it embeds, dMg3DEspModel_c and dMg3DEspAnimSet_c.
 *
 * deslop leftovers:
 * - The scene's cards, rows and slots are the header's Card, Row and Slot
 *   arrays, indexed by element.
 * - EspCardOamAttr stands in for a card sprite's part record; RenderCards walks
 *   the list until f6 is 0xffff.
 * - dMg3DEspModel_c's mUnusedPosX..mUnusedPosZ are set by its constructor
 *   (0x8c000, 0x8c000, 0) and read nowhere in this unit (unused).
 */

#pragma defer_codegen off

#include "common.h"
#include "nitro/hw/registers.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx_load.h"
#include "types.h"
#include "private/BTA_File.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g2_oam.h"
#include "OamAttr.h"
#include "SharedFilePtr.h"
#include "dScMg3DEsp_c.h"
#include "dMg3DEspModel_c.h"
#include "dMg3DEspAnimSet_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmMaterial_c.h"
#include "nitro/gx/g3x.h"
#include "Sound.h"
#include "PlayerInput.h"
#include "dExtSimpleModel_c.h"
#include "cstd.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "mg_banner_ids.h"
#include "dExtFrameCtrl_c.h"
#include "mg_limits.h"

#define ESP3D_NUM_ROWS       3
#define ESP3D_NUM_CARDS      5
#define ESP3D_IDLE_DELAY_RANGE 16 /* a slot's delay is random in this range... */
#define ESP3D_IDLE_DELAY_MIN 16   /* ...above this after it finishes... */
#define ESP3D_START_DELAY_MIN 8   /* ...or this when it starts */
#define ESP3D_PUSH_TIME_RANGE 32  /* a started slot's push time */
#define ESP3D_PUSH_TIME_MIN 16
#define ESP3D_MIN_LAYOUT_CARDS 2  /* sEsp3DCardLayoutByCount[0] lays out 2 cards */
#define ESP3D_LAYOUT_ENTRY_SHORTS 2 /* a layout entry is the card's x then y */
#define ESP3D_DIFFICULTY_2 2 /* indexes sEsp3DCardsPerDifficulty (0..3) */
#define ESP3D_DIFFICULTY_3 3
#define ESP3D_FADE_MAX       0x10 /* mFade runs 0..0x10, the full range of a blend coefficient */
#define ESP3D_FADE_TICKS     4
#define ESP3D_POLY_ID_A      0x1e
#define ESP3D_POLY_ID_B      0x1f
#define ESP3D_MAX_LEVEL      9998
#define ESP3D_START_CREDITS  3
#define ESP3D_ACCEL_BASE     0x10
#define ESP3D_CENTER_X       0x80 /* the picked card moves to the screen center */
#define ESP3D_CENTER_Y       0x30
#define ESP3D_CENTER_RADIUS  6

/* Screen layout, px. */
#define ESP3D_TALLY_X        0xe0
#define ESP3D_TALLY_Y        0x14
#define ESP3D_BANNER_X       0x80
#define ESP3D_LEVEL_BANNER_Y 0xa8
#define ESP3D_GAME_OVER_BANNER_Y 0xa0

/* Resource loading. */
#define ESP3D_BG2_CHAR_OFFSET 0x4000
#define ESP3D_BG_PLTT_OFFSET  0x1e0
#define ESP3D_BG_PLTT_BYTES   0x20
#define ESP3D_SCREEN_BYTES    0x800 /* one 32x32 BG screen */
#define ESP3D_OBJ_PLTT_BYTES  0x100
#define ESP3D_TOP_SCREEN_Y_OFFSET 0x20
#define ESP3D_TOP_SCREEN_Y_OFFSET_ALT 0x10
#define ESP3D_ANIM_PERIOD_FRAMES 30
#define ESP3D_FLOAT_SOUND_FRAME_A 0x10 /* animation frames on which the float sound plays while the model waits */
#define ESP3D_FLOAT_SOUND_FRAME_B 0x50
#define ESP3D_WAIT_SOUND_FRAME   0x39
#define ESP3D_INTRO_SPARK_FRAME  0x1e /* frame of the start animation at which the sparks begin (also their period) */
#define ESP3D_INTRO_BLINK_PERIOD 0xf
#define ESP3D_INTRO_BLINK_REPEATS 3
#define ESP3D_SLOT_TYPE_IDLE     3
#define ESP3D_SLOT_RAND          8
#define ESP3D_SLOT_LAST_FRAME    7
#define ESP3D_ROW_DECAYED        2    /* a row that has shrunk to its final size is drawn translucent */
#define ESP3D_ROUND_RESULT       2    /* mRoundState while the answer is shown */
#define ESP3D_RESULT_FRAMES      144
#define ESP3D_WRONG_EXTRA_FRAMES 64
#define ESP3D_REVEAL_FRAME       64   /* mTimer value at which the result sound and score update happen */
#define ESP3D_TOUCH_HALF_W       0xa  /* a tap within this box (px) around a card picks it */
#define ESP3D_TOUCH_HALF_H       0x18
#define ESP3D_PICK_FRAMES        32
#define ESP3D_CARD_PICKED        2    /* the card was touched and is moving to the center */
#define ESP3D_LEVEL_DIFF1        5
#define ESP3D_LEVEL_DIFF2        0xa
#define ESP3D_LEVEL_DIFF3        0xf
#define ESP3D_NO_FLASH           0xff
#define ESP3D_ESPER_ROUNDS       2
#define ESP3D_IDLE_FRAMES        180  /* frames without a touch before the cards clear */

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_ESP_CARD_BMD           0x01e7
#define ASSET_ESP_CARD_BTP           0x01e8
#define ASSET_ESP_CARD_OPEN_BCA      0x01e9
#define ASSET_ESP_CARD_OPEN_WAIT_BCA 0x01ea
#define ASSET_ESP_CARD_START_BCA     0x01eb
#define ASSET_ESP_CARD_WAIT_BCA      0x01ec
#define ASSET_ESP_HAMON_BCA          0x01ed
#define ASSET_ESP_HAMON_BMD          0x01ee
#define ASSET_ESP_IRIE_BMD           0x01ef
#define ASSET_IRIE_BACK_BMD          0x0202

/* Files loaded by id: the ov000 file table and the archives name them. */
#define ASSET_D_2D_MG_3D_ESP_NCG_BIN    0x0008
#define ASSET_D_2D_MG_3D_ESP_NCL_BIN    0x0009
#define ASSET_D_2D_MG_BG_3D_ESP_NCG_BIN 0x0012
#define ASSET_D_2D_MG_BG_3D_ESP_NCL_BIN 0x0013
#define ASSET_D_2D_MG_BG_3D_ESP_NSC_BIN 0x0014


/* Indices into s3DEspPhaseTable, named after the state each row runs. */
#define ESP_PHASE_DEAL    0
#define ESP_PHASE_FADE    1
#define ESP_PHASE_AWAIT   2
#define ESP_PHASE_RESOLVE 3

extern "C" void Mg_ShowBanner(int, int, int, int, int, short);
extern "C" void Mg_SetSharedState(s32);
extern "C" void FreeGfxSlotsById(int);
extern "C" void Mg_SetTopScreenYOffset(int);
extern "C" void Mg_RenderSubSpriteMtx(OamAttr *a, int, int, Matrix2x2 *m);
extern "C" int Mg_RenderSubSpriteScaled(void *, int, int, int, int, int, unsigned short);
extern "C" void Mg_SubmitScore(int);
void Mg_SetNextBanner(int);

struct BMD_File;
struct BTP_File;
struct ModelComponents;

/* The file handles: word 1 of a SharedFilePtr is its loaded file. */
extern ModelFileA gEspCardModelFile;

extern AnimFile gEspCardStartAnimFile;

extern TexSeqFile gEspCardTexSeqFile;

extern AnimFile gEspHamonAnimFile;

extern ModelFileA gIrieBackModelFile;

extern AnimFile gEspCardWaitAnimFile;

extern AnimFile gEspCardOpenWaitAnimFile;

extern AnimFile gEspCardOpenAnimFile;

extern ModelFileA gEspHamonModelFile;

extern ModelFileA gEspIrieModelFile;

int SetModelFileOf(SharedFilePtr *r0, dExtModel_c *r1, int r2);
extern "C" {
void Mg_SetNextBanner(int);
}

extern "C" void InitialiseVramGlobals(void);

extern "C" void Deallocate(void *);
extern "C" {
void *LoadFile(int handle);

void DecompressLZ16(void *src, void *dst);
}

extern BMA_File sEsp3DMaterialAnim;

extern "C" {
extern fx32 sEsp3DTextureAnimKeyScales[];
extern u16 sEsp3DTextureAnimKeyRotations[];
extern fx32 sEsp3DTextureAnimKeyTranslations[];
extern BTAMaterialRecord sEsp3DTextureAnimMaterialRecords[];
}
BTA_File sEsp3DTextureAnim = {120, 0, sEsp3DTextureAnimKeyScales, sEsp3DTextureAnimKeyRotations, sEsp3DTextureAnimKeyTranslations,
                              1,   0, sEsp3DTextureAnimMaterialRecords};

extern unsigned char gMainScreenLayers;

extern unsigned char gSubScreenLayers;

extern int sMgClearBannerX;

extern int sMgClearBannerY;

Matrix4x3 sEsp3DModelHomeMatrix = {0x1000, 0x0, 0x0,    0x0,     0x1000,  0x0,
                                 0x0,    0x0, 0x1000, 0x8c000, 0x8c000, 0x40000};

/* Both models' starting matrix. InitResources copies it through a stack
   temporary; copying it without the temporary removes 32 bytes. */
Matrix4x3 sEsp3DIdentityMtx = {0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0, 0x1000, 0x0, 0x0, 0x0};

/* ---- dScMg3DEsp_c: the destructor (key function) ---------------------- */

/* The body is empty: the members' destructors (reverse declaration order),
   the vtable stores, mParticle's destruction and the chain to
   ~dScMgBase_c are all compiler-generated; the deleting variant reaches
   dScMgBase_c's operator delete. */
dScMg3DEsp_c::~dScMg3DEsp_c() {}

/* ---- dMg3DEspAnimSet_c ------------------------------------------------- */

void dMg3DEspAnimSet_c::Render()
{
    int i;
    Matrix4x3_FromTranslation(&gScratchMtx, FX32_CONST(140), FX32_CONST(128), FX32_CONST(64));
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (mActive[i] != 0) {
            mModels[i].mat4x3 = gScratchMtx;
            mMaterialChangers[i].Update(mModels[i].data);
            mModels[i].Render(0);
        }
    }
}

void dMg3DEspAnimSet_c::Behavior() {
    int start = 0;
    int i;
    if (mRepeats != 0) {
        if (ApproachLinear2(mPhase, 0, 1)) {
            mPhase = mPeriod;
            start = 1;
            if (mRepeats > 0) {
                mRepeats -= 1;
            }
        }
    }
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (mActive[i] != 0) {
            mModels[i].Advance();
            mMaterialChangers[i].Advance();
            if (mModels[i].Finished()) {
                mActive[i] = 0;
            }
        } else if (start == 1) {
            mActive[i] = 1;
            mModels[i].currFrame = 0;
            start = 0;
            mMaterialChangers[i].currFrame = 0;
        }
    }
}

void dMg3DEspAnimSet_c::Reset()
{
    mRepeats = 0;
    mPeriod = ESP3D_ANIM_PERIOD_FRAMES;
    mPhase = 0;
}

void dMg3DEspAnimSet_c::SetRepeats(s16 v)
{
    mRepeats = v;
    mPhase = 0;
}

void dMg3DEspAnimSet_c::SetPeriod(s16 v)
{
    mPeriod = v;
}

void dMg3DEspAnimSet_c::SetSpeed(s32 v)
{
    mSpeed = v;
}

void dMg3DEspAnimSet_c::InitResources()
{
    BMD_File *bmd;
    BCA_File *bca;
    int i;
    mSpeed = FX32_CONST(0.5);
    bmd = dExtSimpleModel_c::LoadFile(gEspHamonModelFile);
    bca = dExtFrameCtrl_c::LoadFile(gEspHamonAnimFile);
    dExtAnmMaterial_c::Prepare(*bmd, sEsp3DMaterialAnim);
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        mModels[i].SetFile(bmd, 1, -1);
        mModels[i].SetAnim(bca, ANIM_PLAY_ONCE, mSpeed, 0);
        mMaterialChangers[i].SetFile(sEsp3DMaterialAnim, ANIM_PLAY_ONCE, mSpeed, 0);
        mModels[i].SetPolygonID((i + 1) & 0xff) /* polygon IDs 1..3 */;
        mActive[i] = 0;
    }
    mRepeats = 0;
    mPhase = 0;
}

dMg3DEspAnimSet_c::~dMg3DEspAnimSet_c()
{
    gEspHamonModelFile.Release();
    gEspHamonAnimFile.Release();
}

dMg3DEspAnimSet_c::dMg3DEspAnimSet_c() {}

/* ---- dMg3DEspModel_c --------------------------------------------------- */

void dMg3DEspModel_c::ResetTransform()
{
    mAnmModel.mat4x3 = sEsp3DModelHomeMatrix;
}

void dMg3DEspModel_c::Render()
{
    if (mState == &dMg3DEspModel_c::Idle)
        return;

    mAnmModel.data.SetMaterialAlpha(mPolygonID, 0);

    mTextureSequence.currFrame = (unsigned)((mTextureFrame) << 0x11) >> 4;
    mTextureSequence.Update(mAnmModel.data);

    ResetTransform();

    mAnmModel.Render(0);

    mAnimSet.Render();
}

void dMg3DEspModel_c::Behavior()
{
    if (mState == &dMg3DEspModel_c::Idle)
        return;

    (this->*mState)();

    mAnmModel.Advance();
    mAnimSet.Behavior();

    if (mShowSparks == 0) return;

    mParticleSys =
        Particle::System::New(mParticleSys, kPtclMg3DEspSparks, FX32_CONST(1164), FX32_CONST(320), FX32_CONST(512), 0, 0);
}

void dMg3DEspModel_c::Hit()
{
    if (mAnmModel.Finished() != 0 && mAnmModel.file == (BCA_File *)gEspCardOpenAnimFile.filePtr) {
        mAnmModel.SetAnim((BCA_File *)gEspCardOpenWaitAnimFile.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }
    if (mAnmModel.WillHitFrame(ESP3D_FLOAT_SOUND_FRAME_A) == 0 && mAnmModel.WillHitFrame(ESP3D_FLOAT_SOUND_FRAME_B) == 0)
        return;
    if (mMuted != 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGM_ESP_FLOAT);
}

void dMg3DEspModel_c::StartHit()
{
    mAnmModel.SetAnim((BCA_File *)gEspCardOpenAnimFile.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    if (mMuted == 0)
        Sound::PlayBank2_2D(NCS_SE_MGM_ESP_ROLL);
    mState = &dMg3DEspModel_c::Hit;
}

void dMg3DEspModel_c::Intro()
{
    if (mAnmModel.Finished()) {
        if (mMuted == 0)
            Sound::PlayBank2_2D(NCS_SE_MGM_ESP_FLOAT);
        StartWait();
        return;
    }
    if (mAnmModel.WillHitFrame(ESP3D_INTRO_SPARK_FRAME) == 0)
        return;
    mAnimSet.SetPeriod(ESP3D_INTRO_SPARK_FRAME);
    mAnimSet.SetSpeed(FX32_CONST(0.5));
    mAnimSet.SetRepeats(-1);
    mShowSparks = 1;
}

void dMg3DEspModel_c::StartIntro()
{
    mAnmModel.SetAnim((BCA_File *)gEspCardStartAnimFile.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mAnimSet.SetPeriod(ESP3D_INTRO_BLINK_PERIOD);
    mAnimSet.SetSpeed(FX32_CONST(1.0));
    mAnimSet.SetRepeats(ESP3D_INTRO_BLINK_REPEATS);
    if (mMuted == 0)
        Sound::PlayBank2_2D(NCS_SE_MGM_ESP_UP);
    mState = &dMg3DEspModel_c::Intro;
}

void dMg3DEspModel_c::Wait()
{
    if (mMuted)
        return;
    if (!mAnmModel.WillHitFrame(0)) {
        if (!mAnmModel.WillHitFrame(ESP3D_WAIT_SOUND_FRAME))
            return;
    }
    Sound::PlayBank2_2D(NCS_SE_MGM_ESP_FLOAT);
}

void dMg3DEspModel_c::StartWait()
{
    mAnmModel.SetAnim((BCA_File *)gEspCardWaitAnimFile.filePtr, ANIM_LOOP, FX32_CONST(0.5), 0);
    mState = &dMg3DEspModel_c::Wait;
}

void dMg3DEspModel_c::Idle()
{
}

void dMg3DEspModel_c::Reset()
{
    mAnimSet.Reset();
    mShowSparks = 0;
    mState = &dMg3DEspModel_c::Idle;
}

int dMg3DEspModel_c::InitResources()
{
    if (gEspCardModelFile.SetModelFileOf(&mAnmModel, 1) == 0)
        return 0;
    dExtAnmTexPat_c::LoadFile(gEspCardTexSeqFile);
    dExtFrameCtrl_c::LoadFile(gEspCardStartAnimFile);
    dExtFrameCtrl_c::LoadFile(gEspCardWaitAnimFile);
    dExtFrameCtrl_c::LoadFile(gEspCardOpenAnimFile);
    dExtFrameCtrl_c::LoadFile(gEspCardOpenWaitAnimFile);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gEspCardModelFile.filePtr,
                             *(BTP_File *)gEspCardTexSeqFile.filePtr);
    mTextureSequence.SetFile(*(BTP_File *)gEspCardTexSeqFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.SetAnim((BCA_File *)gEspCardStartAnimFile.filePtr, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    mAnimSet.InitResources();
    ResetTransform();
    Reset();
    mShowSparks = 0;
    return 1;
}

dMg3DEspModel_c::~dMg3DEspModel_c()
{
    gEspCardModelFile.Release();
    gEspCardStartAnimFile.Release();
    gEspCardWaitAnimFile.Release();
    gEspCardOpenAnimFile.Release();
    gEspCardOpenWaitAnimFile.Release();
    gEspCardTexSeqFile.Release();
}

dMg3DEspModel_c::dMg3DEspModel_c()
    : mUnusedPosX(0x8c000),
      mUnusedPosY(0x8c000),
      mUnusedPosZ(0),
      mMuted(0),
      mTextureFrame(0),
      mPolygonID(0x1f)
{
}

/* ---- the round: helpers and states ------------------------------------- */

/* The scene keeps its state machines in pointer-to-member tables the static
   init copies into data_ov006_02141fxx: the three round states for
   Behavior, four play phases for Play, five card states, three row states,
   two slot states, four slot type handlers and three flash modes. */
typedef void (dScMg3DEsp_c::*dScMg3DEsp_cState)();
typedef void (dScMg3DEsp_c::*dScMg3DEsp_cObjState)(int);
extern dScMg3DEsp_cState s3DEspRoundTable[];
extern dScMg3DEsp_cState s3DEspPhaseTable[];
extern dScMg3DEsp_cState s3DEspFlashTable[];
extern dScMg3DEsp_cObjState s3DEspSlotFallTable[];
extern dScMg3DEsp_cObjState s3DEspCardTable[];
extern dScMg3DEsp_cObjState s3DEspRowTable[];
extern dScMg3DEsp_cObjState s3DEspSlotRiseTable[];

void dScMg3DEsp_c::DrawBanner()
{
    if (mDone != 0)
        DrawScoreTally(ESP3D_TALLY_X, ESP3D_TALLY_Y, 1);
}

/* Early-out once mFlashStep is set; otherwise set the embedded model's
   mPolygonID to 0x1e and step mFlashStep. */
void dScMg3DEsp_c::FlashQuick() {
    if (mFlashStep)
        return;
    mEspModel.mPolygonID = ESP3D_POLY_ID_A;
    mFlashStep += 1;
}

void dScMg3DEsp_c::FlashSync() {
    if (mFlashStep == 0) {
        mEspModel.mPolygonID = ESP3D_POLY_ID_A;
        mFlashStep++;
        return;
    }
    if (mFlashStep != 1)
        return;
    if (mEspModel.mAnmModel.WillHitFrame(0))
        mFlashBeats++;
    if (mFlashBeats < 1)
        return;
    mFlashStep++;
    mEspModel.mPolygonID = ESP3D_POLY_ID_B;
}

void dScMg3DEsp_c::FlashOnce() {
    if (mFlashStep != 0)
        return;
    mFlashStep += 1;
    mEspModel.mPolygonID = ESP3D_POLY_ID_B;
}

void dScMg3DEsp_c::UpdateFlash() {
    unsigned char idx = mFlashMode;
    if (idx >= ESP3D_NUM_ROWS)
        return;
    (this->*s3DEspFlashTable[idx])();
}

OamAttr sEsp3DAnimSetSlotsSprite0[1] = {{0x00fc, 0x01fc, 0x010c, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite1[1] = {{0x00fb, 0x01fc, 0x00ec, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite2[1] = {{0x00fc, 0x01fc, 0x00cc, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite3[1] = {{0x00f8, 0x41f8, 0x008c, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite4[1] = {{0x00f8, 0x41f8, 0x0006, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite5[1] = {{0x00f8, 0x41f8, 0x0004, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite6[1] = {{0x00f8, 0x41f8, 0x0002, 0xffff}};
OamAttr sEsp3DAnimSetSlotsSprite7[1] = {{0x00f8, 0x41f8, 0x0000, 0xffff}};
OamAttr *sEsp3DAnimSetSlotsSprites[] = {
    sEsp3DAnimSetSlotsSprite0, sEsp3DAnimSetSlotsSprite1, sEsp3DAnimSetSlotsSprite2, sEsp3DAnimSetSlotsSprite3,
    sEsp3DAnimSetSlotsSprite4, sEsp3DAnimSetSlotsSprite5, sEsp3DAnimSetSlotsSprite6, sEsp3DAnimSetSlotsSprite7,
};

void dScMg3DEsp_c::RenderSlots() {
    int i;
    for (i = 0; i < SLOT_NUM; i++) {
        if (mSlots[i].mVisible) {
            int x = mSlots[i].mX >> 12;
            int y = mSlots[i].mY >> 12;
            OamAttr *sprite = sEsp3DAnimSetSlotsSprites[mSlots[i].mFrame];
            Mg_RenderSubSpriteMtx(sprite, x, y, 0);
        }
    }
}

void dScMg3DEsp_c::SlotDampen(int i) {
    mSlots[i].mX += mSlots[i].mVelX;
    mSlots[i].mY += mSlots[i].mVelY;
    if (mSlots[i].mVelX > 0) {
        mSlots[i].mVelX -= ((mSlots[i].mAccel * 16) + ESP3D_ACCEL_BASE);
        if ((short)mSlots[i].mVelX < 0) {
            mSlots[i].mVelX = 0;
        }
    } else if (mSlots[i].mVelX < 0) {
        mSlots[i].mVelX += ((mSlots[i].mAccel * 16) + ESP3D_ACCEL_BASE);
        if ((short)mSlots[i].mVelX > 0) {
            mSlots[i].mVelX = 0;
        }
    } else {
        mSlots[i].mType = 0;
    }
}

void dScMg3DEsp_c::SlotKick(int i)
{
    mSlots[i].mX += mSlots[i].mVelX;
    mSlots[i].mY += mSlots[i].mVelY;
    if (mSlots[i].mDelay != 0) {
        mSlots[i].mDelay -= 1;
        if ((s16)mSlots[i].mDelay < 0)
            mSlots[i].mDelay = 0;
        return;
    }
    mSlots[i].mVelX -= (mSlots[i].mAccel << 4) + ESP3D_ACCEL_BASE;
    if (mSlots[i].mPushTime != 0) {
        mSlots[i].mPushTime -= 1;
        if ((s16)mSlots[i].mPushTime < 0)
            mSlots[i].mPushTime = 0;
        return;
    }
    mSlots[i].mDelay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_IDLE_DELAY_MIN);
    mSlots[i].mType = ESP3D_SLOT_TYPE_IDLE;
}

void dScMg3DEsp_c::SlotRise(int i)
{
    mSlots[i].mX += mSlots[i].mVelX;
    mSlots[i].mY += mSlots[i].mVelY;

    if (mSlots[i].mDelay != 0) {
        mSlots[i].mDelay -= 1;
        {
            short s = mSlots[i].mDelay;
            if (s < 0)
            {
                s = 0;
                mSlots[i].mDelay = s;
            }
        }
        return;
    }

    {
        unsigned char b = mSlots[i].mAccel;
        mSlots[i].mVelX += (b << 4) + ESP3D_ACCEL_BASE;
    }

    if (mSlots[i].mPushTime != 0) {
        mSlots[i].mPushTime -= 1;
        {
            short s = mSlots[i].mPushTime;
            if (s < 0)
            {
                s = 0;
                mSlots[i].mPushTime = s;
            }
        }
        return;
    }

    mSlots[i].mDelay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_IDLE_DELAY_MIN);
    mSlots[i].mType = ESP3D_SLOT_TYPE_IDLE;
}

extern const unsigned char sEsp3DSlotTypes[4] = {1, 2, 0, 0};

void dScMg3DEsp_c::SlotSetup(int idx) {
    mSlots[idx].mVelX = 0;
    mSlots[idx].mAccel = MG_RAND(ESP3D_SLOT_RAND);
    mSlots[idx].mGravity = MG_RAND(ESP3D_SLOT_RAND);
    mSlots[idx].mVisible = 1;
    mSlots[idx].mDelay = (u8)(MG_RAND(ESP3D_IDLE_DELAY_RANGE) + ESP3D_START_DELAY_MIN);
    mSlots[idx].mPushTime = (u8)(MG_RAND(ESP3D_PUSH_TIME_RANGE) + ESP3D_PUSH_TIME_MIN);
    mSlots[idx].mType = sEsp3DSlotTypes[MG_RAND(2) /* the first two entries are the ones in use */];
}

void dScMg3DEsp_c::SlotFall(int idx)
{
    unsigned char b = mSlots[idx].mType;
    (this->*s3DEspSlotRiseTable[b])(idx);

    unsigned char c = mSlots[idx].mGravity;
    mSlots[idx].mVelY -= (c << 3) + FX32_CONST(0.00390625);
    int sh = mSlots[idx].mLife >> 3;
    if (sh >= ESP3D_SLOT_LAST_FRAME)
        sh = ESP3D_SLOT_LAST_FRAME;
    mSlots[idx].mFrame = ESP3D_SLOT_LAST_FRAME - sh; /* the sprite shrinks over the last 56 frames of life */
    if (mSlots[idx].mLife != 0) {
        mSlots[idx].mLife -= 1;
        if ((s16)mSlots[idx].mLife < 0)
            mSlots[idx].mLife = 0;
    } else {
        mSlots[idx].mState = 0;
    }
}

void dScMg3DEsp_c::SlotWait(int idx)
{
    if (mSlots[idx].mWait != 0) {
        mSlots[idx].mWait -= 1;
        if ((s16)mSlots[idx].mWait < 0)
            mSlots[idx].mWait = 0;
    } else {
        mSlots[idx].mLife = MG_RAND(32) + 64; /* life in frames */
        mSlots[idx].mState = 1;
        mSlots[idx].mType = 0;
        mSlots[idx].mVisible = 0;
        mSlots[idx].mX = MG_RAND(32) << 15; /* x: random column of 8 px, 20.12 */
        mSlots[idx].mY = ((MG_RAND(16) << 3) + 0x40) << 12; /* y: 64 + random row of 8 px, 20.12 */
        mSlots[idx].mVelY = -FX32_CONST(0.125);
        mSlots[idx].mFrame = 0;
    }
}

void dScMg3DEsp_c::UpdateSlots() {
    for (int i = 0; i < SLOT_NUM; i++) {
        if (mSlots[i].mActive) {
            u8 k = mSlots[i].mState;
            (this->*s3DEspSlotFallTable[k])(i);
        }
    }
}

void dScMg3DEsp_c::ResetSlots() {
    int i;
    for (i = 0; i < SLOT_NUM; i++) {
        mSlots[i].mActive = 0;
        mSlots[i].mVisible = 0;
    }

    for (i = 0; i < SLOT_NUM; i++) {
        mSlots[i].mActive = 1;
        mSlots[i].mState = 0;
        mSlots[i].mType = 0;
        mSlots[i].mLife = 0;
        mSlots[i].mWait = ((i & 0xf) << 3) << 2; /* slots start 32 frames apart, cycling every 16 */
    }
}

OamAttr sEsp3DAnimSetRowsSprite0[1] = {{0x00e0, 0xc1e0, 0x1040, 0xffff}};
OamAttr *sEsp3DAnimSetRowsSprites = sEsp3DAnimSetRowsSprite0;

void dScMg3DEsp_c::RenderRows()
{
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (mRows[i].mVisible != 0) {
            int x = mRows[i].mX >> 12;
            int y = mRows[i].mY >> 12;
            int priority = mRows[i].mPriority;
            int scale = mRows[i].mScale;
            GXOamAttr *oam = (GXOamAttr *)Mg_RenderSubSpriteScaled(sEsp3DAnimSetRowsSprites, x, y,
                                                                   -1, priority, scale, 0);
            if (mRows[i].mState == ESP3D_ROW_DECAYED) {
                G2_SetOBJMode(oam, GX_OAM_MODE_XLU, oam->cParam);
            }
        }
    }
}

void dScMg3DEsp_c::RowFade(int i)
{
    int x = mRows[i].mScale;
    x = x - (x >> 7);
    mRows[i].mScale = x;
    mFade += 1;
    {
        unsigned char ip = mFade;
        G2S_SetBlendAlpha(0, GX_WND_PLANEMASK_BG2, ESP3D_FADE_MAX - ip, ip);
    }
    if (mFade < ESP3D_FADE_MAX)
        return;
    mFade = 0;
    mRows[i].mVisible = 0;
    mRows[i].mActive = 0;
}

void dScMg3DEsp_c::RowDecay(int i)
{
    int x = mRows[i].mScale;
    x = x - (x >> 6);
    mRows[i].mScale = x;
    if (mRows[i].mScale <= FX32_CONST(0.5625)) {
        mRows[i].mState = ESP3D_ROW_DECAYED;
    }
}

void dScMg3DEsp_c::RowWait(int i)
{
    if (mRows[i].mTimer != 0) {
        mRows[i].mTimer -= 1;
        if ((s16)mRows[i].mTimer < 0)
            mRows[i].mTimer = 0;
        return;
    }

    mRows[i].mVisible = 1;
    mRows[i].mState = 1;
}

void dScMg3DEsp_c::UpdateRows()
{
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        if (mRows[i].mActive) {
            (this->*s3DEspRowTable[mRows[i].mState])(i);
        }
    }
}

extern const unsigned short sEsp3DRowStartTimers[4] = {0, 17, 34, 0};

void dScMg3DEsp_c::SpawnRows(int idx) {
    int i;
    for (i = 0; i < ESP3D_NUM_ROWS; i++) {
        mRows[i].mActive = 1;
        mRows[i].mX = mCards[idx].mX;
        mRows[i].mY = mCards[idx].mY;
        mRows[i].mVisible = 0;
        mRows[i].mState = 0;
        mRows[i].mTimer = sEsp3DRowStartTimers[i];
        mRows[i].mPriority = 0;
        mRows[i].mScale = FX32_CONST(1.25);
    }
}

struct EspCardOamAttr {
    u16 f0, f2, f4, f6;
};
EspCardOamAttr sEsp3DCardFace0Oam[] = {
    {0x00f0, 0x81f0, 0x2018, 0x0000},
    {0x00e8, 0x81f0, 0x2088, 0x0000},
    {0x4008, 0x81f0, 0x2108, 0xffff},
};
EspCardOamAttr sEsp3DCardFace1Oam[] = {
    {0x00f0, 0x81f0, 0x201c, 0x0000},
    {0x00e8, 0x81f0, 0x2088, 0x0000},
    {0x4008, 0x81f0, 0x2108, 0xffff},
};
EspCardOamAttr sEsp3DCardFace2Oam[] = {
    {0x00f0, 0x81f0, 0x2008, 0x0000},
    {0x00e8, 0x81f0, 0x2088, 0x0000},
    {0x4008, 0x81f0, 0x2108, 0xffff},
};
EspCardOamAttr sEsp3DCardFace3Oam[] = {
    {0x00f0, 0x81f0, 0x200c, 0x0000},
    {0x00e8, 0x81f0, 0x2088, 0x0000},
    {0x4008, 0x81f0, 0x2108, 0xffff},
};
EspCardOamAttr sEsp3DCardFace4Oam[] = {
    {0x00f0, 0x81f0, 0x2010, 0x0000},
    {0x00e8, 0x81f0, 0x2088, 0x0000},
    {0x4008, 0x81f0, 0x2108, 0xffff},
};
EspCardOamAttr *sEsp3DCardFaceSprites[] = {
    sEsp3DCardFace0Oam, sEsp3DCardFace1Oam, sEsp3DCardFace2Oam,
    sEsp3DCardFace3Oam, sEsp3DCardFace4Oam,
};

void dScMg3DEsp_c::RenderCards() {
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (mCards[i].mVisible != 0) {
            int x = mCards[i].mX >> 12;
            int y = mCards[i].mY >> 12;
            int priority = mCards[i].mPriority;
            EspCardOamAttr *r7 = sEsp3DCardFaceSprites[mCards[i].mFace];
            for (;;) {
                GXOamAttr *oam =
                    (GXOamAttr *)Mg_RenderSubSpriteScaled(r7, x, y, -1, priority, FX32_CONST(1.0), 0);
                if (mFade && !mCards[i].mState) {
                    G2_SetOBJMode(oam, GX_OAM_MODE_XLU, oam->cParam);
                }
                if (r7->f6 == 0xffff) /* terminator of the sprite list */
                    break;
                r7++;
            }
        }
    }
}

void dScMg3DEsp_c::CardSeek(int i) {
    u16 timer;
    s16 cosine;
    s16 sine;
    int speed2;
    int speed1;

    timer = mCards[i].mTimer;
    if (timer != 0) {
        mCards[i].mTimer = timer - 1;
        if ((s16)mCards[i].mTimer <= 0) {
            mCards[i].mTimer = 0;
        }
        return;
    }

    speed1 = mCards[i].mSpeed;
    cosine = FX_CosIdx(mCards[i].mAngle >> 4);
    mCards[i].mX += FX_MUL(cosine, speed1);

    sine = FX_SinIdx(mCards[i].mAngle >> 4);
    speed2 = mCards[i].mSpeed;
    mCards[i].mY += FX_MUL(sine, speed2);
    mCards[i].mSpeed += FX32_CONST(0.1875);

    {
        int dx = ESP3D_CENTER_X - (mCards[i].mX >> 0xc);
        int dz = ESP3D_CENTER_Y - (mCards[i].mY >> 0xc);
        if (dx < -ESP3D_CENTER_RADIUS)
            return;
        if (dx > ESP3D_CENTER_RADIUS)
            return;
        if (dz < -ESP3D_CENTER_RADIUS)
            return;
        if (dz > ESP3D_CENTER_RADIUS)
            return;
    }

    mCards[i].mX = FX32_CONST(128);
    mCards[i].mY = FX32_CONST(48);
    mCards[i].mActive = 0;

    if (mFlashMode == 0) {
        if (mTarget == mCards[i].mFace) {
            mCorrect = 1;
        } else {
            if (MG_RAND(2) == 0) { /* a wrong card is accepted half of the time */
                mCorrect = 0;
            } else {
                mTarget = mCards[i].mFace;
                mEspModel.mTextureFrame = mCards[i].mFace;
                mCorrect = 1;
            }
        }
    } else {
        if (mTarget == mCards[i].mFace) {
            mCorrect = 1;
        } else {
            mCorrect = 0;
        }
    }

    mRoundState = ESP3D_ROUND_RESULT;
    mPhase = ESP_PHASE_DEAL;
    mTimer = ESP3D_RESULT_FRAMES;
    if (mCorrect == 0) {
        mTimer += ESP3D_WRONG_EXTRA_FRAMES;
    }

    mEspModel.StartHit();
}

void dScMg3DEsp_c::CardTouch(int idx) {
    unsigned int i = gActivePlayerSlot;
    int ok = 0;
    int v, w;

    if (gTouchInfo[i].held != 0) {
        if (gTouchInfo[i].edge != 0) {
            ok = 1;
        }
    }
    if (ok == 0) return;

    v = gTouchInfo[gActivePlayerSlot].x - (mCards[idx].mX >> 12);
    w = gTouchInfo[gActivePlayerSlot].y - (mCards[idx].mY >> 12);

    if (v < -ESP3D_TOUCH_HALF_W) return;
    if (v > ESP3D_TOUCH_HALF_W) return;
    if (w < -ESP3D_TOUCH_HALF_H) return;
    if (w > ESP3D_TOUCH_HALF_H) return;

    mTouched += 1;
    mCards[idx].mTimer = ESP3D_PICK_FRAMES;
    mCards[idx].mSpeed = 0;
    mCards[idx].mState = ESP3D_CARD_PICKED;

    int dy = ESP3D_CENTER_Y - (mCards[idx].mY >> 12);
    int dx = ESP3D_CENTER_X - (mCards[idx].mX >> 12);
    mCards[idx].mAngle = cstd::atan2(dy, dx);

    SpawnRows(idx);
    Sound::PlayBank2_2D(NCS_SE_MGM_ESP_TOUCH);
}

void dScMg3DEsp_c::CardExit(int i) {
    unsigned char st = mFade;
    if (st == 1) {
        if (mCards[i].mPriority == 1)
            mCards[i].mPriority = 0;
    }
    if (mFade >= ESP3D_FADE_MAX) {
        mCards[i].mState = 1;
    }
}

void dScMg3DEsp_c::UpdateCards()
{
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (mCards[i].mActive) {
            (this->*s3DEspCardTable[mCards[i].mState])(i);
        }
    }
}

extern const unsigned char sEsp3DCardsPerDifficulty[4] = {2, 3, 4, 5};
/* Kept volatile (r63): the ROM reloads the layout pointer for mY after the
   mX store. Typed as a plain int table or as a `[const] unsigned short
   *[const]` pointer table, it is hoisted out of the deal loop (0x1b4 of 0x1bc). */
/* Kept (#821 r79): an inline CardLayout(n) at both reads or the mY read only, and an inline
   CardLayoutWord(n, k), are 0x1b4. */
extern int volatile sEsp3DCardLayoutByCount[];

void dScMg3DEsp_c::DealCards() {
    int a[ESP3D_NUM_CARDS];
    int b[ESP3D_NUM_CARDS];
    int n;
    int i;
    int k;
    int l;
    int m;
    int j;
    int v;
    int o;

    n = sEsp3DCardsPerDifficulty[mDifficulty];
    mTarget = MG_RAND(ESP3D_NUM_CARDS);
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        a[i] = 0;
        b[i] = 0;
    }
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        do {
            k = MG_RAND(ESP3D_NUM_CARDS);
        } while (b[k] != 0);
        b[k] = 1;
        a[i] = k & 0xff; // a[] holds bytes
    }
    m = MG_RAND(n);
    v = mTarget;
    for (j = 0; j < ESP3D_NUM_CARDS; j++) {
        if (v == a[j]) {
            a[j] = a[m];
            a[m] = v;
            break;
        }
    }
    l = 0;
    if (l < n) {
        o = 0;
        do {
            mCards[l].mX = ((unsigned short *)sEsp3DCardLayoutByCount[n - ESP3D_MIN_LAYOUT_CARDS])[o] << 12;
            mCards[l].mY = ((unsigned short *)sEsp3DCardLayoutByCount[n - ESP3D_MIN_LAYOUT_CARDS])[l * ESP3D_LAYOUT_ENTRY_SHORTS + 1] << 12;
            mCards[l].mActive = 1;
            mCards[l].mVisible = 1;
            mCards[l].mPriority = 1;
            mCards[l].mFace = (unsigned char)a[l];
            mCards[l].mState = 0;
            o += ESP3D_LAYOUT_ENTRY_SHORTS;
            l++;
        } while (l < n);
    }
    mEspModel.mTextureFrame = mTarget;
}

void dScMg3DEsp_c::ClearCards() {
    int i;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        mCards[i].mX = 0;
        mCards[i].mY = 0;
        mCards[i].mTimer = 0;
        mCards[i].mActive = 0;
        mCards[i].mVisible = 0;
        mCards[i].mFace = 0;
        mCards[i].mPriority = 0;
    }
}

void dScMg3DEsp_c::SetDifficulty()
{
    int v = mLevel;
    int mult = 2; /* flash modes to pick from */
    if (v >= ESP3D_LEVEL_DIFF3) {
        mDifficulty = ESP3D_DIFFICULTY_3;
    } else if (v >= ESP3D_LEVEL_DIFF2) {
        mDifficulty = ESP3D_DIFFICULTY_2;
    } else if (v >= ESP3D_LEVEL_DIFF1) {
        mDifficulty = 1;
    } else {
        mDifficulty = 0;
        mult = 3; /* difficulty 0 picks one more mode */
    }
    mFlashMode = MG_RAND(mult);
}

void dScMg3DEsp_c::Resolve()
{
    UpdateRows();
    UpdateCards();
}

void dScMg3DEsp_c::Await() {
    int i;
    UpdateCards();
    if (mTouched == 0)
        return;
    mPhase = ESP_PHASE_RESOLVE;
    for (i = 0; i < ESP3D_NUM_CARDS; i++) {
        if (mCards[i].mActive != 0) {
            if (mCards[i].mState != ESP3D_CARD_PICKED) {
                mCards[i].mActive = 0;
                mCards[i].mVisible = 0;
            }
        }
    }
}

void dScMg3DEsp_c::Fade()
{
    mFadeTick += 1;
    if (mFadeTick >= ESP3D_FADE_TICKS) {
        mFadeTick = 0;
        mFade += 1;
        G2S_SetBlendAlpha(0, GX_WND_PLANEMASK_BG2, mFade, ESP3D_FADE_MAX - mFade);
    }
    UpdateCards();
    if (mFade < ESP3D_FADE_MAX)
        return;
    mFade = 0;
    mFadeTick = 0;
    mPhase = ESP_PHASE_AWAIT;
    mTimer = 0;
}

void dScMg3DEsp_c::Deal() {
    if (mTimer != 0) {
        mTimer -= 1;
        if ((s16)mTimer < 0)
            mTimer = 0;
        return;
    }
    SetDifficulty();
    mEspModel.StartIntro();
    DealCards();
    mPhase = ESP_PHASE_FADE;
    FreeGfxSlotsById(MG_BANNER_NONE);
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
}

void dScMg3DEsp_c::ResetRound() {
    ClearCards();
    mTimer = 0;
    mFadeTick = 0;
    mFade = 0;
    mTouched = 0;
    mCorrect = 0;
    mFlashMode = ESP3D_NO_FLASH;
    mFlashStep = 0;
    mIdleTimer = 0;
    mFlashBeats = 0;
    mDone = 1;
}
extern const unsigned int sEsp3DResultSfx[5] = {402, 403, 404, 405, 406};

void dScMg3DEsp_c::Results() {
    UpdateRows();
    if (mTimer != 0) {
        mTimer--;
        if (mTimer == ESP3D_REVEAL_FRAME) {
            if (mCorrect != 0) {
                int idx = gMgScene != 0 ? gMgScene->mHudScore : 0;
                while (idx >= ESP3D_NUM_CARDS)
                    idx -= ESP3D_NUM_CARDS;
                if (gMgScene != 0) {
                    dScMgBase_c *g = gMgScene;
                    if (g->mHudScore < MG_COUNTER_MAX)
                        g->mHudScore++;
                    if (g->mHudScore > g->mBestHudScore)
                        g->mBestHudScore = g->mHudScore;
                }
                Sound::PlayBank2_2D(sEsp3DResultSfx[idx]);
            } else {
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            }
        }
        if ((s16)mTimer > 0)
            return;
        if (mCorrect != 0) {
            int rem, quot;
            int score = gMgScene != 0 ? gMgScene->mHudScore : 0;
            Mg_SubmitScore(score);
            rem = gMgScene != 0 ? gMgScene->mHudScore : 0;
            quot = 0;
            while (rem >= ESP3D_NUM_CARDS) {
                rem -= ESP3D_NUM_CARDS;
                quot++;
            }
            if (rem == 0 && quot != 0) {
                if (quot <= ESP3D_ESPER_ROUNDS) /* the first two clears are plain Esper, later ones Super */
                    Mg_SetNextBanner(MG_BANNER_ESPER);
                else
                    Mg_SetNextBanner(MG_BANNER_SUPER_ESPER);
                Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
            } else {
                mLevel++;
                if (mLevel > ESP3D_MAX_LEVEL)
                    mLevel = ESP3D_MAX_LEVEL;
                StartRound(-1);
            }
        } else {
            mIdleTimer = 0;
            mDone = 0;
            Mg_ShowBanner(MG_BANNER_GAME_OVER, ESP3D_BANNER_X, ESP3D_GAME_OVER_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            mEspModel.mMuted = 1;
        }
        mPromptEnabled = 0;
        mTimer = 0;
    } else {
        int b;
        u8 i;
        if (mCorrect != 0)
            return;
        b = 0;
        i = gActivePlayerSlot;
        if (gTouchInfo[i].held != 0) {
            if (gTouchInfo[i].edge != 0)
                b = 1;
        }
        if (b != 0)
            ClearCards();
        mIdleTimer++;
        if (mIdleTimer == ESP3D_IDLE_FRAMES)
            ClearCards();
        if (mIdleTimer >= ESP3D_IDLE_FRAMES + 1)
            mIdleTimer = ESP3D_IDLE_FRAMES + 1;
    }
}

void dScMg3DEsp_c::Play()
{
    (this->*s3DEspPhaseTable[mPhase])();
    UpdateFlash();
}

void dScMg3DEsp_c::Wait()
{
    if (mTimer != 0) {
        mTimer -= 1;
        if ((s16)mTimer < 0)
            mTimer = 0;
        return;
    }
    mRoundState = 1;
    mTimer = ESP3D_REVEAL_FRAME;
}

/* ---- dScMg3DEsp_c ------------------------------------------------------ */

/* Vtable slot 20, OnNewRecord: frees the banner graphic in slot 8 when the
   shared results state shows a new record. See dScMgBase_c.h. */
void dScMg3DEsp_c::OnNewRecord()
{
    FreeGfxSlotsById(MG_BANNER_GAME_OVER);
}

/* Vtable slot 18. The name is a placeholder borrowed from dActor_c by slot
   index; see dScMgBase_c.h. The signature repeats the base declaration, or
   mwcc appends a slot instead of overriding. */
void dScMg3DEsp_c::StartRound(int a)
{
    ResetRound();
    mRoundState = 0;
    if (a == MG_STATE_ROUND_CLEAR) {
        mLevel++;
        if (mLevel > ESP3D_MAX_LEVEL) mLevel = ESP3D_MAX_LEVEL;
    } else if (a == MG_STATE_GAME_OVER) {
        if (gMgScene != 0) gMgScene->mHudScore = 0;
        mLevel = 0;
        if (mLevel > 9998) mLevel = 9998; /* the ROM keeps this clamp; 16 bytes */
    }
    mEspModel.mMuted = 0;
    mEspModel.Reset();
    Mg_ShowBanner(MG_BANNER_LEVEL, ESP3D_BANNER_X, ESP3D_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

/* Vtable slot 3. Releases the files of the two models; InitResources loads
   mModel1 from the first handle and mModel2 from the second. */
s32 dScMg3DEsp_c::CleanupResources()
{
    gEspIrieModelFile.Release();
    gIrieBackModelFile.Release();
    return 1;
}

/* Vtable slot 9. Calls four helpers, resets the camera, then draws the
   first model, the dMg3DEspModel_c block and the second model. */
s32 dScMg3DEsp_c::Render()
{
    DrawBanner();
    RenderCards();
    RenderRows();
    RenderSlots();
    mCamera.mLookAt.x = 0;
    mCamera.mLookAt.y = FX32_CONST(208);
    mCamera.mLookAt.z = FX32_CONST(64);
    mCamera.mPos.x = -FX32_CONST(301);
    mCamera.mPos.y = FX32_CONST(224);
    mCamera.mPos.z = FX32_CONST(64);
    mCamera.mFovAngle = DEG(16.875);
    Camera_UpdateMatrices(&mCamera);
    /* dExtSimpleModel_c::data, at +8. Naming the member makes mwcc add the 8 in a separate instruction. */
    mTextureTransformer.Update(mModel1.data);
    mModel1.Render(0);
    mEspModel.Render();
    mModel2.Render(0);
    return 1;
}

/* Vtable slot 6. Runs the current state from the member-function table,
   indexed by mRoundState, then steps the slot table, the texture animation
   and the dMg3DEspModel_c block. */
s32 dScMg3DEsp_c::Behavior()
{
    (this->*s3DEspRoundTable[mRoundState])();
    UpdateSlots();
    mTextureTransformer.Advance();
    mEspModel.Behavior();
    return 1;
}

/* Vtable slot 0. Sets up the camera and both display engines, loads the two
   models, the texture animation and the dMg3DEspModel_c block, then calls
   StartRound(-1). */
s32 dScMg3DEsp_c::InitResources()
{
    Matrix4x3 identity;
    void *f;
    void *r5v;
    void *r4v;

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_OBJ;
    G3X_SetFog(false, 0, 2 /* fog shift */, 0x1000 /* fog offset */);
    InitialiseVramGlobals();

    /* main BG0CNT: priority 1 */
    G2_SetBG0Priority(1);
    Mg_SetTopScreenYOffset(ESP3D_TOP_SCREEN_Y_OFFSET_ALT);

    mCamera.mLookAt.x = 0;
    mCamera.mLookAt.y = FX32_CONST(208);
    mCamera.mLookAt.z = FX32_CONST(64);
    mCamera.mPos.x = -FX32_CONST(301);
    mCamera.mPos.y = FX32_CONST(224);
    mCamera.mPos.z = FX32_CONST(64);
    mCamera.mFovAngle = DEG(16.875);
    Camera_UpdateMatrices(&mCamera);

    if (gEspIrieModelFile.SetModelFileOf(&mModel1, 1) == 0)
        return 0;

    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gEspIrieModelFile.filePtr, sEsp3DTextureAnim);
    mTextureTransformer.SetFile(sEsp3DTextureAnim, ANIM_LOOP, FX32_ONE, 0);

    if (mEspModel.InitResources() == 0)
        return 0;

    if (gIrieBackModelFile.SetModelFileOf(&mModel2, 1) == 0)
        return 0;

    identity = sEsp3DIdentityMtx;
    mModel1.mat4x3 = sEsp3DIdentityMtx;
    mModel2.mat4x3 = identity;

    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    /* sub BG2CNT, then the sub BG2 scroll offsets */
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x10000);

    f = LoadFile(ASSET_D_2D_MG_BG_3D_ESP_NCG_BIN);
    DecompressLZ16(f, (void *)((unsigned)G2S_GetBG2CharPtr() + ESP3D_BG2_CHAR_OFFSET));
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_3D_ESP_NCL_BIN);
    GXS_LoadBGPltt(f, ESP3D_BG_PLTT_OFFSET, ESP3D_BG_PLTT_BYTES);
    Deallocate(f);

    f = LoadFile(ASSET_D_2D_MG_BG_3D_ESP_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, ESP3D_SCREEN_BYTES);
    Deallocate(f);

    r5v = LoadFile(ASSET_D_2D_MG_3D_ESP_NCG_BIN);
    r4v = LoadFile(ASSET_D_2D_MG_3D_ESP_NCL_BIN);
    DecompressLZ16(r5v, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(r4v, 0, ESP3D_OBJ_PLTT_BYTES);
    Deallocate(r5v);
    Deallocate(r4v);

    Mg_SetTopScreenYOffset(ESP3D_TOP_SCREEN_Y_OFFSET);

    StartRound(-1);

    mTimer = ESP3D_REVEAL_FRAME;

    mCredits = ESP3D_START_CREDITS;
    mCreditsShown = mCredits;
    mRoundState = 1;

    ResetSlots();

    mRunDuringFade = 1;

    Mg_ShowBanner(MG_BANNER_LEVEL, ESP3D_BANNER_X, ESP3D_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    sMgClearBannerX = ESP3D_BANNER_X;
    sMgClearBannerY = ~0x3f; /* -64: the clear banner starts above the screen */

    mHudScore = 0;

    return 1;
}

dScMg3DEsp_c *dScMg3DEsp_c_classInit(void) {
    return new dScMg3DEsp_c;
}

/* Static-init globals (was the handwritten __sinit_ov006_02130a08 shard).
 * Retail order: the four model handles, the five animation handles, the
 * texture sequence, then the seven state tables, which the initializer
 * fills from mwcc's {fn, 0} literal for each &dScMg3DEsp_c member. */
ModelFileA gEspIrieModelFile(ASSET_ESP_IRIE_BMD);
ModelFileA gIrieBackModelFile(ASSET_IRIE_BACK_BMD);
ModelFileA gEspCardModelFile(ASSET_ESP_CARD_BMD);
ModelFileA gEspHamonModelFile(ASSET_ESP_HAMON_BMD);
AnimFile gEspCardStartAnimFile(ASSET_ESP_CARD_START_BCA);
AnimFile gEspCardWaitAnimFile(ASSET_ESP_CARD_WAIT_BCA);
AnimFile gEspCardOpenAnimFile(ASSET_ESP_CARD_OPEN_BCA);
AnimFile gEspCardOpenWaitAnimFile(ASSET_ESP_CARD_OPEN_WAIT_BCA);
AnimFile gEspHamonAnimFile(ASSET_ESP_HAMON_BCA);
TexSeqFile gEspCardTexSeqFile(ASSET_ESP_CARD_BTP);

dScMg3DEsp_cState s3DEspRoundTable[3] = {
    &dScMg3DEsp_c::Wait,
    &dScMg3DEsp_c::Play,
    &dScMg3DEsp_c::Results,
};
dScMg3DEsp_cState s3DEspPhaseTable[4] = {
    &dScMg3DEsp_c::Deal,
    &dScMg3DEsp_c::Fade,
    &dScMg3DEsp_c::Await,
    &dScMg3DEsp_c::Resolve,
};
dScMg3DEsp_cObjState s3DEspCardTable[3] = {
    &dScMg3DEsp_c::CardExit,
    &dScMg3DEsp_c::CardTouch,
    &dScMg3DEsp_c::CardSeek,
};
dScMg3DEsp_cObjState s3DEspRowTable[3] = {
    &dScMg3DEsp_c::RowWait,
    &dScMg3DEsp_c::RowDecay,
    &dScMg3DEsp_c::RowFade,
};
dScMg3DEsp_cObjState s3DEspSlotFallTable[2] = {
    &dScMg3DEsp_c::SlotWait,
    &dScMg3DEsp_c::SlotFall,
};
dScMg3DEsp_cObjState s3DEspSlotRiseTable[4] = {
    &dScMg3DEsp_c::SlotSetup,
    &dScMg3DEsp_c::SlotRise,
    &dScMg3DEsp_c::SlotKick,
    &dScMg3DEsp_c::SlotDampen,
};
dScMg3DEsp_cState s3DEspFlashTable[3] = {
    &dScMg3DEsp_c::FlashOnce,
    &dScMg3DEsp_c::FlashSync,
    &dScMg3DEsp_c::FlashQuick,
};

/* Hanachan round state through sHanaUsedIds. The spin angle is the first halfword. */
unsigned short sHanaSpinAngle[0x26];
