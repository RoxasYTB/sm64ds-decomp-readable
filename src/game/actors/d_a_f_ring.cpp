//cpp
/* daFRing_c: Bowser's shockwave rings (FIRERING), ov060.
 */
/* Notes:
 * - gKpaShwaveModelFile / gKpaShwaveAnimationFile / gKpaShwaveTextureSequenceFile are the model, animation and
 *   texture-sequence handles. LoadFile takes the handle and SetAnim /
 *   Prepare read its filePtr.
 * - sFRingMatAnim / sFRingTexAnim are the BMA and BTA this TU's
 *   dExtAnmMaterial_c::Prepare and dExtAnmTexSRT_c::Prepare load. They sit
 *   in the level overlay; only ov048 has an animation record at both words.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daFRing_c_AssetId {
    ASSET_KPA_SHWAVE_BCA = 0x0383,
    ASSET_KPA_SHWAVE_BMD = 0x0384,
    ASSET_KPA_SHWAVE_BTP = 0x0385
};

#pragma defer_codegen off

#define FRING_REACH_PER_FRAME 0x22
#define FRING_LAST_FRAME 70 /* the shockwave stops hurting from this frame */
#define FRING_POLYGON_ID 0x13 /* SetFile: the model's polygon ID */
#define FRING_MATERIAL_FLAGS 0x4000

#include "decl_common.h"
#include "daFRing_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"

int sShockwaveBandScales[] = {0x787, 0x800, 0x0f0f, 0x1000};

extern AnimFile gKpaShwaveAnimationFile;
extern TexSeqFile gKpaShwaveTextureSequenceFile;
extern ModelFile gKpaShwaveModelFile;

extern BMA_File sFRingMatAnim;
extern BTA_File sFRingTexAnim;

daFRing_c::~daFRing_c() {}

s32 daFRing_c::CleanupResources() {
    gKpaShwaveModelFile.Release();
    gKpaShwaveAnimationFile.Release();
    gKpaShwaveTextureSequenceFile.Release();
    return 1;
}

s32 daFRing_c::Render() {
    mTextureSequence1.Update(mAnmModel1.data);
    mTextureSequence2.Update(mAnmModel2.data);
    mMaterialChanger1.Update(mAnmModel1.data);
    mMaterialChanger2.Update(mAnmModel2.data);
    mTextureTransformer1.Update(mAnmModel1.data);
    mTextureTransformer2.Update(mAnmModel2.data);
    mAnmModel1.Render(0);
    Vector3 scale;
    scale.x = FX32_CONST(0.5);
    scale.y = FX32_CONST(0.5);
    scale.z = FX32_CONST(0.5);
    mAnmModel2.Render(&scale);
    return 1;
}

s32 daFRing_c::Behavior() {
    mFrame++;
    daPly_c *player = ClosestPlayer();
    unsigned int frame = mFrame;
    int reach = frame * FRING_REACH_PER_FRAME;
    if (player != 0 && frame < FRING_LAST_FRAME && player->mIsAirborne == 0) {
        int dist = Vec3_HorzDist(&mPos, &player->mPos);
        int band0 = reach * sShockwaveBandScales[0];
        int band1 = reach * sShockwaveBandScales[1];
        int band2 = reach * sShockwaveBandScales[2];
        int band3 = reach * sShockwaveBandScales[3];
        if ((band0 < dist && dist < band1) || (band2 < dist && dist < band3))
            player->Shock(1);
    }
    mTextureSequence1.Advance();
    mTextureSequence2.Advance();
    mMaterialChanger1.Advance();
    mMaterialChanger2.Advance();
    mTextureTransformer1.Advance();
    mTextureTransformer2.Advance();
    static_cast<dExtFrameCtrl_c &>(mAnmModel1).Advance();
    static_cast<dExtFrameCtrl_c &>(mAnmModel2).Advance();
    Matrix4x3_FromTranslation(&mAnmModel1.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    Matrix4x3_FromTranslation(&mAnmModel2.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    if (static_cast<dExtFrameCtrl_c &>(mAnmModel1).Finished())
        MarkForDestruction();
    return 1;
}

s32 daFRing_c::InitResources() {
    mAnmModel1.SetFile(dExtSimpleModel_c::LoadFile(gKpaShwaveModelFile), 1, FRING_POLYGON_ID);
    mAnmModel2.SetFile((BMD_File *)gKpaShwaveModelFile.filePtr, 1, FRING_POLYGON_ID);

    dExtFrameCtrl_c::LoadFile(gKpaShwaveAnimationFile);
    dExtAnmTexPat_c::LoadFile(gKpaShwaveTextureSequenceFile);

    mAnmModel1.SetMaterialFlags(FRING_MATERIAL_FLAGS);
    mAnmModel2.SetMaterialFlags(FRING_MATERIAL_FLAGS);

    mAnmModel1.SetAnim((BCA_File *)gKpaShwaveAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel2.SetAnim((BCA_File *)gKpaShwaveAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    dExtAnmTexPat_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr,
                             *(BTP_File *)gKpaShwaveTextureSequenceFile.filePtr);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr,
                             *(BTP_File *)gKpaShwaveTextureSequenceFile.filePtr);
    mTextureSequence1.SetFile(*(BTP_File *)gKpaShwaveTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mTextureSequence2.SetFile(*(BTP_File *)gKpaShwaveTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    dExtAnmMaterial_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr, sFRingMatAnim);
    dExtAnmMaterial_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr, sFRingMatAnim);
    mMaterialChanger1.SetFile(sFRingMatAnim, ANIM_PLAY_ONCE, FX32_CONST(1.0), 0);
    mMaterialChanger2.SetFile(sFRingMatAnim, ANIM_PLAY_ONCE, FX32_CONST(1.0), 0);

    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr, sFRingTexAnim);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)gKpaShwaveModelFile.filePtr, sFRingTexAnim);
    mTextureTransformer1.SetFile(sFRingTexAnim, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mTextureTransformer2.SetFile(sFRingTexAnim, ANIM_PLAY_ONCE, FX32_ONE, 0);

    mFrame = 0;
    return 1;
}

/* Definition order is the retail initializer's construction order: the model
 * handle, then the animation handle, then the texture-sequence handle. */
ModelFile gKpaShwaveModelFile(ASSET_KPA_SHWAVE_BMD);
AnimFile gKpaShwaveAnimationFile(ASSET_KPA_SHWAVE_BCA);
TexSeqFile gKpaShwaveTextureSequenceFile(ASSET_KPA_SHWAVE_BTP);

/* Bound tail of this TU's .bss. One object; interior labels stay in symbols.txt. */
u8 sFRingBssTail[0xc];

/* return new builds the ring and its eight animators. */
daFRing_c *daFRing_c_classInit(void) {
    return new daFRing_c;
}
