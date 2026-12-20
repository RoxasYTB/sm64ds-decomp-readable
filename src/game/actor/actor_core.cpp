#include "game/framework/process_root.h"
#include "game/framework/process_manager.h"
#include "engine/heap/heap_core.h"
#include "engine/heap/memory_api.h"
#include "msl/msl_string.h"

#define BASE_HEAP_ALIGN          0x20
#define BASE_HEAP_ALIGN_MASK     (BASE_HEAP_ALIGN - 1)
#define BASE_HEAP_ODD_ALIGN_BIT  0x10
#define BASE_HEAP_PROBE_SIZE     0x10
#define BASE_HEAP_PROBE_ALIGN    4
#define BASE_HEAP_UNIT_MASK      15
#define BASE_HEAP_HEADER_SIZE    0x30

struct FBaseActorInfo {
    fBase_c* (*class_init)();
    u16 behavior_priority;
    u16 render_priority;
};

namespace SceneTreeUnlink {
struct Node {
    struct Node* parent;
    struct Node* first_child;
    struct Node* prev_sibling;
    struct Node* next_sibling;

    int remove_tree_node(Node* node);
};
}
namespace SceneTreeLink {
struct Node {
    struct Node* parent;
    struct Node* first_child;
    struct Node* prev_sibling;
    struct Node* next_sibling;

    int add_tree_node(Node* node, Node* parent);
};
}
extern "C" {
extern int linked_list_remove(void* list, void* node);
extern int linked_list_push_front(void* list, void* node);
extern int linked_list_push_back(void* list, void* node);
}

extern "C" {
extern int linked_list_insert_after(void* l, void* n, void* p);
}

void* g_executing_process_node;
extern FBaseActorInfo** g_actor_info_table;

u8 fBase_c::m_pending_group_type;
u8 g_base_creation_state;
u16 g_current_spawn_id;
u16 fBase_c::m_pending_actor_id;
extern "C" {
int (*g_before_create_hook)(int actor_id_value);
void (*g_after_delete_hook)(int actor_id_value);
}
u32 fBase_c::m_pending_create_param;
void* fBase_c::m_pending_parent;

struct LifecycleSequence {
    int step_pending();
    void undo_started();
};

static inline int is_pending_state(u32 state)
{
    return state == FBASE_STATE_PENDING;
}
static inline int is_alive_state(u32 state)
{
    return state == FBASE_STATE_ALIVE;
}
static inline int is_dying_state(u32 state)
{
    return state == FBASE_STATE_DYING;
}
static inline int is_now_loop_proc(int value)
{
    return FManagerC::m_now_loop_proc == value;
}
static inline int priority_changed(FLiNdBaPrC* node)
{
    return node->next_priority != node->current_priority;
}
static inline int owner_unique_id_differs(FLiNdBaC* node, unsigned int id)
{
    return node->owner->unique_id != id;
}
static inline int owner_actor_id_differs(FLiNdBaC* node, unsigned int id)
{
    return node->owner->actor_id_value != id;
}

namespace PriorityList {
struct Node {
    struct Node* prev;
    struct Node* next;
    int pad_8;
    unsigned short priority;

    unsigned short get_priority() const
    {
        return priority;
    }
};
struct List {
    struct Node* head;
    struct Node* tail;

    int insert_by_priority(void* nodep);
};
}

int PriorityList::List::insert_by_priority(void* nodep)
{
    PriorityList::List* l = (PriorityList::List*)this;
    PriorityList::Node* n = (PriorityList::Node*)nodep;
    PriorityList::Node* node;
    PriorityList::Node* next;
    node = l->head;
    if (n == 0)
        return 0;
    if (node == 0)
        return linked_list_push_back(l, n);
    if (node->get_priority() > n->get_priority())
        return linked_list_insert_after(l, n, 0);
    while ((next = node->next) != 0 && next->get_priority() <= n->get_priority())
        node = next;
    return linked_list_insert_after(l, n, node);
}

