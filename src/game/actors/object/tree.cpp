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

typedef char TreeNodeSizeMustBe0x4c[sizeof(TreeNode) == 0x4c ? 1 : -1];

enum {
    NUM_VARIANTS = 5,
    MAX_VARIANT = 4,

    CANOPY_LIFT = 0x1e000,
    CLSN_RADIUS = 0x35555,
    CLSN_HEIGHT = 0x1f4000,

    CLSN_FLAGS = 0x380000c,
    CLIP_NEAR = 0x11000,
    CLIP_FAR = 0x578000,
    FADE_DIST = 0x2f000,
    FADE_BASE = 0x10000,
    OPACITY_FULL = 31,
};

TreeNode *s_tree_list_by_variant[NUM_VARIANTS];
u16 s_tree_model_file_ids[] = {0x4a2, 0x4a3, 0x4a5, 0x4a4, 0x9c10};
extern dClipper g_clipper;
extern Matrix4x3 g_view_mtx;
extern dCamera_c *g_camera;

daTree_c *da_tree_c_class_init() {
    return new daTree_c();
}

extern "C" SpawnInfo<daTree_c> g_profile_tree = {
    da_tree_c_class_init,
    0x011e,
    0x0098,
    0,
    0,
    0,
    0,
    0,
};

int daTree_c::init_resources()
{
    int variant = (param1 >> TREE_VARIANT_PARAM_SHIFT) & TREE_VARIANT_PARAM_MASK;
    TreeNode **slot;
    TreeNode *node;

    if (variant >= MAX_VARIANT)
        variant = MAX_VARIANT;
    slot = &s_tree_list_by_variant[variant];
    if (*slot == 0)
        m_model[variant].load_and_set_file(s_tree_model_file_ids[variant], 1, 1);
    node = new TreeNode;
    node->pos.x = m_pos.x;
    node->pos.y = m_pos.y;
    node->pos.z = m_pos.z;
    vec3_asr_in_place(&node->pos, TREE_POS_SHIFT);
    node->pos.y += CANOPY_LIFT;
    node->clsn.Init(m_pos, CLSN_RADIUS, CLSN_HEIGHT, CLSN_FLAGS, 0);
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
    TreeNode **slot = s_tree_list_by_variant;
    int i;

    for (i = 0; i < NUM_VARIANTS; i++) {
        TreeNode *node = *slot;
        while (node != 0) {
            node->clsn.clear();
            node->clsn.Update();
            node = node->next;
        }
        slot++;
    }
    return 1;
}

int daTree_c::Render()
{
    dCamera_c *cam = g_camera;
    TreeNode **slot = s_tree_list_by_variant;
    dExtSimpleModel_c *model = m_model;
    int i;

    for (i = 0; i < NUM_VARIANTS; i++) {
        TreeNode *node;
        Matrix4x3 *mat = &model->mat4x3;

        matrix4_x3_from_rotation_y(mat, cam->m_angle_y);
        node = *slot;
        while (node != 0) {
            Vector3 out;
            int dist = g_clipper.transform_and_clip(g_view_mtx, node->pos, CANOPY_LIFT, out);
            if (dist > CLIP_NEAR && dist < CLIP_FAR) {
                int opacity = OPACITY_FULL;
                if (dist < FADE_DIST)
                    opacity = ((dist - FADE_BASE) >> 12) & TREE_OPACITY_MASK;

                model->apply_opacity(opacity, 0);
                mat->t.x = node->pos.x;
                mat->t.y = node->pos.y - CANOPY_LIFT;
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

void daTree_c::on_pending_destroy()
{
}

int daTree_c::cleanup_resources()
{
    dExtSimpleModel_c *model = m_model;
    TreeNode **slot = s_tree_list_by_variant;
    int i;

    for (i = 0; i < NUM_VARIANTS; i++) {
        if (model->transforms_buf != 0) {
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
