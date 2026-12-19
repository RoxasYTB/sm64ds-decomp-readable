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
    struct N* f0;
    struct N* f4;
    struct N* f8;
    struct N* fc;

    int add_tree_node(struct N* b, struct N* c);
};

int N::add_tree_node(struct N* b, struct N* c)
{
    struct N* t;
    struct N* n;
    if (b != 0) {
        if (c != 0) {
            b->f0 = c;
            t = c->f4;
            if (t == 0) {
                c->f4 = b;
            } else {
                n = t->fc;
                while (n != 0) {
                    t = n;
                    n = n->fc;
                }
                t->fc = b;
                b->f8 = t;
            }
        } else {
            if (this->f0 != 0)
                return 0;
            this->f0 = b;
        }
    } else {
        return 0;
    }
    return 1;
}
}

namespace Absorb0203B3C0 {
struct Node {
    struct Node* f0;
    struct Node* f4;
    struct Node* f8;
    struct Node* fc;

    int remove_tree_node(struct Node* n);
};

int Node::remove_tree_node(struct Node* n)
{
    if (n != 0) {
        if (n->f4 != 0)
            return 0;
        if (n->f8 != 0) {
            n->f8->fc = n->fc;
        } else {
            if (n->f0 != 0) {
                n->f0->f4 = n->fc;
            } else {
                f0 = 0;
            }
        }
        if (n->fc != 0) {
            n->fc->f8 = n->f8;
        }
        n->f8 = 0;
        n->fc = 0;
        n->f0 = 0;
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
    TreeNd* n;
    if (next)
        return next;
    n = parent;
    while (n) {
        if (n->next)
            return n->next;
        n = n->parent;
    }
    return 0;
}