namespace ProcessList {
typedef int (fBase_c::*process_callback)();

struct ProcessListDescriptor {
    FLiNdBaPrC* head;
    FLiNdBaPrC* tail;
    process_callback callback;

    void* run_each_node();
};

void* ProcessListDescriptor::run_each_node()
{
    FLiNdBaPrC* node;
    if (callback == 0)
        return (void*)1;
    node = head;
    while (node != 0) {
        FLiNdBaPrC* next;
        g_executing_process_node = node;
        next = node->next;
        (node->owner->*callback)();
        node = next;
    }
    g_executing_process_node = node;
    return (void*)1;
}
}

struct ActorList {
    FLiNdBaC* first;
    FLiNdBaC* last;

    FLiNdBaC* find_by_unique_id(unsigned int key);
    FLiNdBaC* find_next_by_actor_id(unsigned int key, FLiNdBaC* after);
};

FLiNdBaC* ActorList::find_by_unique_id(unsigned int key)
{
    FLiNdBaC* node = first;
    while (node != 0) {
        if (!owner_unique_id_differs(node, key))
            return node;
        node = node->next;
    }
    return 0;
}

FLiNdBaC* ActorList::find_next_by_actor_id(unsigned int key, FLiNdBaC* after)
{
    FLiNdBaC* node = after ? after->next : first;
    while (node != 0) {
        if (!owner_actor_id_differs(node, key))
            return node;
        node = node->next;
    }
    return 0;
}

fBase_c::fBase_c()
    : manager(this)
{
    unique_id = m_root_unique_id;
    m_root_unique_id++;
    create_param = m_pending_create_param;
    actor_id_value = m_pending_actor_id;
    m_group_type = m_pending_group_type;

    ((SceneTreeLink::Node*)&FManagerC::m_connect_manage)
            ->add_tree_node(
                    (SceneTreeLink::Node*)&manager.scene_node, (SceneTreeLink::Node*)m_pending_parent
            );

    FBaseActorInfo* info = g_actor_info_table[actor_id_value];
    manager.set_behavior_priority(info->behavior_priority);
    manager.set_render_priority(info->render_priority);

    fBase_c* parent = get_connect_parent();
    if (parent != 0) {
        if ((parent->pause_flags & FBASE_PAUSE_CHILDREN) || (parent->pause_flags & FBASE_PAUSED))
            pause_flags |= FBASE_PAUSED;
        if ((parent->pause_flags & FBASE_HIDE_CHILDREN) || (parent->pause_flags & FBASE_HIDDEN))
            pause_flags |= FBASE_HIDDEN;
    }
}

fBase_c::~fBase_c()
{ }

int fBase_c::process(process_function action, before_process_function before, after_process_function after)
{
    int result = (this->*before)();
    u32 status;
    if (result != 0) {
        result = (this->*action)();
        if (result == -1)
            status = FBASE_PROCESS_ERROR;
        else if (result == 1)
            status = FBASE_PROCESS_SUCCESS;
        else
            status = FBASE_PROCESS_NOT_DONE;
    } else {
        status = FBASE_PROCESS_SKIPPED;
    }
    (this->*after)(status);
    return result;
}

int fBase_c::init_resources()
{
    return 1;
}

bool fBase_c::before_init_resources()
{
    return 1;
}

void fBase_c::after_init_resources(u32 vf_success)
{
    if (vf_success != FBASE_PROCESS_SUCCESS)
        return;
    linked_list_remove(&FManagerC::m_create_manage, &manager.behavior_node);
    if (is_now_loop_proc(FManagerC::EXECUTE)) {
        m_defer_execute = 1;
        return;
    }
    ((PriorityList::List*)&FManagerC::m_execute_manage)->insert_by_priority(&manager.behavior_node);
    ((PriorityList::List*)&FManagerC::m_draw_manage)->insert_by_priority(&manager.render_node);
    alive_state = FBASE_STATE_ALIVE;
}

