enum d_a_obj_c1_hikari_AssetId { ASSET_C1_HIKARI_BMD = 0x05ad };

#include "game/actor/spawn_params.h"
#include "game/actors/object/castle_light_beam.h"
#include "menu/message/message_screen.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_C1_HIKARI_C1_HIKARI_POLYGON_ID 0x13
#define OBJ_C1_HIKARI_MIN_STARS 14

#define OBJ_C1_HIKARI_MSG_BEHAVIOR 0x192

enum d_a_obj_c1_hikari_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gC1HikariModelFile;

extern "C" {
extern int AngleDiff(int a, int b);
}
extern unsigned char NumStars(void);

namespace Sound {
int PlaySmallSecretSound(dActor_c *actor, u16 *counter);
}

daObjC1Hikari_c *daObjC1Hikari_c_classInit() {
    return new daObjC1Hikari_c();
}

int daObjC1Hikari_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gC1HikariModelFile);
    if (NumStars() < OBJ_C1_HIKARI_MIN_STARS)
        return 0;
    if (gSaveBlock.file.flags1 & FILE_FLAGS1_QUESTION_SWITCH_PRESSED)
        return 0;
    mModel.SetFile((BMD_File *)gC1HikariModelFile.filePtr, 1, OBJ_C1_HIKARI_C1_HIKARI_POLYGON_ID);
    mCylinder.Init(this, mPos, FX32_CONST(240), FX32_CONST(140), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT, 0);
    UpdateModelTransform();
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daObjC1Hikari_c::Behavior() {
    Vector3 vIn, vMid;
    Vector3 vRes;
    Vector3 hv;
    Vector3 vIn2, vMid2;
    Vector3 vRes2;

    if (mTalkPlayer != 0) {
        daPly_c *p;
        if (!Sound::PlaySmallSecretSound(this, mSoundTimers))
            return 1;
        p = mTalkPlayer;

        vIn.x = -FX32_CONST(944);
        vIn.y = FX32_CONST(512);
        vIn.z = FX32_CONST(288);
        vMid.x = 0;
        vMid.y = 0;
        vMid.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
        MTX_MultVec43(&vIn, &gScratchMtx, &vMid);
        Vec3_Add(&vRes, &mPos, &vMid);

        switch (p->GetTalkState()) {
        case PLAYER_TALK_STARTING:
            if (ApproachLinear(p->mAngle.y, mAngle.y + DEG(180), DEG(11.25))) {
                Message::PrepareTalk();
                p->ShowMessage(*this, OBJ_C1_HIKARI_MSG_BEHAVIOR, &vRes, 0, 0);
            }
            break;
        case PLAYER_TALK_ACTIVE:
            break;
        default:
            Message::EndTalk();
            mTalkPlayer = 0;
            break;
        }
    } else {
        if (mCylinder.hitFlags & DCC_TOUCHED) {
            dActor_c *o = dActor_c::FindWithID(mCylinder.otherOwner);
            if (o) {
                if (IsPlayerActor(o)) {
                    Vector3 *op = &o->mPos;
                    hv = *op;
                    if (AngleDiff(Vec3_HorzAngle(&mPos, &hv), mAngle.y) < DEG(90)) {
                        daPly_c *player = static_cast<daPly_c *>(o);
                        if (player->mSurfaceType == SURFACE_TYPE_LIGHT_BEAM) {
                            if (player->StartTalk(*this, false)) {
                                mTalkPlayer = player;
                                mSoundTimers[0] = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    vIn2.x = -FX32_CONST(944);
    vIn2.y = 0;
    vIn2.z = FX32_CONST(800);
    vMid2.x = 0;
    vMid2.y = 0;
    vMid2.z = 0;
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&vIn2, &gScratchMtx, &vMid2);
    Vec3_Add(&vRes2, &mPos, &vMid2);
    mCylinder.pos.x = vRes2.x;
    mCylinder.pos.y = vRes2.y;
    mCylinder.pos.z = vRes2.z;
    mCylinder.radius = FX32_CONST(240);
    mCylinder.Clear();
    mCylinder.Update();
    return 1;
}

int daObjC1Hikari_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjC1Hikari_c::CleanupResources() {
    gC1HikariModelFile.Release();
    return 1;
}

void daObjC1Hikari_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mModel.mat4x3, mAngle.y);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

ModelFile gC1HikariModelFile(ASSET_C1_HIKARI_BMD);

extern "C" SpawnInfo<daObjC1Hikari_c> g_profile_C1_HIKARI = {
    daObjC1Hikari_c_classInit, 37, 324, 0x00000003, 0x00000000, 0x007d0000, 0x00fa0000, 0x00000000};
