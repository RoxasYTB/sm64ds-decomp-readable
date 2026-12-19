enum daObjKanban_c_AssetId { ASSET_OBJ_KANBAN_BMD = 0x0474 };

#include "game/actors/object/wall_sign.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_KANBAN_STAND_DIST FX32_CONST(90)
#define OBJ_KANBAN_STATE_TURN_TO_SIGN 2
#define OBJ_KANBAN_NO_MESSAGE 0xffff
enum daObjKanban_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gObjKanbanModelFile;

typedef struct {
    fx32 x;
    fx32 y;
    fx32 z;
} KanbanColliderOffset;
extern const KanbanColliderOffset sKanbanColliderOffset = {0, -0x28000, 0};

extern "C" {
extern int AngleDiff(int a, int b);
}

#pragma defer_codegen off

daObjKanban_c::~daObjKanban_c() {}

int daObjKanban_c::CleanupResources() {
    gObjKanbanModelFile.Release();
    return 1;
}

int daObjKanban_c::Render() {
    mModel.Render(0);
    return 1;
}

int daObjKanban_c::Behavior() {
    daPly_c *tgt = mTalkingPlayer;
    Vector3 mine, pos, tpos;

    if (tgt != 0) {
        mine = mPos;
        pos = mPos;
        pos.x += FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), OBJ_KANBAN_STAND_DIST);
        pos.z += FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), OBJ_KANBAN_STAND_DIST);
        {
            const Vector3 &plyPos = tgt->mPos;
            tpos = plyPos;
        }

        switch (tgt->GetTalkState()) {
        case PLAYER_TALK_STARTING:
            switch (mState) {
            case 0:
                if (Vec3_HorzDist(&tpos, &pos) < FX32_CONST(50)) {
                    mState += 1;
                } else if (ApproachLinear(tgt->mAngle.y, Vec3_HorzAngle(&tpos, &pos), DEG(11.25))) {
                    mState += 1;
                    tgt->SetSignAnim(SIGN_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                }
                break;
            case 1:
                if (Vec3_ApproachHorz(&tgt->mPos, &pos, FX32_CONST(10))) {
                    tgt->SetSignAnim(SIGN_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    mState += 1;
                }
                break;
            case OBJ_KANBAN_STATE_TURN_TO_SIGN:
                if (ApproachLinear(tgt->mAngle.y, (s16)(mAngle.y + DEG(180)), DEG(11.25))) {
                    mMessageID = 0;
                    if (param1 != OBJ_KANBAN_NO_MESSAGE)
                        mMessageID = param1;
                    tgt->ShowMessage2(*this, mMessageID, &mine, 0, 1);
                    mState = 0;
                }
                break;
            default:
                break;
            }
            break;
        case PLAYER_TALK_ACTIVE:
            break;
        default:
            mTalkingPlayer = 0;
            break;
        }
    } else {
        dActor_c *other;
        Vector3 opos;
        int isPlayer;

        if ((mdCcAcPos_c.hitFlags & DCC_TOUCHED) != 0) {
            other = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
            if (other != 0) {
                isPlayer = (other->actorID == ACTOR_PLAYER);
                if (isPlayer != 0) {
                    const Vector3 &plyPos = other->mPos;
                    opos = plyPos;
                    if (AngleDiff(Vec3_HorzAngle(&mPos, &opos), mAngle.y) < DEG(90)) {
                        if (static_cast<daPly_c *>(other)->StartTalk(*this, 0))
                            mTalkingPlayer = static_cast<daPly_c *>(other);
                    }
                }
            }
        }
    }
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    return 1;
}

int daObjKanban_c::InitResources() {
    struct Vector3 v;
    BMD_File *file = dExtSimpleModel_c::LoadFile(gObjKanbanModelFile);
    mModel.SetFile(file, 1, -1);
    UpdateModelPosAndRotY();
    v.x = sKanbanColliderOffset.x;
    v.y = sKanbanColliderOffset.y;
    v.z = sKanbanColliderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(120), FX32_CONST(100), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT, 0);
    return 1;
}

daObjKanban_c *daObjKanban_c_classInit(void) {
    return new daObjKanban_c();
}

extern "C" SpawnInfo<daObjKanban_c> g_profile_KANBAN = {
    daObjKanban_c_classInit, 0x00b7, 0x00a6, 0x00000002, 0x00060000, 0x00300000, 0x01000000, 0};

ModelFile gObjKanbanModelFile(ASSET_OBJ_KANBAN_BMD);
