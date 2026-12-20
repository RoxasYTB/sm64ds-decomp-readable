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

namespace SceneTreeLink {
struct Node {
    struct Node* parent;
    struct Node* first_child;
    struct Node* prev_sibling;
    struct Node* next_sibling;

    int add_tree_node(struct Node* child, struct Node* new_parent);
};

int Node::add_tree_node(struct Node* child, struct Node* new_parent)
{
    struct Node* last;
    struct Node* node;
    if (child != 0) {
        if (new_parent != 0) {
            child->parent = new_parent;
            last = new_parent->first_child;
            if (last == 0) {
                new_parent->first_child = child;
            } else {
                node = last->next_sibling;
                while (node != 0) {
                    last = node;
                    node = node->next_sibling;
                }
                last->next_sibling = child;
                child->prev_sibling = last;
            }
        } else {
            if (this->parent != 0)
                return 0;
            this->parent = child;
        }
    } else {
        return 0;
    }
    return 1;
}
}

namespace SceneTreeUnlink {
struct Node {
    struct Node* parent;
    struct Node* first_child;
    struct Node* prev_sibling;
    struct Node* next_sibling;

    int remove_tree_node(struct Node* node);
};

int Node::remove_tree_node(struct Node* node)
{
    if (node != 0) {
        if (node->first_child != 0)
            return 0;
        if (node->prev_sibling != 0) {
            node->prev_sibling->next_sibling = node->next_sibling;
        } else {
            if (node->parent != 0) {
                node->parent->first_child = node->next_sibling;
            } else {
                parent = 0;
            }
        }
        if (node->next_sibling != 0) {
            node->next_sibling->prev_sibling = node->prev_sibling;
        }
        node->prev_sibling = 0;
        node->next_sibling = 0;
        node->parent = 0;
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
    TreeNd* node;
    if (next)
        return next;
    node = parent;
    while (node) {
        if (node->next)
            return node->next;
        node = node->parent;
    }
    return 0;
}
