#ifndef FBASE_C_H
#define FBASE_C_H

#define FBASE_PAUSE_CHILDREN 0x01
#define FBASE_PAUSED         0x02
#define FBASE_HIDE_CHILDREN  0x04
#define FBASE_HIDDEN         0x08
#define FBASE_STATE_PENDING  0
#define FBASE_STATE_ALIVE    1
#define FBASE_STATE_DYING    2

#define FBASE_PROCESS_SKIPPED  0
#define FBASE_PROCESS_NOT_DONE 1
#define FBASE_PROCESS_SUCCESS  2
#define FBASE_PROCESS_ERROR    3

#include "base_types.h"

#ifdef __cplusplus

#include "game/framework/process_tree_node.h"

#include "engine/heap/memory_api.h"
extern "C" mHeap::Heap_t* g_game_heap;

struct fBase_c {
    struct SceneTreeNode {
        SceneTreeNode* parent;
        SceneTreeNode* child;
        SceneTreeNode* prev;
        SceneTreeNode* next;
        fBase_c* owner;

        SceneTreeNode();
        void reset();
    };

    struct Coordinator {
        SceneTreeNode scene_node;
        FLiNdBaPrC behavior_node;
        FLiNdBaPrC render_node;

        Coordinator(fBase_c* owner_)
        {
            scene_node.owner = owner_;
            {
                FLiNdBaPrC* node = &behavior_node;
                node->prev = 0;
                node->next = 0;
                node->owner = owner_;
                node->current_priority = 0;
                node->next_priority = 0;
            }
            {
                FLiNdBaPrC* node = &render_node;
                node->prev = 0;
                node->next = 0;
                node->owner = owner_;
                node->current_priority = 0;
                node->next_priority = 0;
            }
        }

        void set_behavior_priority(u16 priority)
        {
            FLiNdBaPrC* node = &behavior_node;
            node->current_priority = priority;
            node->next_priority = priority;
        }

        void set_render_priority(u16 priority)
        {
            FLiNdBaPrC* node = &render_node;
            node->current_priority = priority;
            node->next_priority = priority;
        }
    };

    u32 unique_id;
    u32 create_param;
    u16 actor_id_value;
    u8 alive_state;
    u8 should_be_killed;

    u8 m_defer_execute;
    u8 m_defer_retry_create;
    u8 m_group_type;

    u8 pause_flags;
    Coordinator manager;

    void* lifecycle_state;
    void* heap;

    fBase_c();

    virtual s32 init_resources();
    virtual bool before_init_resources();
    virtual void after_init_resources(u32 vf_success);
    virtual s32 cleanup_resources();
    virtual int before_cleanup_resources();
    virtual void after_cleanup_resources(u32 vf_success);
    virtual s32 behavior();
    virtual int before_behavior();
    virtual void after_behavior(u32 vf_success);
    virtual s32 render();
    virtual int before_render();
    virtual void after_render(u32 vf_success);
    virtual void on_pending_destroy();
    virtual int create_fitted_heap(u32 size, u32 parent_heap);
    virtual int create_sized_heap(u32 size, u32 parent_heap);
    virtual bool on_heap_created();
    virtual ~fBase_c();

    typedef int (fBase_c::*process_function)();
    typedef bool (fBase_c::*before_process_function)();
    typedef void (fBase_c::*after_process_function)(u32);

    int process(process_function action, before_process_function before, after_process_function after);
    void mark_for_destruction();

    fBase_c* get_connect_parent();
    int connect_proc();
    int create_pack();
    int delete_pack();
    int execute_pack();
    int draw_pack();
    void run_create();
    int check_child_process_create_state();

    static void stage_create_args(int, void*, u32, int);
    static fBase_c* f_base_make(int, void*, u32, int);
    static fBase_c* create_child(u32, fBase_c*, u32, int);
    static int create_root(int, u32, int);

    static u32 m_root_unique_id;
    static u32 m_pending_create_param;
    static u16 m_pending_actor_id;
    static u8 m_pending_group_type;
    static void* m_pending_parent;

    static void* operator new(size_t);

    void operator delete(void* ptr)
    {
        Memory::deallocate(ptr, g_game_heap);
    }
};

#else

struct fBase_c {
    void** vtable;
    u32 unique_id;
    u32 create_param;
    u16 actor_id_value;
    u8 alive_state;
    u8 should_be_killed;
    u8 m_defer_execute;
    u8 m_defer_retry_create;
    u8 m_group_type;
    u8 pause_flags;
    u8 manager[0x34];
    void* lifecycle_state;
    void* heap;
};

#endif

typedef char FBaseCSizeMustBe0x50[sizeof(struct fBase_c) == 0x50 ? 1 : -1];

#endif
