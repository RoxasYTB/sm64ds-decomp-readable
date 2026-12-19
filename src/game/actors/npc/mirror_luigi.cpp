#include "game/actors/npc/mirror_luigi.h"
#include "audio/sound_ids.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "engine/math/calc.h"

#define LUIGI_POS_SHIFT 3

#define CurrentPlayer() gPlayers[gLocalPlayerId]

#define kMatClear 0x80
#define kMatSet 0x40
#define kFxOne 0x1000
#define kFadeFull 0x1ffff
#define kFadeStep 0x400
#define kHideBit 0x20000
#define kReqReset 1
#define kReqFade 2
#define kSysHold 0x10
#define kShadowOpacity 15
#define kAppearSound 0x179
#define kMirrorSx (-0x1000)

int gMirrorLuigiUnusedFade = kFadeFull;
extern int gMirrorLuigiUnusedWord;
extern int gMirrorLuigiFadeDither;
extern int gMirrorLuigiRequest;
extern int gMirrorLuigiFade;
extern daLuigiState sMirrorState;

extern ModelFile gLuigiModelFile;
extern ModelFile gLuigiHeadCapModelFile;
extern AnimFile gLWaitAnimationFile;
extern TexSeqFile gLTxBodytransTexSeqFile;
extern TexSeqFile gLTxHeadtransTexSeqFile;

extern unsigned char gLocalPlayerId;
extern daPly_c *gPlayers[];
extern dCamera_c *gCamera;

extern "C" {
unsigned int Sound_PlayBank3_2D(unsigned int soundID);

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
    mModel.data.transforms[0] = mAnmModel.data.transforms[15];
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

daLuigiState sMirrorState = {
    &daLuigi_c::EnterMirror,
    &daLuigi_c::ExecuteMirror,
};
