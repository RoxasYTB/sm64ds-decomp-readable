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

struct fBaseActorInfo {
    fBase_c *(*classInit)();
    u16 behaviorPriority;
    u16 renderPriority;
};

namespace Absorb0203b3c0 {
struct Node {
    struct Node *f0;
    struct Node *f4;
    struct Node *f8;
    struct Node *fc;

    int RemoveTreeNode(Node *n);
};
}
namespace Absorb0203b438 {
struct N {
    struct N *f0;
    struct N *f4;
    struct N *f8;
    struct N *fc;

    int AddTreeNode(N *node, N *parent);
};
}
extern "C" {
extern int  LinkedList_Remove(void *list, void *node);
extern int  LinkedList_PushFront(void *list, void *node);
extern int  LinkedList_PushBack(void *list, void *node);
}

extern "C" {
extern int  LinkedList_InsertAfter(void *l, void *n, void *p);
}

void *gExecutingProcessNode;
extern fBaseActorInfo **gActorInfoTable;

u8 fBase_c::m_tmpCtGroupType;
u8 gBaseCreationState;
u16 gCurrentSpawnID;
u16 fBase_c::m_tmpCtProfName;
extern "C" {
int (*gBeforeCreateHook)(int actorID);
void (*gAfterDeleteHook)(int actorID);
}
u32 fBase_c::m_tmpCtParam;
void *fBase_c::m_tmpCtConnectParent;

struct LifecycleSequence {
    int StepPending();
    void UndoStarted();
};

static inline int IsPendingState(u32 state) {
    return state == FBASE_STATE_PENDING;
}
static inline int IsAliveState(u32 state) {
    return state == FBASE_STATE_ALIVE;
}
static inline int IsDyingState(u32 state) {
    return state == FBASE_STATE_DYING;
}
static inline int IsNowLoopProc(int value) {
    return fManager_c::m_nowLoopProc == value;
}
static inline int PriorityChanged(fLiNdBaPr_c *node) {
    return node->nextPriority != node->currentPriority;
}
static inline int OwnerUniqueIDDiffers(fLiNdBa_c *node, unsigned int id) {
    return node->owner->uniqueID != id;
}
static inline int OwnerActorIDDiffers(fLiNdBa_c *node, unsigned int id) {
    return node->owner->actorID != id;
}

namespace Absorb0204405c {
struct N {
    struct N *prev;
    struct N *next;
    int pad8;
    unsigned short c;

    unsigned short GetPriority() const {
        return c;
    }
};
struct L {
    struct N *head;
    struct N *tail;

    int InsertByPriority(void *nodep);
};
}

int Absorb0204405c::L::InsertByPriority(void *nodep) {
    Absorb0204405c::L *l = (Absorb0204405c::L *)this;
    Absorb0204405c::N *n = (Absorb0204405c::N *)nodep;
    Absorb0204405c::N *node;
    Absorb0204405c::N *next;
    node = l->head;
    if (n == 0)
        return 0;
    if (node == 0)
        return LinkedList_PushBack(l, n);
    if (node->GetPriority() > n->GetPriority())
        return LinkedList_InsertAfter(l, n, 0);
    while ((next = node->next) != 0 && next->GetPriority() <= n->GetPriority())
        node = next;
    return LinkedList_InsertAfter(l, n, node);
}

namespace Absorb02043fdc {
typedef int (fBase_c::*ProcessCallback)();

struct ProcessListDescriptor {
    fLiNdBaPr_c *head;
    fLiNdBaPr_c *tail;
    ProcessCallback callback;

    void *RunEachNode();
};

void *ProcessListDescriptor::RunEachNode() {
    fLiNdBaPr_c *node;
    if (callback == 0)
        return (void *)1;
    node = head;
    while (node != 0) {
        fLiNdBaPr_c *next;
        gExecutingProcessNode = node;
        next = node->next;
        (node->owner->*callback)();
        node = next;
    }
    gExecutingProcessNode = node;
    return (void *)1;
}
}

