enum d_a_obj_wl_polelift_AssetId { ASSET_WL_POLE_LIFT_BMD = 0x06db };

#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "game/actors/platform/dock_pole.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/save/save_section.h"
#include "nitro/fx/fx_coprocessor.h"

#define OBJ_WL_POLELIFT_PARAM_PATH_ID_MASK 0xff

#define OBJ_WL_POLELIFT_SHADOW_ALPHA 15
#define OBJ_WL_POLELIFT_SAVE_FLAGS 0x204
#define OBJ_WL_POLELIFT_NODE_REACHED_DIST FX32_CONST(10)
#define OBJ_WL_POLELIFT_END_PAUSE_FRAMES 60

#define MFLAG_OFF_SCREEN 0x8

extern "C" {
extern ModelFile gWlPoleLiftModelFile;
}

extern "C" int sWlPoleliftColliderOffset[3] = {0, 0x28000, 0};

daObjWlPolelift_c *daObjWlPolelift_c_classInit() {
    return new daObjWlPolelift_c();
}

s32 daObjWlPolelift_c::InitResources() {
    model.SetFile(dExtSimpleModel_c::LoadFile(gWlPoleLiftModelFile), 1, -1);
    if ((gSaveBlock.file.flags1 & OBJ_WL_POLELIFT_SAVE_FLAGS) == 0)
        return 0;

    shadow.InitCuboid();
    path.FromID(param1 & OBJ_WL_POLELIFT_PARAM_PATH_ID_MASK);
    numNodes = path.NumNodes();
    moveSpeed = 1;

    Vector3 offset;
    offset.x = sWlPoleliftColliderOffset[0];
    offset.y = sWlPoleliftColliderOffset[1];
    offset.z = sWlPoleliftColliderOffset[2];
    clsn.Init(this, offset, FX32_CONST(80), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_CHAR_BODY | DCC_PLAYER_INTERACT, 0);
    UpdateModelTransform();
    return 1;
}

s32 daObjWlPolelift_c::Behavior() {
    Vector3 node;
    Vector3 prevNode;
    Vector3 delta;
    Vector3 rayPos;
    Vector3 step;
    Vector3 clsnOffset;
    int moved;
    int prevNodeIdx;
    int speed;
    int current;
    int length;
    int scale;
    int skipCollision;

    if (DecIfAbove0_Short(&bounceTimer) == 0) {
        speed = moveSpeed;
        current = curNodeIdx;
        prevNodeIdx = current - speed;
        moved = 0;
        if (speed > 0) {
            if (prevNodeIdx < 0)
                prevNodeIdx = numNodes - 1;
        } else if (prevNodeIdx >= numNodes) {
            prevNodeIdx = moved;
        }

        path.GetNode(node, current);
        path.GetNode(prevNode, prevNodeIdx);
        Vec3_Sub(&delta, &mPos, &node);
        length = VEC_Mag(&delta);
        if (length == 0 || length <= OBJ_WL_POLELIFT_NODE_REACHED_DIST) {
            mPos.x = node.x;
            moved = 1;
            mPos.y = node.y;
            mPos.z = node.z;
        } else {
            scale = FX_Div(FX32_CONST(10), length);
            Vec3_MulScalar(&step, &delta, scale);
            VEC_Subtract(&mPos, &step, &mPos);
        }

        if (moved) {
            curNodeIdx += moveSpeed;
            if (curNodeIdx < 0) {
                if (path.Loops()) {
                    curNodeIdx = numNodes - 1;
                } else {
                    bounceTimer = OBJ_WL_POLELIFT_END_PAUSE_FRAMES;
                    moveSpeed = 1;
                    curNodeIdx += moveSpeed << 1;
                }
            }
            if (curNodeIdx >= numNodes) {
                if (path.Loops()) {
                    curNodeIdx = 0;
                } else {
                    bounceTimer = OBJ_WL_POLELIFT_END_PAUSE_FRAMES;
                    moveSpeed = -1;
                    curNodeIdx += moveSpeed << 1;
                }
            }
        }
    }

    clsn.Clear();
    skipCollision = (mFlags & MFLAG_OFF_SCREEN) != 0;
    if (!skipCollision) {
        rayPos = mPos;
        rayPos.y -= FX32_CONST(20);

        dBgCh_Gnd ray;
        ray.SetObjAndPos(rayPos, 0);
        groundY = rayPos.y;
        if (ray.DetectClsn())
            groundY = ray.clsnY;

        clsnOffset.x = sWlPoleliftColliderOffset[0];
        clsnOffset.y = sWlPoleliftColliderOffset[1];
        clsnOffset.z = sWlPoleliftColliderOffset[2];
        clsn.SetPosRelativeToActor(clsnOffset);
        clsn.Update();
        UpdateModelTransform();
        UpdateShadow();
    }
    return 1;
}

s32 daObjWlPolelift_c::Render() {
    model.Render(0);
    return 1;
}

s32 daObjWlPolelift_c::CleanupResources() {
    gWlPoleLiftModelFile.Release();
    return 1;
}

void daObjWlPolelift_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&model.mat4x3, mAngle.y);
    model.mat4x3.t.x = mPos.x >> 3;
    model.mat4x3.t.y = mPos.y >> 3;
    model.mat4x3.t.z = mPos.z >> 3;
}

void daObjWlPolelift_c::UpdateShadow() {
    dropShadowMtx = model.mat4x3;
    dropShadowMtx.t.y = groundY >> 3;
    DropShadowScaleXYZ(shadow, dropShadowMtx, FX32_CONST(100), FX32_CONST(200), FX32_CONST(100), OBJ_WL_POLELIFT_SHADOW_ALPHA);
}

ModelFile gWlPoleLiftModelFile(ASSET_WL_POLE_LIFT_BMD);

extern "C" SpawnInfo<daObjWlPolelift_c> g_profile_WL_POLELIFT = {daObjWlPolelift_c_classInit,
                                                                 89,
                                                                 250,
                                                                 0x00000000,
                                                                 0x00000000,
                                                                 0x00400000,
                                                                 0x01000000,
                                                                 0x01000000};
