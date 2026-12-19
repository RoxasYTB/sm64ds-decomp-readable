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
extern "C" mHeap::Heap_t *GAME_HEAP_PTR;

struct fBase_c {
    struct SceneNode {
        SceneNode *parent;
        SceneNode *child;
        SceneNode *prev;
        SceneNode *next;
        fBase_c *owner;

        SceneNode();
        void Reset();
    };

    struct Manager {
        SceneNode sceneNode;
        fLiNdBaPr_c behaviorNode;
        fLiNdBaPr_c renderNode;

        Manager(fBase_c *owner_)
        {
            sceneNode.owner = owner_;
            {
                fLiNdBaPr_c *node = &behaviorNode;
                node->prev = 0;
                node->next = 0;
                node->owner = owner_;
                node->currentPriority = 0;
                node->nextPriority = 0;
            }
            {
                fLiNdBaPr_c *node = &renderNode;
                node->prev = 0;
                node->next = 0;
                node->owner = owner_;
                node->currentPriority = 0;
                node->nextPriority = 0;
            }
        }

        void SetBehaviorPriority(u16 priority)
        {
            fLiNdBaPr_c *node = &behaviorNode;
            node->currentPriority = priority;
            node->nextPriority = priority;
        }

        void SetRenderPriority(u16 priority)
        {
            fLiNdBaPr_c *node = &renderNode;
            node->currentPriority = priority;
            node->nextPriority = priority;
        }
    };

    u32 uniqueID;
    u32 param1;
    u16 actorID;
    u8  aliveState;
    u8  shouldBeKilled;

    u8 mDeferExecute;
    u8 mDeferRetryCreate;
    u8 mGroupType;

    u8  pauseFlags;
    Manager manager;

    void *lifecycleState;
    void *heap;

    fBase_c();

    virtual s32  InitResources();
    virtual bool BeforeInitResources();
    virtual void AfterInitResources(u32 vfSuccess);
    virtual s32  CleanupResources();
    virtual int  BeforeCleanupResources();
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual s32  Behavior();
    virtual int  BeforeBehavior();
    virtual void AfterBehavior(u32 vfSuccess);
    virtual s32  Render();
    virtual int  BeforeRender();
    virtual void AfterRender(u32 vfSuccess);
    virtual void OnPendingDestroy();
    virtual int  Virtual34(u32 a, u32 b);
    virtual int  Virtual38(u32 a, u32 b);
    virtual bool OnHeapCreated();
    virtual ~fBase_c();

    typedef int (fBase_c::*ProcessFunction)();
    typedef bool (fBase_c::*BeforeProcessFunction)();
    typedef void (fBase_c::*AfterProcessFunction)(u32);

    int Process(ProcessFunction action, BeforeProcessFunction before,
                AfterProcessFunction after);
    void MarkForDestruction();

    fBase_c *getConnectParent();
    int connectProc();
    int createPack();
    int deletePack();
    int executePack();
    int drawPack();
    void runCreate();
    int checkChildProcessCreateState();

    static void setTmpCtData(int, void *, u32, int);
    static fBase_c *fBase_make(int, void *, u32, int);
    static fBase_c *createChild(u32, fBase_c *, u32, int);
    static int createRoot(int, u32, int);

    static u32 m_rootUniqueID;
    static u32 m_tmpCtParam;
    static u16 m_tmpCtProfName;
    static u8 m_tmpCtGroupType;
    static void *m_tmpCtConnectParent;

    static void *operator new(size_t);

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }
};

#else

struct fBase_c {
    void **vtable;
    u32 uniqueID;
    u32 param1;
    u16 actorID;
    u8  aliveState;
    u8  shouldBeKilled;
    u8 mDeferExecute;
    u8 mDeferRetryCreate;
    u8 mGroupType;
    u8  pauseFlags;
    u8  manager[0x34];
    void *lifecycleState;
    void *heap;
};

#endif

typedef char fBase_c_size_must_be_0x50[sizeof(struct fBase_c) == 0x50 ? 1 : -1];

#endif