struct ActorList {
    fLiNdBa_c *first;
    fLiNdBa_c *last;

    fLiNdBa_c *FindByUniqueID(unsigned int key);
    fLiNdBa_c *FindNextByActorID(unsigned int key, fLiNdBa_c *after);
};

fLiNdBa_c *ActorList::FindByUniqueID(unsigned int key) {
    fLiNdBa_c *node = first;
    while (node != 0) {
        if (!OwnerUniqueIDDiffers(node, key))
            return node;
        node = node->next;
    }
    return 0;
}

fLiNdBa_c *ActorList::FindNextByActorID(unsigned int key, fLiNdBa_c *after) {
    fLiNdBa_c *node = after ? after->next : first;
    while (node != 0) {
        if (!OwnerActorIDDiffers(node, key))
            return node;
        node = node->next;
    }
    return 0;
}

fBase_c::fBase_c() : manager(this)
{
    uniqueID = m_rootUniqueID;
    m_rootUniqueID++;
    param1 = m_tmpCtParam;
    actorID = m_tmpCtProfName;
    mGroupType = m_tmpCtGroupType;

    ((Absorb0203b438::N *)&fManager_c::m_connectManage)
        ->AddTreeNode((Absorb0203b438::N *)&manager.sceneNode,
                        (Absorb0203b438::N *)m_tmpCtConnectParent);

    fBaseActorInfo *info = gActorInfoTable[actorID];
    manager.SetBehaviorPriority(info->behaviorPriority);
    manager.SetRenderPriority(info->renderPriority);

    fBase_c *parent = getConnectParent();
    if (parent != 0) {
        if ((parent->pauseFlags & FBASE_PAUSE_CHILDREN) || (parent->pauseFlags & FBASE_PAUSED))
            pauseFlags |= FBASE_PAUSED;
        if ((parent->pauseFlags & FBASE_HIDE_CHILDREN) || (parent->pauseFlags & FBASE_HIDDEN))
            pauseFlags |= FBASE_HIDDEN;
    }
}

fBase_c::~fBase_c()
{
}

int fBase_c::Process(ProcessFunction action, BeforeProcessFunction before,
                     AfterProcessFunction after)
{
    int result = (this->*before)();
    u32 status;
    if (result != 0) {
        result = (this->*action)();
        if (result == -1) status = FBASE_PROCESS_ERROR;
        else if (result == 1) status = FBASE_PROCESS_SUCCESS;
        else status = FBASE_PROCESS_NOT_DONE;
    } else {
        status = FBASE_PROCESS_SKIPPED;
    }
    (this->*after)(status);
    return result;
}

int fBase_c::InitResources()
{
    return 1;
}

bool fBase_c::BeforeInitResources()
{
    return 1;
}

void fBase_c::AfterInitResources(u32 vfSuccess)
{
    if (vfSuccess != FBASE_PROCESS_SUCCESS)
        return;
    LinkedList_Remove(&fManager_c::m_createManage, &manager.behaviorNode);
    if (IsNowLoopProc(fManager_c::EXECUTE)) {
        mDeferExecute = 1;
        return;
    }
    ((Absorb0204405c::L *)&fManager_c::m_executeManage)->InsertByPriority(&manager.behaviorNode);
    ((Absorb0204405c::L *)&fManager_c::m_drawManage)->InsertByPriority(&manager.renderNode);
    aliveState = FBASE_STATE_ALIVE;
}

s32 fBase_c::CleanupResources()
{
    return 1;
}

int fBase_c::BeforeCleanupResources()
{
    if ((lifecycleState != 0 && ((LifecycleSequence *)lifecycleState)->StepPending() == 0) ||
        manager.sceneNode.child != 0)
        return 0;
    return 1;
}