s32 fBase_c::cleanup_resources()
{
    return 1;
}

int fBase_c::before_cleanup_resources()
{
    if ((lifecycle_state != 0 && ((LifecycleSequence*)lifecycle_state)->step_pending() == 0)
        || manager.scene_node.child != 0)
        return 0;
    return 1;
}

void fBase_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success != FBASE_PROCESS_SUCCESS)
        return;
    ((SceneTreeUnlink::Node*)&FManagerC::m_connect_manage)
            ->remove_tree_node((SceneTreeUnlink::Node*)&manager.scene_node);
    linked_list_remove(&FManagerC::m_delete_manage, &manager.behavior_node);
    if (heap)
        ((HeapBase*)heap)->do_destroy();
    if (lifecycle_state)
        ((LifecycleSequence*)lifecycle_state)->undo_started();
    this->~fBase_c();
    Memory::deallocate(this, g_game_heap);
}

s32 fBase_c::behavior()
{
    return 1;
}

int fBase_c::before_behavior()
{
    if (should_be_killed != 0 || (pause_flags & FBASE_PAUSED) != 0)
        return 0;
    return 1;
}

void fBase_c::after_behavior(u32 vf_success)
{ }

s32 fBase_c::render()
{
    return 1;
}

int fBase_c::before_render()
{
    if (should_be_killed != 0 || (pause_flags & FBASE_HIDDEN) != 0)
        return 0;
    return 1;
}

void fBase_c::after_render(u32 vf_success)
{ }

void fBase_c::on_pending_destroy()
{ }

int fBase_c::connect_proc()
{
    if (should_be_killed != 0) {
        fBase_c::SceneTreeNode* it;
        should_be_killed = 0;
        if (is_alive_state(alive_state)) {
            linked_list_remove(&FManagerC::m_execute_manage, &manager.behavior_node);
            linked_list_remove(&FManagerC::m_draw_manage, &manager.render_node);
        } else {
            linked_list_remove(&FManagerC::m_create_manage, &manager.behavior_node);
        }
        linked_list_push_front(&FManagerC::m_delete_manage, &manager.behavior_node);
        alive_state = FBASE_STATE_DYING;
        for (it = manager.scene_node.child; it != 0; it = it->next) {
            it->owner->mark_for_destruction();
        }
    } else {
        u32 state;
        fBase_c* other = get_connect_parent();
        if (other != 0) {
            if ((other->pause_flags & FBASE_PAUSE_CHILDREN) || (other->pause_flags & FBASE_PAUSED))
                pause_flags |= FBASE_PAUSED;
            else if (pause_flags & FBASE_PAUSED)
                pause_flags &= ~FBASE_PAUSED;
            if ((other->pause_flags & FBASE_HIDE_CHILDREN) || (other->pause_flags & FBASE_HIDDEN))
                pause_flags |= FBASE_HIDDEN;
            else if (pause_flags & FBASE_HIDDEN)
                pause_flags &= ~FBASE_HIDDEN;
        }
        state = alive_state;
        if (is_alive_state(state)) {
            {
                FLiNdBaPrC* n = (&manager.behavior_node);
                if (priority_changed(n)) {
                    FLiNdBaPrC* m;
                    linked_list_remove(&FManagerC::m_execute_manage, &manager.behavior_node);
                    m = (&manager.behavior_node);
                    m->current_priority = m->next_priority;
                    ((PriorityList::List*)&FManagerC::m_execute_manage)->insert_by_priority(m);
                }
            }
            {
                FLiNdBaPrC* n = (&manager.render_node);
                if (priority_changed(n)) {
                    FLiNdBaPrC* m;
                    linked_list_remove(&FManagerC::m_draw_manage, &manager.render_node);
                    m = (&manager.render_node);
                    m->current_priority = m->next_priority;
                    ((PriorityList::List*)&FManagerC::m_draw_manage)->insert_by_priority(m);
                }
            }
        } else if (!is_dying_state(state)) {
            if (m_defer_retry_create != 0) {
                m_defer_retry_create = 0;
                linked_list_push_back(&FManagerC::m_create_manage, &manager.behavior_node);
            } else if (m_defer_execute != 0) {
                m_defer_execute = 0;
                ((PriorityList::List*)&FManagerC::m_execute_manage)
                        ->insert_by_priority(&manager.behavior_node);
                ((PriorityList::List*)&FManagerC::m_draw_manage)->insert_by_priority(&manager.render_node);
                alive_state = FBASE_STATE_ALIVE;
            }
        }
    }
    return 1;
}

