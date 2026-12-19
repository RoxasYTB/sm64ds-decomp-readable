//cpp
/**
 * Wall sign Mario reads (KANBAN registry).
 *
 * With no player nearby, Behavior offers each colliding Mario a
 * conversation; with one talking, it runs a three-state script by
 * talk state -- approach check, walk-to check, then the message --
 * and releases the player when talk ends. InitResources loads the
 * sign model and lays the collider.
 *
 * What stays: Vec3_ApproachHorz / AngleDiff have no shared header.
 * What stays: daPly_c::SetSignAnim, the player's SetAnim wrapper,
 *   is still named by address. Naming belongs to the daPly_c TU.
 * What stays: Behavior copies the player's position through a scoped
 *   `const Vector3 &`. The ROM holds that base pointer, and a plain
 *   `tpos = tgt->mPos` is a word short.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjKanban_c_AssetId { ASSET_OBJ_KANBAN_BMD = 0x0474 };

#include "daObjKanban_c.h"
#include "SharedFilePtr.h"
#include "SpawnInfo.h"
#include "daPly_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "player_talk_ids.h"

#define OBJ_KANBAN_STAND_DIST FX32_CONST(90) /* the player stands this far in front of the sign */
#define OBJ_KANBAN_STATE_TURN_TO_SIGN 2 /* talk step: turn the player to face the sign */
#define OBJ_KANBAN_NO_MESSAGE 0xffff /* param1 when no message id is set */
/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjKanban_c_ActorId {
    ACTOR_PLAYER = 191,
};

/* The sign model's shared file; Cleanup releases it, Init loads it. Defined
 * at the end of this file so the constructor does not enter .text. */
extern ModelFile gObjKanbanModelFile;

/* Collider offset in .rodata: fx32 0, -40.0 (20.12), 0. A Vector3 global
 * would register ~Vector3() and leave the words for __sinit to store. */
typedef struct {
    fx32 x;
    fx32 y;
    fx32 z;
} KanbanColliderOffset;
extern const KanbanColliderOffset sKanbanColliderOffset = {0, -0x28000, 0};

/* local extern: no shared header declares these. */
extern "C" {
extern int AngleDiff(int a, int b);

/* the player side of the conversation */
}

#pragma defer_codegen off

/* One out-of-line definition; mwccarm emits D1 and D0 from it, in that
 * order: its own vptr, then dCcAcPos_c (0x320), then dBgActor_c's
 * inlined, then dBgActor_c's dBgW_KcMbg and dExtSimpleModel_c, then dActor_c. */
daObjKanban_c::~daObjKanban_c() {}

/* One release. A wall sign owns exactly one shared file -- the sign
 * model -- and gives it back on the way out. */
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

/* The registry factory behind the KANBAN profile. `return new
 * daObjKanban_c()` is the whole body: the synthesized constructor is
 * what runs dBgActor_c's base step, stores the vptr and then
 * constructs the dCcAcPos_c at 0x320, in that order, and `operator
 * new` is fBase_c's. */
daObjKanban_c *daObjKanban_c_classInit(void) {
    return new daObjKanban_c();
}

/* KANBAN registry row. Priorities are the registry id and the
 * render id; the clip words are 20.12. */
extern "C" SpawnInfo<daObjKanban_c> g_profile_KANBAN = {
    daObjKanban_c_classInit, 0x00b7, 0x00a6, 0x00000002, 0x00060000, 0x00300000, 0x01000000, 0};

ModelFile gObjKanbanModelFile(ASSET_OBJ_KANBAN_BMD);