void fBase_c::AfterCleanupResources(u32 vfSuccess)
{
    if (vfSuccess != FBASE_PROCESS_SUCCESS)
        return;
    ((Absorb0203b3c0::Node *)&fManager_c::m_connectManage)
        ->RemoveTreeNode((Absorb0203b3c0::Node *)&manager.sceneNode);
    LinkedList_Remove(&fManager_c::m_deleteManage, &manager.behaviorNode);
    if (heap)
        ((Heap *)heap)->_Destroy();
    if (lifecycleState)
        ((LifecycleSequence *)lifecycleState)->UndoStarted();
    this->~fBase_c();
    Memory::Deallocate(this, GAME_HEAP_PTR);
}

s32 fBase_c::Behavior()
{
    return 1;
}

int fBase_c::BeforeBehavior()
{
    if (shouldBeKilled != 0 || (pauseFlags & FBASE_PAUSED) != 0)
        return 0;
    return 1;
}

void fBase_c::AfterBehavior(u32 vfSuccess)
{
}

s32 fBase_c::Render()
{
    return 1;
}

int fBase_c::BeforeRender()
{
    if (shouldBeKilled != 0 || (pauseFlags & FBASE_HIDDEN) != 0)
        return 0;
    return 1;
}

void fBase_c::AfterRender(u32 vfSuccess)
{
}

void fBase_c::OnPendingDestroy()
{
}

int fBase_c::connectProc() {
    if (shouldBeKilled != 0) {
        fBase_c::SceneNode *it;
        shouldBeKilled = 0;
        if (IsAliveState(aliveState)) {
            LinkedList_Remove(&fManager_c::m_executeManage, &manager.behaviorNode);
            LinkedList_Remove(&fManager_c::m_drawManage, &manager.renderNode);
        } else {
            LinkedList_Remove(&fManager_c::m_createManage, &manager.behaviorNode);
        }
        LinkedList_PushFront(&fManager_c::m_deleteManage, &manager.behaviorNode);
        aliveState = FBASE_STATE_DYING;
        for (it = manager.sceneNode.child; it != 0; it = it->next) {
            it->owner->MarkForDestruction();
        }
    } else {
        u32 state;
        fBase_c *other = getConnectParent();
        if (other != 0) {
            if ((other->pauseFlags & FBASE_PAUSE_CHILDREN) || (other->pauseFlags & FBASE_PAUSED))
                pauseFlags |= FBASE_PAUSED;
            else if (pauseFlags & FBASE_PAUSED)
                pauseFlags &= ~FBASE_PAUSED;
            if ((other->pauseFlags & FBASE_HIDE_CHILDREN) || (other->pauseFlags & FBASE_HIDDEN))
                pauseFlags |= FBASE_HIDDEN;
            else if (pauseFlags & FBASE_HIDDEN)
                pauseFlags &= ~FBASE_HIDDEN;
        }
        state = aliveState;
        if (IsAliveState(state)) {
            {
                fLiNdBaPr_c *n = (&manager.behaviorNode);
                if (PriorityChanged(n)) {
                    fLiNdBaPr_c *m;
                    LinkedList_Remove(&fManager_c::m_executeManage, &manager.behaviorNode);
                    m = (&manager.behaviorNode);
                    m->currentPriority = m->nextPriority;
                    ((Absorb0204405c::L *)&fManager_c::m_executeManage)->InsertByPriority(m);
                }
            }
            {
                fLiNdBaPr_c *n = (&manager.renderNode);
                if (PriorityChanged(n)) {
                    fLiNdBaPr_c *m;
                    LinkedList_Remove(&fManager_c::m_drawManage, &manager.renderNode);
                    m = (&manager.renderNode);
                    m->currentPriority = m->nextPriority;
                    ((Absorb0204405c::L *)&fManager_c::m_drawManage)->InsertByPriority(m);
                }
            }
        } else if (!IsDyingState(state)) {
            if (mDeferRetryCreate != 0) {
                mDeferRetryCreate = 0;
                LinkedList_PushBack(&fManager_c::m_createManage, &manager.behaviorNode);
            } else if (mDeferExecute != 0) {
                mDeferExecute = 0;
                ((Absorb0204405c::L *)&fManager_c::m_executeManage)
                    ->InsertByPriority(&manager.behaviorNode);
                ((Absorb0204405c::L *)&fManager_c::m_drawManage)
                    ->InsertByPriority(&manager.renderNode);
                aliveState = FBASE_STATE_ALIVE;
            }
        }
    }
    return 1;
}

