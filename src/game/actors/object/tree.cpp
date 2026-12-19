#include "game/actors/object/tree.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/hitbox_position.h"
#include "game/camera/camera.h"
#include "engine/collision/view_culling.h"
#include "engine/heap/memory_api.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define TREE_VARIANT_PARAM_SHIFT 4
#define TREE_VARIANT_PARAM_MASK 7
#define TREE_POS_SHIFT 3
#define TREE_OPACITY_MASK 0xff

struct TreeNode {
    Vector3 pos;
    dCcPos_c clsn;
    TreeNode *next;
};

typedef char TreeNode_size_must_be_0x4c[sizeof(TreeNode) == 0x4c ? 1 : -1];

enum {
    kNumVariants = 5,
    kMaxVariant = 4,

    kCanopyLift = 0x1e000,
    kClsnRadius = 0x35555,
    kClsnHeight = 0x1f4000,

    kClsnFlags = 0x380000c,
    kClipNear = 0x11000,
    kClipFar = 0x578000,
    kFadeDist = 0x2f000,
    kFadeBase = 0x10000,
    kOpacityFull = 31,
};

TreeNode *sTreeListByVariant[kNumVariants];
u16 sTreeModelFileIds[] = {0x4a2, 0x4a3, 0x4a5, 0x4a4, 0x9c10};
extern dClipper gClipper;
extern Matrix4x3 gViewMtx;
extern dCamera_c *gCamera;

daTree_c *daTree_c_classInit() {
    return new daTree_c();
}

extern "C" SpawnInfo<daTree_c> g_profile_TREE = {
    daTree_c_classInit,
    0x011e,
    0x0098,
    0,
    0,
    0,
    0,
    0,
};

int daTree_c::InitResources()
{
    int variant = (param1 >> TREE_VARIANT_PARAM_SHIFT) & TREE_VARIANT_PARAM_MASK;
    TreeNode **slot;
    TreeNode *node;

    if (variant >= kMaxVariant)
        variant = kMaxVariant;
    slot = &sTreeListByVariant[variant];
    if (*slot == 0)
        mModel[variant].LoadAndSetFile(sTreeModelFileIds[variant], 1, 1);
    node = new TreeNode;
    node->pos.x = mPos.x;
    node->pos.y = mPos.y;
    node->pos.z = mPos.z;
    Vec3_AsrInPlace(&node->pos, TREE_POS_SHIFT);
    node->pos.y += kCanopyLift;
    node->clsn.Init(mPos, kClsnRadius, kClsnHeight, kClsnFlags, 0);
    node->next = *slot;
    *slot = node;
    if (node->next != 0) {
        return 0;
    } else {
        return 1;
    }
}

int daTree_c::Behavior()
{
    TreeNode **slot = sTreeListByVariant;
    int i;

    for (i = 0; i < kNumVariants; i++) {
        TreeNode *node = *slot;
        while (node != 0) {
            node->clsn.Clear();
            node->clsn.Update();
            node = node->next;
        }
        slot++;
    }
    return 1;
}

int daTree_c::Render()
{
    dCamera_c *cam = gCamera;
    TreeNode **slot = sTreeListByVariant;
    dExtSimpleModel_c *model = mModel;
    int i;

    for (i = 0; i < kNumVariants; i++) {
        TreeNode *node;
        Matrix4x3 *mat = &model->mat4x3;

        Matrix4x3_FromRotationY(mat, cam->mAngleY);
        node = *slot;
        while (node != 0) {
            Vector3 out;
            int dist = gClipper.TransformAndClip(gViewMtx, node->pos, kCanopyLift, out);
            if (dist > kClipNear && dist < kClipFar) {
                int opacity = kOpacityFull;
                if (dist < kFadeDist)
                    opacity = ((dist - kFadeBase) >> 12) & TREE_OPACITY_MASK;

                model->ApplyOpacity(opacity, 0);
                mat->t.x = node->pos.x;
                mat->t.y = node->pos.y - kCanopyLift;
                mat->t.z = node->pos.z;
                model->Render(0);
            }
            node = node->next;
        }
        model++;
        slot++;
    }
    return 1;
}

void daTree_c::OnPendingDestroy()
{
}

int daTree_c::CleanupResources()
{
    dExtSimpleModel_c *model = mModel;
    TreeNode **slot = sTreeListByVariant;
    int i;

    for (i = 0; i < kNumVariants; i++) {
        if (model->transformsBuf != 0) {
            while (*slot != 0) {
                TreeNode *node = *slot;
                *slot = node->next;

                if (node != 0) {
                    node->clsn.dCcPos_c::~dCcPos_c();
                    ::operator delete(node);
                }
            }
        }
        model++;
        slot++;
    }
    return 1;
}
