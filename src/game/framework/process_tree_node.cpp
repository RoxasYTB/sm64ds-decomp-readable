#include "game/framework/process_tree_node.h"
#include "game/framework/process_root.h"

#pragma defer_codegen off

extern void* g_executing_process_node;

char s_loop_proc_name_draw[8] = "DRAW";
char s_loop_proc_name_null[8] = "NULL";
char s_loop_proc_name_delete[8] = "DELETE";
char s_loop_proc_name_create[8] = "CREATE";
extern char s_loop_proc_name_execute[8], s_loop_proc_name_connect[8];

extern const char* const s_loop_proc_names[6] = {
    s_loop_proc_name_null,    s_loop_proc_name_connect, s_loop_proc_name_create,
    s_loop_proc_name_execute, s_loop_proc_name_delete,  s_loop_proc_name_draw,
};

namespace ProcessList {
struct ProcessListDescriptor {
    void* run_each_node();
};
}

FLiNdBaPrC::~FLiNdBaPrC()
{
    if (g_executing_process_node == this)
        g_executing_process_node = 0;
}

FLiNdBaC::~FLiNdBaC()
{
    if (g_executing_process_node == this)
        g_executing_process_node = 0;
}

namespace ProcessTree {
struct CallbackList {
    fBase_c::SceneTreeNode* head;
    fBase_c::process_function callback;

    CallbackList(fBase_c::process_function& p)
    {
        callback = p;
        head = 0;
    }
    int run_callbacks();
};
}

extern fBase_c::process_function g_connect_process_function;
extern fBase_c::process_function g_create_process_function, g_execute_process_function,
        g_draw_process_function, g_delete_process_function;

#include "game/framework/process_manager.h"

#define LIFECYCLE_CONTINUE 2

ProcessTree::CallbackList FManagerC::m_connect_manage(g_connect_process_function);
ProcessChain FManagerC::m_create_manage(g_create_process_function);
ProcessChain FManagerC::m_execute_manage(g_execute_process_function);
ProcessChain FManagerC::m_draw_manage(g_draw_process_function);
ProcessChain FManagerC::m_delete_manage(g_delete_process_function);

void FManagerC::main_loop()
{
    m_now_loop_proc = DELETE;
    ((ProcessList::ProcessListDescriptor*)&m_delete_manage)->run_each_node();
    m_now_loop_proc = CREATE;
    ((ProcessList::ProcessListDescriptor*)&m_create_manage)->run_each_node();
    m_now_loop_proc = EXECUTE;
    ((ProcessList::ProcessListDescriptor*)&m_execute_manage)->run_each_node();
    m_now_loop_proc = DRAW;
    ((ProcessList::ProcessListDescriptor*)&m_draw_manage)->run_each_node();
    m_now_loop_proc = CONNECT;
    m_connect_manage.run_callbacks();
    m_now_loop_proc = NONE;
}

const char* ProcessChain::get_loop_proc_name(int index)
{
    return s_loop_proc_names[index];
}

struct TreeNd {
    fBase_c::SceneTreeNode* get_tree_next();
};

namespace ProcessTree {
int CallbackList::run_callbacks()
{
    fBase_c::SceneTreeNode* node;
    if (callback == 0)
        return 1;
    node = head;
    while (node) {
        fBase_c::SceneTreeNode* next = ((TreeNd*)node)->get_tree_next();
        (node->owner->*callback)();
        node = next;
    }
    return 1;
}
}

struct LifecycleSequence {
    virtual void unused_slot_a();
    virtual void unused_slot_b();
    virtual int run_entry(void* p);
    virtual void undo_entry(void* p);

    s16 state;
    s16 idx;
    void** arr;
    int pad_0c;
    s16 pad_10;
    s16 frames_in_entry;

    int run_entries(int run_all);
    int step_pending();
    void undo_started();
};

int LifecycleSequence::step_pending()
{
    if (state == 1)
        state = run_entries(0);
    if (state == 1)
        return 0;
    return 1;
}

int LifecycleSequence::run_entries(int run_all)
{
    void** arr = this->arr;
    s16 index;

    if (arr == 0 || this->state == LIFECYCLE_CONTINUE)
        return LIFECYCLE_CONTINUE;

    index = this->idx;
    while (this->arr[this->idx] != 0) {
        this->state = this->run_entry(arr[index]);
        if (this->state != LIFECYCLE_CONTINUE)
            break;
        this->idx++;
        this->frames_in_entry = 0;
        if (run_all == 0)
            break;
        index = this->idx;
        arr = this->arr;
    }
    return this->state;
}

void LifecycleSequence::undo_started()
{
    if (arr == 0)
        return;
    if (state == 0)
        return;
    idx--;
    if (idx < 0)
        return;
    do {
        undo_entry(arr[idx]);
        idx--;
    } while (idx >= 0);
}