void fBase_c::MarkForDestruction()
{
    if (shouldBeKilled != 0)
        return;
    if (IsDyingState(aliveState))
        return;
    shouldBeKilled = 1;
    OnPendingDestroy();
}

fBase_c *fBase_c::getConnectParent() {
    fBase_c::SceneNode *parent = manager.sceneNode.parent;
    if (parent)
        return parent->owner;
    return 0;
}

int fBase_c::Virtual34(u32 a, u32 b)
{
    void *h = 0;
    u32 avail;

    if (heap != 0)
        return 1;

    if (a != 0) {
        h = Heap::InitializeSolidHeapAsDefault(a, (Heap *)b, BASE_HEAP_ALIGN);
        if (h != 0) {
            u32 flagA = (u32)((Heap *)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
            if (flagA != 0)
                Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            int res = OnHeapCreated();
            u32 okA;
            if (flagA != 0) {
                okA = res;
            } else {
                void *allocRes = Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
                okA = (allocRes != 0) ? res : 0;
            }
            Heap::RestoreFromTemporary();
            if (okA == 0) {
                ((Heap *)h)->_Destroy();
                h = 0;
            } else {
                u32 topA = ((Heap *)h)->heapSize;
                avail = topA - ((Heap *)h)->MaxAllocationUnitSize();
                avail = (avail + BASE_HEAP_ALIGN_MASK) & ~BASE_HEAP_ALIGN_MASK;
                if (a == avail) {
                    ((Heap *)h)->ResizeToFit();
                    heap = h;
                    return 1;
                }
            }
        }
    }

    if (h == 0) {
        h = Heap::InitializeSolidHeapAsDefault((u32)-1, (Heap *)b, BASE_HEAP_ALIGN);
        u32 flagB = (u32)((Heap *)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
        if (flagB != 0)
            Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
        a = OnHeapCreated();
        if (flagB == 0) {
            void *allocRes2 = Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            if (allocRes2 == 0)
                a = 0;
        }
        Heap::RestoreFromTemporary();
        if (a == 0) {
            ((Heap *)h)->_Destroy();
            MarkForDestruction();
            return 0;
        }
        u32 topB = ((Heap *)h)->heapSize;
        avail = topB - ((Heap *)h)->MaxAllocationUnitSize();
        avail = (avail + BASE_HEAP_ALIGN_MASK) & ~BASE_HEAP_ALIGN_MASK;
    }

    if (h != 0) {
        u32 topH = ((Heap *)h)->heapSize;
        void *h2 = 0;
        u32 availInH = topH - ((Heap *)h)->MaxAllocationUnitSize();
        u32 needed = ((availInH + BASE_HEAP_UNIT_MASK) & ~BASE_HEAP_UNIT_MASK) + BASE_HEAP_HEADER_SIZE;
        if (needed < ((Heap *)b)->MaxAllocationUnitSize()) {
            h2 = Heap::InitializeSolidHeapAsDefault(avail, (Heap *)b, BASE_HEAP_ALIGN);
        }
        if (h2 != 0) {
            if ((u32)h2 < (u32)h) {
                ((Heap *)h)->_Destroy();
                h = 0;
                int res3 = OnHeapCreated();
                u32 okC = res3;
                Heap::RestoreFromTemporary();
                if (okC == 0) {
                    ((Heap *)h2)->_Destroy();
                    h2 = h;
                }
            } else {
                Heap::RestoreFromTemporary();
                ((Heap *)h2)->_Destroy();
                h2 = 0;
            }
        }
        if (h2 != 0) {
            ((Heap *)h2)->ResizeToFit();
            heap = h2;
            return 1;
        }
        if (h != 0) {
            ((Heap *)h)->ResizeToFit();
            heap = h;
            return 1;
        }
    }

    MarkForDestruction();
    return 0;
}

int fBase_c::Virtual38(u32 a, u32 b)
{
    if (heap != 0)
        return 1;
    if (a != 0) {
        void *h = Heap::InitializeSolidHeapAsDefault(a, (Heap *)b, BASE_HEAP_ALIGN);
        if (h != 0) {
            int ok;
            int flag = (int)((Heap *)h)->heapStart & BASE_HEAP_ODD_ALIGN_BIT;
            if (flag != 0)
                Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0);
            ok = OnHeapCreated();
            if (flag == 0) {
                if (Memory::Allocate(BASE_HEAP_PROBE_SIZE, BASE_HEAP_PROBE_ALIGN, 0) == 0)
                    ok = 0;
            }
            ((Heap *)h)->MaxAllocationUnitSize();
            Heap::RestoreFromTemporary();
            if (ok == 0) {
                ((Heap *)h)->_Destroy();
            } else {
                heap = h;
                return 1;
            }
        }
    }
    MarkForDestruction();
    return 0;
}

bool fBase_c::OnHeapCreated()
{
    return 1;
}

void *fBase_c::operator new(size_t size) {
    void *p = Memory::Allocate(size, -4, GAME_HEAP_PTR);
    if (!p)
        return 0;
    memset(p, 0, size);
    return p;
}

void fBase_c::runCreate() {
    createPack();
    if (shouldBeKilled != 0)
        return;
    if (mDeferExecute != 0)
        return;
    if (!IsPendingState(aliveState))
        return;
    if (IsNowLoopProc(fManager_c::CREATE)) {
        mDeferRetryCreate = 1;
        return;
    }
    LinkedList_PushBack(&fManager_c::m_createManage, &manager.behaviorNode);
}

typedef struct {
    u32 offset;
    u32 adjust;
} FBaseSlot;
u32 fBase_c::m_rootUniqueID = 1;
FBaseSlot sBeforeRenderSlot = {0x28, 1};
FBaseSlot sBeforeCleanupResourcesSlot = {0x10, 1};
FBaseSlot sAfterCleanupResourcesSlot = {0x14, 1};
FBaseSlot sCleanupResourcesSlot = {0x0c, 1};
FBaseSlot sAfterInitResourcesSlot = {0x08, 1};
FBaseSlot sAfterRenderSlot = {0x2c, 1};
FBaseSlot sBehaviorSlot = {0x18, 1};
FBaseSlot sBeforeBehaviorSlot = {0x1c, 1};
FBaseSlot sAfterBehaviorSlot = {0x20, 1};
FBaseSlot sInitResourcesSlot = {0x00, 1};
FBaseSlot sBeforeInitResourcesSlot = {0x04, 1};
FBaseSlot sRenderSlot = {0x24, 1};
extern void RunAfterDeleteHook(int actorID);
extern int RunBeforeCreateHook(int actorID);

int fBase_c::createPack() {
    return Process((fBase_c::ProcessFunction &)sInitResourcesSlot,
                   (fBase_c::BeforeProcessFunction &)sBeforeInitResourcesSlot,
                   (fBase_c::AfterProcessFunction &)sAfterInitResourcesSlot);
}

int fBase_c::deletePack() {
    unsigned short id = actorID;
    int r = Process((fBase_c::ProcessFunction &)sCleanupResourcesSlot,
                    (fBase_c::BeforeProcessFunction &)sBeforeCleanupResourcesSlot,
                    (fBase_c::AfterProcessFunction &)sAfterCleanupResourcesSlot);
    if (r == 1)
        RunAfterDeleteHook(id);
    return r;
}

int fBase_c::executePack() {
    return Process((fBase_c::ProcessFunction &)sBehaviorSlot,
                   (fBase_c::BeforeProcessFunction &)sBeforeBehaviorSlot,
                   (fBase_c::AfterProcessFunction &)sAfterBehaviorSlot);
}

int fBase_c::drawPack() {
    return Process((fBase_c::ProcessFunction &)sRenderSlot,
                   (fBase_c::BeforeProcessFunction &)sBeforeRenderSlot,
                   (fBase_c::AfterProcessFunction &)sAfterRenderSlot);
}

struct TreeNd {
    TreeNd *parent;
    TreeNd *child;
    TreeNd *prev;
    TreeNd *next;
    fBase_c *owner;

    TreeNd *GetTreeNext();
    TreeNd *GetTreeNextNotChild();
};

int fBase_c::checkChildProcessCreateState() {
    fBase_c::SceneNode *base = &manager.sceneNode;
    fBase_c::SceneNode *end = (fBase_c::SceneNode *)((TreeNd *)base)->GetTreeNextNotChild();
    fBase_c::SceneNode *node = base->child;
    int uncreated;
    while (node != 0 && node != end) {
        uncreated = !node->owner->aliveState;
        if (uncreated != 0)
            return 1;
        node = (fBase_c::SceneNode *)((TreeNd *)node)->GetTreeNext();
    }
    return 0;
}

void fBase_c::setTmpCtData(int actorID, void *parentNode, u32 param1, int groupType) {
    m_tmpCtParam = param1;
    m_tmpCtProfName = actorID;
    m_tmpCtGroupType = groupType;
    m_tmpCtConnectParent = parentNode;
}

#define BASE_CREATE_IDLE         0
#define BASE_CREATE_HOOK         2
#define BASE_CREATE_STAGING      3
#define BASE_CREATE_CONSTRUCTING 4
#define BASE_CREATE_RUNNING      5
#define NO_SPAWN_ID              0xffff

fBase_c *fBase_c::fBase_make(int actorID, void *parentNode, u32 param1, int groupType) {
    fBase_c *actor;
    gCurrentSpawnID = (u16)actorID;
    gBaseCreationState = BASE_CREATE_HOOK;
    if (RunBeforeCreateHook(actorID) == FBASE_PROCESS_ERROR)
        return 0;
    gBaseCreationState = BASE_CREATE_STAGING;
    setTmpCtData(actorID, parentNode, param1, groupType);
    gBaseCreationState = BASE_CREATE_CONSTRUCTING;
    actor = gActorInfoTable[actorID]->classInit();
    if (actor == 0) {
        gBaseCreationState = BASE_CREATE_IDLE;
        gCurrentSpawnID = NO_SPAWN_ID;
        return 0;
    }
    gBaseCreationState = BASE_CREATE_RUNNING;
    actor->runCreate();
    gBaseCreationState = BASE_CREATE_IDLE;
    gCurrentSpawnID = NO_SPAWN_ID;
    return actor;
}

int RunBeforeCreateHook(int actorID) {
    if (gBeforeCreateHook == 0)
        return FBASE_PROCESS_SUCCESS;
    return gBeforeCreateHook(actorID);
}

void RunAfterDeleteHook(int actorID) {
    if (gAfterDeleteHook)
        gAfterDeleteHook(actorID);
}

fBase_c *fBase_c::createChild(u32 actorID, fBase_c *parent, u32 param1, int groupType) {
    if (parent == 0)
        return 0;
    return fBase_make(actorID, &parent->manager.sceneNode, param1, groupType);
}

int fBase_c::createRoot(int actorID, u32 param1, int groupType) {
    return (int)fBase_make(actorID, 0, param1, groupType);
}
