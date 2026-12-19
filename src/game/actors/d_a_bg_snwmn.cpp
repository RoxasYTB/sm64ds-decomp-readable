//cpp
/* ov072/daBgSnwmn_c -- BIG_SNOWMAN (272), the snowman manager/head assembly.
 *
 * ov072 is mixed (BABY_PENGUIN / BIG_SNOWMAN / SNOWMAN_HEAD / SNOWMAN_BODY).
 * RTTI names this class daBgSnwmn_c; the debug table names BIG_SNOWMAN.
 * This is the manager, not daBgSnmBdy_c (body) and not the penguin.
 *
 * Notes:
 * - InitResources' dExtAnmTexPat_c::Prepare / SetFile read the BMD/BTP
 *   through gdaBgSnwmnBigSnowmanHeadModelFile / the smile BTP handle's filePtr.
 * - The two model handles, the smile BTP handle and sBigSnowmanBodyOffset
 *   (the cylinder offset) are defined at the end of this file. Their ctors
 *   are what emit __sinit_d_a_bg_snwmn.cpp.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daBgSnwmn_c_AssetId {
    ASSET_BIG_SNOWMAN_BODY_BMD = 0x02ad,
    ASSET_BIG_SNOWMAN_HEAD_BMD = 0x02af,
    ASSET_BIG_SNOWMAN_SMILE_BTP = 0x02b0
};

#include "daBgSnwmn_c.h"
#include "SpawnInfo.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"

#include "math/MtxStack.h"
#include "Sublevel.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_BIG_SNOWMAN_HEAD 273

#define BGSNWMN_SHADOW_ALPHA 15

/* arm9 C helper with no shared header. */
int IsStarCollectedInLevel(s8 levelID, int starID);

/* Four file-scope objects. mwcc emits __sinit_d_a_bg_snwmn.cpp from them.
 * They are two ModelFile handles, a TexSeqFile handle and the cylinder
 * offset, whose stores are inline. */

extern ModelFile gdaBgSnwmnBigSnowmanBodyModelFile;
extern ModelFile gdaBgSnwmnBigSnowmanHeadModelFile;
extern TexSeqFile gdaBgSnwmnBigSnowmanSmileTextureSequenceFile;
extern Vector3 sBigSnowmanBodyOffset;

/* Reconstructed source-style names. SM64DS directly preserves the class RTTI,
 * BIG_SNOWMAN ID, descriptor relationship, and factory behavior. */
daBgSnwmn_c *daBgSnwmn_c_classInit() {
    return new daBgSnwmn_c();
}

extern "C" SpawnInfo<daBgSnwmn_c> g_profile_BIG_SNOWMAN = {
    daBgSnwmn_c_classInit, 0x0110, 0x0083, 3, 1, 0x0012c000, 0x01000000, 0x00001000};

s32 daBgSnwmn_c::InitResources() {
    Vector3 pos;
    void *model;

    if (IsStarCollectedInLevel(SUBLEVEL_SNOW_MT, 5) == 0) { /* second argument: star id */
        dActor_c::Spawn(ACTOR_BIG_SNOWMAN_HEAD, 0, mPos, &mAngle, mAreaId, -1);
        MarkForDestruction();
    }

    model = dExtSimpleModel_c::LoadFile(gdaBgSnwmnBigSnowmanHeadModelFile);
    mModel1.SetFile((BMD_File *)model, 1, 1);
    model = dExtSimpleModel_c::LoadFile(gdaBgSnwmnBigSnowmanBodyModelFile);
    mModel2.SetFile((BMD_File *)model, 1, 1);

    dExtAnmTexPat_c::LoadFile(gdaBgSnwmnBigSnowmanSmileTextureSequenceFile);
    dExtAnmTexPat_c::Prepare(*(BMD_File *)gdaBgSnwmnBigSnowmanHeadModelFile.filePtr,
                             *(BTP_File *)gdaBgSnwmnBigSnowmanSmileTextureSequenceFile.filePtr);
    mTexSeq.SetFile(*(BTP_File *)gdaBgSnwmnBigSnowmanSmileTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE,
                    0);

    if (mShadow.InitCylinder() == 0)
        return 0;

    mCylClsn.Init(this, sBigSnowmanBodyOffset, FX32_CONST(195), FX32_CONST(380), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mPos.y += FX32_CONST(195);
    mVertAccel = 0;
    mTerminalVelocity = 0;
    mScale.x = FX32_CONST(1.5);
    mScale.y = FX32_CONST(1.5);
    mScale.z = FX32_CONST(1.5);
    UpdateModelTransform();
    return 1;
}

s32 daBgSnwmn_c::Behavior() {
    mTexSeq.Advance();
    mCylClsn.SetPosRelativeToActor(sBigSnowmanBodyOffset);
    mCylClsn.Clear();
    mCylClsn.Update();
    return 1;
}

s32 daBgSnwmn_c::Render() {
    mTexSeq.Update(mModel1.data);
    mModel1.Render(&mScale);
    mModel2.Render(&mScale);
    return 1;
}

void daBgSnwmn_c::OnPendingDestroy() {}

s32 daBgSnwmn_c::CleanupResources() {
    gdaBgSnwmnBigSnowmanHeadModelFile.Release();
    gdaBgSnwmnBigSnowmanBodyModelFile.Release();
    gdaBgSnwmnBigSnowmanSmileTextureSequenceFile.Release();
    return 1;
}

void daBgSnwmn_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel1.mat4x3, mAngle.y);
    mModel1.mat4x3.t.x = mPos.x >> 3;
    mModel1.mat4x3.t.y = (mPos.y + FX32_CONST(315)) >> 3;
    mModel1.mat4x3.t.z = mPos.z >> 3;

    Matrix4x3_FromRotationY(&mModel2.mat4x3, mAngle.y);
    mModel2.mat4x3.t.x = mPos.x >> 3;
    mModel2.mat4x3.t.y = mPos.y >> 3;
    mModel2.mat4x3.t.z = mPos.z >> 3;

    DropShadowRadHeight(mShadow, mModel2.mat4x3, FX32_CONST(230), FX32_CONST(300), BGSNWMN_SHADOW_ALPHA);
}

ModelFile gdaBgSnwmnBigSnowmanBodyModelFile(ASSET_BIG_SNOWMAN_BODY_BMD);
ModelFile gdaBgSnwmnBigSnowmanHeadModelFile(ASSET_BIG_SNOWMAN_HEAD_BMD);
TexSeqFile gdaBgSnwmnBigSnowmanSmileTextureSequenceFile(ASSET_BIG_SNOWMAN_SMILE_BTP);
Vector3 sBigSnowmanBodyOffset(0, -0x50000, 0);
