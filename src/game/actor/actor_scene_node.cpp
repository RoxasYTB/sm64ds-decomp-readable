#include "game/framework/process_root.h"

struct TreeNd {
    TreeNd* parent;
    TreeNd* child;
    TreeNd* prev;
    TreeNd* next;
    fBase_c* owner;

    TreeNd* get_tree_next();
    TreeNd* get_tree_next_not_child();
};

typedef char SceneNodeSizeMustBe0x14[sizeof(fBase_c::SceneTreeNode) == 0x14 ? 1 : -1];

fBase_c::SceneTreeNode::SceneTreeNode()
{
    reset();
}

void fBase_c::SceneTreeNode::reset()
{
    parent = 0;
    child = 0;
    prev = 0;
    next = 0;
}

namespace Absorb0203B438 {
struct N {
    struct N* unk_0;
    struct N* unk_4;
    struct N* unk_8;
    struct N* fc;

    int add_tree_node(struct N* b, struct N* c);
};

int N::add_tree_node(struct N* b, struct N* c)
{
    struct N* t;
    struct N* count;
    if (b != 0) {
        if (c != 0) {
            b->unk_0 = c;
            t = c->unk_4;
            if (t == 0) {
                c->unk_4 = b;
            } else {
                count = t->fc;
                while (count != 0) {
                    t = count;
                    count = count->fc;
                }
                t->fc = b;
                b->unk_8 = t;
            }
        } else {
            if (this->unk_0 != 0)
                return 0;
            this->unk_0 = b;
        }
    } else {
        return 0;
    }
    return 1;
}
}

namespace Absorb0203B3C0 {
struct Node {
    struct Node* unk_0;
    struct Node* unk_4;
    struct Node* unk_8;
    struct Node* fc;

    int remove_tree_node(struct Node* count);
};

int Node::remove_tree_node(struct Node* count)
{
    if (count != 0) {
        if (count->unk_4 != 0)
            return 0;
        if (count->unk_8 != 0) {
            count->unk_8->fc = count->fc;
        } else {
            if (count->unk_0 != 0) {
                count->unk_0->unk_4 = count->fc;
            } else {
                unk_0 = 0;
            }
        }
        if (count->fc != 0) {
            count->fc->unk_8 = count->unk_8;
        }
        count->unk_8 = 0;
        count->fc = 0;
        count->unk_0 = 0;
    } else {
        return 0;
    }
    return 1;
}
}

TreeNd* TreeNd::get_tree_next()
{
    TreeNd* p = child;
    if (p == 0)
        p = get_tree_next_not_child();
    return p;
}

TreeNd* TreeNd::get_tree_next_not_child()
{
    TreeNd* count;
    if (next)
        return next;
    count = parent;
    while (count) {
        if (count->next)
            return count->next;
        count = count->parent;
    }
    return 0;
}
