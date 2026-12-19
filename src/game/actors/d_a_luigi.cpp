//cpp
/* daLuigi_c -- mirror-room Luigi (ov055, actor LUIGI).
 *
 * mwccarm emits one .text section per function in the reverse of source
 * order, so the members are written highest address first, starting with
 * the factory.
 *
 * What stays, and why (each alternative measured):
 * - InitResources: a local holding dExtSimpleModel_c::LoadFile's return, reused by
 *   Prepare, differs by 34 words (size stays 0x1ec).
 * - Behavior: or-ing the fade into gMirrorLuigiFadeDither differs by 1 word.
 *   The ROM adds.
 * - Render: *dst = *src in the bone loop differs by 8 words (size stays
 *   0x1b0). The u64 destination round trip stays.
 * - Render: inlining mBodyModels[GetBodyModelID(mBodyModelId, 1)] differs
 *   (size stays 0x1b0, 2 relocation destinations wrong). The ROM calls
 *   daPly_c::GetBodyModel.
 * - ExecuteMirror: direct mPos.x, mPos.z, mPos.y reads differ (size stays
 *   0x034). One pointer, x then z then y, stays.
 * - RequestAppearFade: Sound::Play2D(NCS_SEQARC_SCENE, NCS_SE_SCT_MARIO2LUIGI) differs (size stays 0x024,
 *   the relocation target is Sound_PlayBank3_2D). That wrapper is Play2D(NCS_SEQARC_SCENE, id).
 */
#include "daLuigi_c.h"
#include "sound_data.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "private/mtx43.h"
#include "nitro/fx/fx.h"
#include "SaveBlock.h"
#include "math/CalcLib.h"

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define LUIGI_POS_SHIFT 3

#define CurrentPlayer() gPlayers[gLocalPlayerId]

/* Material bits ClearMaterialFlags clears and SetMaterialFlags sets. The reflected
 * player render applies the same pair around its draw. */
#define kMatClear 0x80
#define kMatSet 0x40
#define kFxOne 0x1000
#define kFadeFull 0x1ffff
#define kFadeStep 0x400
#define kHideBit 0x20000
#define kReqReset 1
#define kReqFade 2
/* Bit 0x10 of FileSaveData::flags1 is unnamed. */
#define kSysHold 0x10
#define kShadowOpacity 15
#define kAppearSound 0x179
#define kMirrorSx (-0x1000)

/* Reflection state in this overlay. b68 is the request: bit 0 resets, bit 1
 * fades in. b6c is the fade, 0 (hidden) to kFadeFull. kHideBit of b64 skips
 * the draw. b70 is the one state record this file defines; the compiler
 * copies its two pointer-to-member descriptors into it at overlay load.
 * a90 is written full on reset and b60 is cleared; neither has a matched
 * reader. Player_RenderMirrorReflection reads b6c and b64. */
int gMirrorLuigiUnusedFade = kFadeFull;
extern int gMirrorLuigiUnusedWord;
extern int gMirrorLuigiFadeDither;
extern int gMirrorLuigiRequest;
extern int gMirrorLuigiFade;
extern daLuigiState sMirrorState;

/* Body model 0x8080, second model 0x807e, body anim 0x8029, texture
 * patterns 0x8022 (body) and 0x8025 (second model). */
extern ModelFile gLuigiModelFile;
extern ModelFile gLuigiHeadCapModelFile;
extern AnimFile gLWaitAnimationFile;
extern TexSeqFile gLTxBodytransTexSeqFile;
extern TexSeqFile gLTxHeadtransTexSeqFile;

extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
extern dCamera_c *gCamera;

/* local extern: arm9/ov002 C helpers with no shared header yet. */
extern "C" {
/* Sound::Play2D(NCS_SEQARC_SCENE, id). The ROM calls this wrapper, not Play2D. */
unsigned int Sound_PlayBank3_2D(unsigned int soundID);

/* Depth from mModelOffsetY, mPos.y, mSinkDepth and mGroundY; radius from that,
 * mIsBalloon, mIsMega and mScale.y. The definition takes char *. */

void MTX_Scale43_Veneer(Matrix4x3 *m, int sx, int sy, int sz);
void MTX_Concat33(const int *a, const int *b, int *dst);
}

daLuigi_c *daLuigi_c_classInit() {
    return new daLuigi_c();
}

int daLuigi_c::InitResources() {
    Vector3 t;

    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gLuigiModelFile), 1, -1);
    mAnmModel.ClearMaterialFlags(kMatClear);
    mAnmModel.SetMaterialFlags(kMatSet);

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gLuigiHeadCapModelFile), 1, -1);
    mModel.ClearMaterialFlags(kMatClear);
    mModel.SetMaterialFlags(kMatSet);

    dExtAnmTexPat_c::Prepare(*(BMD_File *)gLuigiModelFile.filePtr,
                             *(BTP_File *)gLTxBodytransTexSeqFile.filePtr);
    mTextureSequences[0].SetFile(*(BTP_File *)gLTxBodytransTexSeqFile.filePtr, ANIM_LOOP, kFxOne, 0);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gLuigiHeadCapModelFile.filePtr,
                             *(BTP_File *)gLTxHeadtransTexSeqFile.filePtr);
    mTextureSequences[1].SetFile(*(BTP_File *)gLTxHeadtransTexSeqFile.filePtr, ANIM_LOOP, kFxOne, 0);

    mShadowModel.InitCylinder();

    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gLWaitAnimationFile), ANIM_LOOP, kFxOne, 0);

    Vec3_Asr(&t, &mPos, LUIGI_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, t.x, t.y, t.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);

    mAnmModel.mat4x3 = gScratchMtx;
    mModel.mat4x3 = gScratchMtx;

    SetState(&sMirrorState, CurrentPlayer());

    gMirrorLuigiRequest = 0;
    gMirrorLuigiUnusedFade = kFadeFull;
    gMirrorLuigiFade = 0;
    return 1;
}