void fBase_c::mark_for_destruction()
{
    if (should_be_killed != 0)
        return;
    if (is_dying_state(alive_state))
        return;
    should_be_killed = 1;
    on_pending_destroy();
}

fBase_c* fBase_c::get_connect_parent()
{
    fBase_c::SceneTreeNode* parent = manager.scene_node.parent;
    if (parent)
        return parent->owner;
    return 0;
}

int fBase_c::create_fitted_heap(u32 size, u32 parent_heap)
{
    void* h = 0;
    u32 avail;

    if (heap != 0)
        return 1;

    if (size != 0) {
        h = HeapBase::initialize_solid_heap_as_default(size, (HeapBase*)parent_heap, BASE_HEAP_ALIGN);
        if (h != 0) {
            u32 flag_a = (u32)((HeapBase*)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
            if (flag_a != 0)
                Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            int res = on_heap_created();
            u32 ok_a;
            if (flag_a != 0) {
                ok_a = res;
            } else {
                void* alloc_res = Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
                ok_a = (alloc_res != 0) ? res : 0;
            }
            HeapBase::restore_from_temporary();
            if (ok_a == 0) {
                ((HeapBase*)h)->do_destroy();
                h = 0;
            } else {
                u32 top_a = ((HeapBase*)h)->heap_size;
                avail = top_a - ((HeapBase*)h)->max_allocation_unit_size();
                avail = (avail + BASE_HEAP_ALIGN_MASK) & ~BASE_HEAP_ALIGN_MASK;
                if (size == avail) {
                    ((HeapBase*)h)->resize_to_fit();
                    heap = h;
                    return 1;
                }
            }
        }
    }

    if (h == 0) {
        h = HeapBase::initialize_solid_heap_as_default((u32)-1, (HeapBase*)parent_heap, BASE_HEAP_ALIGN);
        u32 flag_b = (u32)((HeapBase*)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
        if (flag_b != 0)
            Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
        size = on_heap_created();
        if (flag_b == 0) {
            void* alloc_res2 = Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            if (alloc_res2 == 0)
                size = 0;
        }
        HeapBase::restore_from_temporary();
        if (size == 0) {
            ((HeapBase*)h)->do_destroy();
            mark_for_destruction();
            return 0;
        }
        u32 top_b = ((HeapBase*)h)->heap_size;
        avail = top_b - ((HeapBase*)h)->max_allocation_unit_size();
        avail = (avail + BASE_HEAP_ALIGN_MASK) & ~BASE_HEAP_ALIGN_MASK;
    }

    if (h != 0) {
        u32 top_h = ((HeapBase*)h)->heap_size;
        void* h2 = 0;
        u32 avail_in_h = top_h - ((HeapBase*)h)->max_allocation_unit_size();
        u32 needed = ((avail_in_h + BASE_HEAP_UNIT_MASK) & ~BASE_HEAP_UNIT_MASK) + BASE_HEAP_HEADER_SIZE;
        if (needed < ((HeapBase*)parent_heap)->max_allocation_unit_size()) {
            h2 = HeapBase::initialize_solid_heap_as_default(avail, (HeapBase*)parent_heap, BASE_HEAP_ALIGN);
        }
        if (h2 != 0) {
            if ((u32)h2 < (u32)h) {
                ((HeapBase*)h)->do_destroy();
                h = 0;
                int res3 = on_heap_created();
                u32 ok_c = res3;
                HeapBase::restore_from_temporary();
                if (ok_c == 0) {
                    ((HeapBase*)h2)->do_destroy();
                    h2 = h;
                }
            } else {
                HeapBase::restore_from_temporary();
                ((HeapBase*)h2)->do_destroy();
                h2 = 0;
            }
        }
        if (h2 != 0) {
            ((HeapBase*)h2)->resize_to_fit();
            heap = h2;
            return 1;
        }
        if (h != 0) {
            ((HeapBase*)h)->resize_to_fit();
            heap = h;
            return 1;
        }
    }

    mark_for_destruction();
    return 0;
}

int fBase_c::create_sized_heap(u32 size, u32 parent_heap)
{
    if (heap != 0)
        return 1;
    if (size != 0) {
        void* h = HeapBase::initialize_solid_heap_as_default(size, (HeapBase*)parent_heap, BASE_HEAP_ALIGN);
        if (h != 0) {
            int ok;
            int flag = (int)((HeapBase*)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
            if (flag != 0)
                Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            ok = on_heap_created();
            if (flag == 0) {
                if (Memory::allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0) == 0)
                    ok = 0;
            }
            ((HeapBase*)h)->max_allocation_unit_size();
            HeapBase::restore_from_temporary();
            if (ok == 0) {
                ((HeapBase*)h)->do_destroy();
            } else {
                heap = h;
                return 1;
            }
        }
    }
    mark_for_destruction();
    return 0;
}

bool fBase_c::on_heap_created()
{
    return 1;
}

void* fBase_c::operator new(size_t size)
{
    void* p = Memory::allocate(size, -4, g_game_heap);
    if (!p)
        return 0;
    memset(p, 0, size);
    return p;
}

void fBase_c::run_create()
{
    create_pack();
    if (should_be_killed != 0)
        return;
    if (m_defer_execute != 0)
        return;
    if (!is_pending_state(alive_state))
        return;
    if (is_now_loop_proc(FManagerC::CREATE)) {
        m_defer_retry_create = 1;
        return;
    }
    linked_list_push_back(&FManagerC::m_create_manage, &manager.behavior_node);
}

typedef struct {
    u32 offset;
    u32 adjust;
} f_base_slot;
u32 fBase_c::m_root_unique_id = 1;
f_base_slot s_before_render_slot = { 0x28, 1 };
f_base_slot s_before_cleanup_resources_slot = { 0x10, 1 };
f_base_slot s_after_cleanup_resources_slot = { 0x14, 1 };
f_base_slot s_cleanup_resources_slot = { 0x0c, 1 };
f_base_slot s_after_init_resources_slot = { 0x08, 1 };
f_base_slot s_after_render_slot = { 0x2c, 1 };
f_base_slot s_behavior_slot = { 0x18, 1 };
f_base_slot s_before_behavior_slot = { 0x1c, 1 };
f_base_slot s_after_behavior_slot = { 0x20, 1 };
f_base_slot s_init_resources_slot = { 0x00, 1 };
f_base_slot s_before_init_resources_slot = { 0x04, 1 };
f_base_slot s_render_slot = { 0x24, 1 };
extern void run_after_delete_hook(int actor_id_value);
extern int run_before_create_hook(int actor_id_value);

int fBase_c::create_pack()
{
    return process(
            (fBase_c::process_function&)s_init_resources_slot,
            (fBase_c::before_process_function&)s_before_init_resources_slot,
            (fBase_c::after_process_function&)s_after_init_resources_slot
    );
}

int fBase_c::delete_pack()
{
    unsigned short id = actor_id_value;
    int r = process(
            (fBase_c::process_function&)s_cleanup_resources_slot,
            (fBase_c::before_process_function&)s_before_cleanup_resources_slot,
            (fBase_c::after_process_function&)s_after_cleanup_resources_slot
    );
    if (r == 1)
        run_after_delete_hook(id);
    return r;
}

int fBase_c::execute_pack()
{
    return process(
            (fBase_c::process_function&)s_behavior_slot,
            (fBase_c::before_process_function&)s_before_behavior_slot,
            (fBase_c::after_process_function&)s_after_behavior_slot
    );
}

int fBase_c::draw_pack()
{
    return process(
            (fBase_c::process_function&)s_render_slot,
            (fBase_c::before_process_function&)s_before_render_slot,
            (fBase_c::after_process_function&)s_after_render_slot
    );
}

struct TreeNd {
    TreeNd* parent;
    TreeNd* child;
    TreeNd* prev;
    TreeNd* next;
    fBase_c* owner;

    TreeNd* get_tree_next();
    TreeNd* get_tree_next_not_child();
};

int fBase_c::check_child_process_create_state()
{
    fBase_c::SceneTreeNode* base = &manager.scene_node;
    fBase_c::SceneTreeNode* end = (fBase_c::SceneTreeNode*)((TreeNd*)base)->get_tree_next_not_child();
    fBase_c::SceneTreeNode* node = base->child;
    int uncreated;
    while (node != 0 && node != end) {
        uncreated = !node->owner->alive_state;
        if (uncreated != 0)
            return 1;
        node = (fBase_c::SceneTreeNode*)((TreeNd*)node)->get_tree_next();
    }
    return 0;
}

void fBase_c::stage_create_args(int actor_id_value, void* parent_node, u32 create_param, int group_type)
{
    m_pending_create_param = create_param;
    m_pending_actor_id = actor_id_value;
    m_pending_group_type = group_type;
    m_pending_parent = parent_node;
}

#define BASE_CREATE_IDLE         0
#define BASE_CREATE_HOOK         2
#define BASE_CREATE_STAGING      3
#define BASE_CREATE_CONSTRUCTING 4
#define BASE_CREATE_RUNNING      5
#define NO_SPAWN_ID              0xffff

fBase_c* fBase_c::f_base_make(int actor_id_value, void* parent_node, u32 create_param, int group_type)
{
    fBase_c* actor;
    g_current_spawn_id = (u16)actor_id_value;
    g_base_creation_state = BASE_CREATE_HOOK;
    if (run_before_create_hook(actor_id_value) == FBASE_PROCESS_ERROR)
        return 0;
    g_base_creation_state = BASE_CREATE_STAGING;
    stage_create_args(actor_id_value, parent_node, create_param, group_type);
    g_base_creation_state = BASE_CREATE_CONSTRUCTING;
    actor = g_actor_info_table[actor_id_value]->class_init();
    if (actor == 0) {
        g_base_creation_state = BASE_CREATE_IDLE;
        g_current_spawn_id = NO_SPAWN_ID;
        return 0;
    }
    g_base_creation_state = BASE_CREATE_RUNNING;
    actor->run_create();
    g_base_creation_state = BASE_CREATE_IDLE;
    g_current_spawn_id = NO_SPAWN_ID;
    return actor;
}

int run_before_create_hook(int actor_id_value)
{
    if (g_before_create_hook == 0)
        return FBASE_PROCESS_SUCCESS;
    return g_before_create_hook(actor_id_value);
}

void run_after_delete_hook(int actor_id_value)
{
    if (g_after_delete_hook)
        g_after_delete_hook(actor_id_value);
}

fBase_c* fBase_c::create_child(u32 actor_id_value, fBase_c* parent, u32 create_param, int group_type)
{
    if (parent == 0)
        return 0;
    return f_base_make(actor_id_value, &parent->manager.scene_node, create_param, group_type);
}

int fBase_c::create_root(int actor_id_value, u32 create_param, int group_type)
{
    return (int)f_base_make(actor_id_value, 0, create_param, group_type);
}
