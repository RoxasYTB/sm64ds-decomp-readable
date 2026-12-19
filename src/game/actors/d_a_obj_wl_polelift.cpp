//cpp
/* leftovers:
 * - The destructor stays inline. Out of line it emits D0 before D1,
 *   and a D2.
 * - gWlPoleLiftModelFile is the BMD handle and sWlPoleliftColliderOffset
 *   the collision offset. gSaveBlock is the save block.
 *
 * daObjWlPolelift_c, the Wet-Dry World pole lift. It rides the path
 * in param1 at 10.0 a frame, pauses 60 frames at a dead end, and
 * drops a shadow. InitResources requires a bit of 0x204 in
 * gSaveBlock.file.flags1.. _ZTS17daObjWlPolelift_c
 * and the vtable name the class. classInit is
 * reconstructed.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_obj_wl_polelift_AssetId { ASSET_WL_POLE_LIFT_BMD = 0x06db };

#include "SpawnInfo.h"
#include "common.h"
#include "daObjWlPolelift_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "SaveBlock.h"
#include "nitro/fx/fx_cp.h"

#define OBJ_WL_POLELIFT_PARAM_PATH_ID_MASK 0xff /* param1 bits holding the path id */

/* Opacity (0..31) of the drop shadow. */
#define OBJ_WL_POLELIFT_SHADOW_ALPHA 15
#define OBJ_WL_POLELIFT_SAVE_FLAGS 0x204 /* gSaveBlock.file.flags1 bits (unnamed): the lift only loads when one is set; see d_a_obj_bk_killerdai.cpp */
#define OBJ_WL_POLELIFT_NODE_REACHED_DIST FX32_CONST(10) /* within this distance of a node (one frame of travel) the lift snaps onto it */
#define OBJ_WL_POLELIFT_END_PAUSE_FRAMES 60 /* pause at a dead end of a path that does not loop */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8

extern "C" {
extern ModelFile gWlPoleLiftModelFile;
}

/* Collider offset (0, 0x28000, 0), between this class's typeinfo and its
 * name. Three ints, not a Vector3: the C++ type would register ~Vector3. */
extern "C" int sWlPoleliftColliderOffset[3] = {0, 0x28000, 0};

daObjWlPolelift_c *daObjWlPolelift_c_classInit() {
    return new daObjWlPolelift_c();
}

/* Load the lift model, bind its path and collision state, and initialize the
 * actor-owned shadow and cylinder. */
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

/* Move toward the current path node, reverse or wrap at path ends, and keep
 * the owned collision and shadow state aligned with the lift. */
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

/* Vtable slot 9. The owned dExtSimpleModel_c renders through its own vtable. */
s32 daObjWlPolelift_c::Render() {
    model.Render(0);
    return 1;
}

/* Vtable slot 3. Releases the one shared file the class holds and reports
 * success; it never touches the object. */
s32 daObjWlPolelift_c::CleanupResources() {
    gWlPoleLiftModelFile.Release();
    return 1;
}

/* Rebuild the model matrix from the actor's Y rotation and position. */
void daObjWlPolelift_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&model.mat4x3, mAngle.y);
    model.mat4x3.t.x = mPos.x >> 3;
    model.mat4x3.t.y = mPos.y >> 3;
    model.mat4x3.t.z = mPos.z >> 3;
}

/* Copy the model matrix into the drop-shadow matrix, drop it to the ground
 * and hand the owned dExtShadowModel_c to dActor_c::DropShadowScaleXYZ. */
void daObjWlPolelift_c::UpdateShadow() {
    dropShadowMtx = model.mat4x3;
    dropShadowMtx.t.y = groundY >> 3;
    DropShadowScaleXYZ(shadow, dropShadowMtx, FX32_CONST(100), FX32_CONST(200), FX32_CONST(100), OBJ_WL_POLELIFT_SHADOW_ALPHA);
}

/* _ZN17daObjWlPolelift_cD1Ev and _ZN17daObjWlPolelift_cD0Ev are NOT written
 * here on purpose: the inline destructor in
 * include/daObjWlPolelift_c.h emits D1 then D0 -- the cartridge's order -- and
 * no D2. tools/tiers.py scores both through that inline definition. */

/* Static-init global (was the handwritten __sinit_ov026_02112b7c shard):
 * the model handle (file 0x6db). */
ModelFile gWlPoleLiftModelFile(ASSET_WL_POLE_LIFT_BMD);

extern "C" SpawnInfo<daObjWlPolelift_c> g_profile_WL_POLELIFT = {daObjWlPolelift_c_classInit,
                                                                 89,
                                                                 250,
                                                                 0x00000000,
                                                                 0x00000000,
                                                                 0x00400000,
                                                                 0x01000000,
                                                                 0x01000000};