int daLuigi_c::Behavior() {
    int depth, radius;
    daPly_c *player;

    if (gMirrorLuigiRequest & kReqReset) {
        gMirrorLuigiFade = 0;
        gMirrorLuigiUnusedFade = kFadeFull;
        gMirrorLuigiUnusedWord = 0;
    } else if ((gMirrorLuigiRequest & kReqFade) && !(gSaveBlock.file.flags1 & kSysHold)) {
        ApproachLinear(gMirrorLuigiFade, kFadeFull, kFadeStep);
        gMirrorLuigiFadeDither = (gMirrorLuigiFadeDither & ~kHideBit) + (kFadeFull - gMirrorLuigiFade);
    }
    player = CurrentPlayer();
    if (mState->execute)
        (this->*mState->execute)(player);
    Matrix4x3_FromTranslation(&mShadowMatrix, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);
    player->GetShadowSize(&depth, &radius);
    DropShadowRadHeight(mShadowModel, mShadowMatrix, radius, depth, kShadowOpacity);
    /* dCamera_c::mFramedActor; this file does not include dCamera_c.h. */
    gCamera->mFramedActor = this;
    return 1;
}

int daLuigi_c::Render() {
    daPly_c *player;
    dExtSimpleModel_c *body;
    ModelComponents *comps;
    BMD_File *file;
    Matrix4x3 *mat;
    unsigned int bone;
    Mtx43 *dst;
    Mtx43 *src;

    if (gMirrorLuigiFade == 0)
        return 1;

    player = CurrentPlayer();
    body = (dExtSimpleModel_c *)player->GetBodyModel();

    comps = &mAnmModel.data;
    file = comps->modelFile;
    dst = (Mtx43 *)comps->transforms;
    src = (Mtx43 *)body->data.transforms;
    for (bone = 0; bone < file->numBones; bone++) {
        /* u64 round trip on the destination. A plain store swaps the copy
         * registers (8 words). */
        *(Mtx43 *)((long long)(int)dst) = *src;
        src++;
        dst++;
    }

    mat = &mAnmModel.mat4x3;
    *mat = body->mat4x3;
    mat->t.x = -mat->t.x;
    MTX_Scale43_Veneer(&gScratchMtx, kMirrorSx, kFxOne, kFxOne);
    MTX_Concat33((const int *)mat, (const int *)&gScratchMtx, (int *)mat);
    mModel.mat4x3 = *mat;

    if (gMirrorLuigiFadeDither & kHideBit)
        return 1;

    mAnmModel.dExtSimpleModel_c::Render(0);
    mModel.data.transforms[0] = mAnmModel.data.transforms[15]; /* joint 15 of the mirrored body model: copied to joint 0 of mModel */
    mTextureSequences[0].Update(mAnmModel.data);
    mTextureSequences[0].currFrame = player->mIsVanish << 12;
    mTextureSequences[1].Update(mModel.data);
    mTextureSequences[1].currFrame = player->mIsVanish << 12;
    mModel.Render(0);
    return 1;
}

void daLuigi_c::OnPendingDestroy() {}

int daLuigi_c::CleanupResources() {
    gLuigiModelFile.Release();
    gLuigiHeadCapModelFile.Release();
    gLWaitAnimationFile.Release();
    return 1;
}

int daLuigi_c::SetState(daLuigiState *state, daPly_c *player) {
    mState = state;
    if (mState->enter == 0)
        return 1;
    return (this->*mState->enter)(player);
}

int daLuigi_c::EnterMirror(daPly_c *player) {
    return 1;
}

int daLuigi_c::ExecuteMirror(daPly_c *player) {
    /* One base, read x then z then y. Direct mPos.x / mPos.z / mPos.y
     * differ (same size). */
    int *pos = &player->mPos.x;
    int x = pos[0];
    int z = pos[2];
    int y = pos[1];

    mPos.x = -x;
    mPos.y = y;
    mPos.z = z;
    mAngle.y = -player->mAngle.y;
    return 1;
}

void daLuigi_c::RequestAppearFade() {
    gMirrorLuigiRequest = kReqFade;
    Sound_PlayBank3_2D(kAppearSound);
}

/* This file defines the record. The compiler copies the two
 * pointer-to-member descriptors into it at overlay load. */
daLuigiState sMirrorState = {
    &daLuigi_c::EnterMirror,
    &daLuigi_c::ExecuteMirror,
};
