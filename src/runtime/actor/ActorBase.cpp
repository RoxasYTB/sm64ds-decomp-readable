//cpp
/* leftovers:
 * - Source order stays highest address first. Reordering moves the run.
 * - The native destructor owns both process-list node lifetimes. The
 *   existing preparation path rebiases its vptr references to ROM slot arrays.
 * - Native InitResources emits the class metadata. The manifest verifies
 *   and externalizes it to the existing canonical ROM storage.
 * - decl_common.h stays out. Its spellings of these list heads
 *   disagree with the calls in this file.
 * - Heap locals stay void*, cast to Heap at each use. Virtual34 and
 *   Virtual38 test bit 4 of heapStart (+4: an arena that does not start
 *   on a 0x20 boundary gets a 0x10-byte pad allocation) and read
 *   heapSize (+8) less MaxAllocationUnitSize as the bytes in use. Older
 *   notes called these the flags word and the heap top; Heap.h's
 *   constructor evidence names them.
 * - func_0203* and data_020a4b* keep their linker names. They are
 *   the list operations and the four global list heads.
 *
 * fBase_c, the root of the actor hierarchy. arm9 .text
 * Below runCreate sit the four Process
 * wrappers, the child-creation check d_scene.cpp polls, and the create
 * entry fBase_make with its hooks and the two creation calls
 * ActorDerived.cpp makes. The run has NSMBW's f_base.cpp layout, and the
 * address-named members took that file's names where the bodies match:
 * connectProc, getConnectParent, runCreate, createPack, deletePack,
 * executePack, drawPack, checkChildProcessCreateState, setTmpCtData,
 * fBase_make, createChild and createRoot.
 */
#include "fBase_c.h"
#include "fManager_c.h"
#include "Heap.h"
#include "Memory.h"
#include "msl/string.h"

#define BASE_HEAP_ALIGN          0x20 /* the third argument of InitializeSolidHeapAsDefault; also the rounding of the heap size */
#define BASE_HEAP_ALIGN_MASK     (BASE_HEAP_ALIGN - 1)
#define BASE_HEAP_ODD_ALIGN_BIT  0x10 /* heapStart bit 4: the start sits 16 bytes off a 32-byte boundary, so a probe block is allocated first */
#define BASE_HEAP_PROBE_SIZE     0x10 /* the probe allocation made after OnHeapCreated, to check there is room left */
#define BASE_HEAP_PROBE_ALIGN    4
#define BASE_HEAP_UNIT_MASK      15   /* the largest allocation is rounded to 16 bytes */
#define BASE_HEAP_HEADER_SIZE    0x30 /* added to the rounded size to get the heap the actor needs */

struct fBaseActorInfo {
    fBase_c *(*classInit)();
    u16 behaviorPriority;
    u16 renderPriority;
};

/* Keep the list-head and pointer signatures used here local: decl_common.h
 * gives incompatible integer declarations for some of these symbols. */

/* Intrusive-list operations on the four global list heads below. All four take
   (list head, node); the legacy files spelled the heads `int`, `char` and
   `int[]` in different files and passed `&x` or `x` accordingly. Unified on the
   array spelling, so every call site passes the bare name and every reloc is
   the same addend-0 reference it always was. */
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

/* The create-path state: the four fBase_c temp-ctor statics,
   the scene-installed create hooks (gBeforeCreateHook, gAfterDeleteHook), the
   create entry's progress (gBaseCreationState) and its profile id
   (gCurrentSpawnID), and the executing process node (gExecutingProcessNode). */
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

/* Heap's methods and fields come from include/Heap.h. The heap locals stay
   `void *` (and are cast at each use): Virtual34 and Virtual38 read its
   heapStart and heapSize through those casts. include/Heap.h itself
   declares InitializeSolidHeapAsDefault as returning `void *`.
   Memory::Allocate and Memory::Deallocate come from include/Memory.h;
   GAME_HEAP_PTR, the actor heap they are handed, comes from
   include/fBase_c.h, which needs it for its inline operator delete. */

/* aliveState is 0 before the actor joins the lists, 1 while it is alive
 * in them and 2 once it is dying; fManager_c::m_nowLoopProc is the frame
 * loop's phase.
 * These int-returning predicates are what make the ROM materialize 0/1
 * before testing it. */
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

/* List helpers keep address-named C entries. The sorting and process-list
 * descriptors retain local views; actor lookups use real actor-owned nodes. */

namespace Absorb0204405c {
struct N {
    struct N *prev;
    struct N *next;
    int pad8;
    unsigned short c;

    /* Read through this getter, the insert loop loads n's priority again
       on every pass, as the cartridge does (#821 r79; it replaced a
       volatile c). */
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

/* Process lists hold real actor-owned nodes. Each descriptor's callback is
 * an fBase_c member (the four Process wrappers below fBase_c::runCreate); all four
 * return int, which this traversal discards. Save the next node before
 * invoking a callback that may unlink its owner. */
namespace Absorb02043fdc {
typedef int (fBase_c::*ProcessCallback)();

/* Local descriptor name is inferred from the list primitives and frame loop. */
struct ProcessListDescriptor {
    fLiNdBaPr_c *head;       // 0x0
    fLiNdBaPr_c *tail;       // 0x4
    ProcessCallback callback; // 0x8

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

/* The global actor list's first word is the head pointer. &list.first is the
   list object, so these are ActorList methods. The same struct is declared in
   d_actor.cpp, which owns the object. */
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

/* Manager destruction tears down renderNode before behaviorNode. The compiler
 * emits D2, D0, D1 in ROM order; the existing class operator delete returns
 * the object to the actor heap for D0. */
fBase_c::~fBase_c()
{
}

/* Run the guard, then the action when allowed, and always notify the after hook. */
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

/* vtable slot 0. Default initialization succeeds without loading resources.
 * This key function emits metadata checked against canonical ROM storage. */
int fBase_c::InitResources()
{
    return 1;
}

/* vtable slot 1. Allow initialization by default. */
bool fBase_c::BeforeInitResources()
{
    return 1;
}

/* vtable slot 2. Only acts on VS_SUCCESS (2): unlink from the pending list,
 * then either flag the actor as deferred (while the execute loop runs) or
 * link it into both the behaviour and render lists and mark it alive. */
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

/* vtable slot 3. Default cleanup succeeds without releasing resources. */
s32 fBase_c::CleanupResources()
{
    return 1;
}

/* vtable slot 4. Wait for pending lifecycle work and remaining scene children. */
int fBase_c::BeforeCleanupResources()
{
    if ((lifecycleState != 0 && ((LifecycleSequence *)lifecycleState)->StepPending() == 0) ||
        manager.sceneNode.child != 0)
        return 0;
    return 1;
}

/* On success, unlink the actor, release its heap and pending lifecycle work,
 * then call the virtual complete-object destructor (slot 16) and deallocate.
 * This function is enrolled with the rest of the production TU. */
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
    this->~fBase_c();   /* vtable+0x40 = slot 16 = D1 */
    Memory::Deallocate(this, GAME_HEAP_PTR);
}

/* vtable slot 6. The default update succeeds without doing any work. */
s32 fBase_c::Behavior()
{
    return 1;
}

/* vtable slot 7. Skips the tick once the actor is marked for death, or when
 * bit 1 of the spawn-flag byte is set. */
int fBase_c::BeforeBehavior()
{
    if (shouldBeKilled != 0 || (pauseFlags & FBASE_PAUSED) != 0)
        return 0;
    return 1;
}

/* vtable slot 8. Base does nothing; leaf classes override. */
void fBase_c::AfterBehavior(u32 vfSuccess)
{
}

/* vtable slot 9. The default render succeeds without drawing anything. */
s32 fBase_c::Render()
{
    return 1;
}

/* vtable slot 10. The render twin of BeforeBehavior, on bit 3 instead of 1. */
int fBase_c::BeforeRender()
{
    if (shouldBeKilled != 0 || (pauseFlags & FBASE_HIDDEN) != 0)
        return 0;
    return 1;
}

/* vtable slot 11. Base does nothing; leaf classes override. */
void fBase_c::AfterRender(u32 vfSuccess)
{
}

/* vtable slot 12 (vtable+0x30), fired by MarkForDestruction. Base does
 * nothing; leaf classes override to release or notify. */
void fBase_c::OnPendingDestroy()
{
}

/* Reconcile list membership, inherited pause flags and pending destruction.
 * Scene children link through SceneNode::next, and each node names its
 * actor owner. The process tree calls this through the ProcessFunction
 * constant gConnectProcessFunction, with every process in r0. NSMBW's connectProc
 * has the same three arms: a delete request, the parent's pause flags,
 * then a changed priority or a deferred create/execute. */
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

/* Non-virtual. Idempotent, and a no-op once the actor is already dying;
 * otherwise sets the flag and fires slot 12. */
void fBase_c::MarkForDestruction()
{
    if (shouldBeKilled != 0)
        return;
    if (IsDyingState(aliveState))
        return;
    shouldBeKilled = 1;
    OnPendingDestroy();   /* vtable+0x30 = slot 12 */
}

/* Return the parent scene node's actor, or null at the root. */
fBase_c *fBase_c::getConnectParent() {
    fBase_c::SceneNode *parent = manager.sceneNode.parent;
    if (parent)
        return parent->owner;
    return 0;
}

/* vtable slot 13 (vtable+0x34). Builds the actor's dedicated heap. Tries the
 * requested size first, then an unbounded solid heap, then a right-sized
 * retry, calling OnHeapCreated (slot 15) inside each attempt and marking the
 * actor for destruction if none of them works.
 *
 * `this->v15()` in the legacy shadow is slot 15, which the real class names
 * OnHeapCreated -- so this now reads as the virtual it is. The heap's
 * heapStart and heapSize are read as in the Heap note above. */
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

/* vtable slot 14 (vtable+0x38). The short form of Virtual34: one attempt, no
 * right-sizing retry.
 *
 * Heap is reached through include/Heap.h's real methods, the same
 * non-virtual direct calls Virtual34 makes. */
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

/* vtable slot 15 (vtable+0x3c), fired by Virtual34/Virtual38 once the actor's
 * heap exists. The default hook accepts the heap. */
bool fBase_c::OnHeapCreated()
{
    return 1;
}

/* Actor-heap allocation, cleared before construction. Every `new` of a
 * process class lands here. */
void *fBase_c::operator new(size_t size) {
    void *p = Memory::Allocate(size, -4, GAME_HEAP_PTR); // a negative alignment takes the block from the end of the heap, 4-byte aligned
    if (!p)
        return 0;
    memset(p, 0, size);
    return p;
}

/* ROM ordinal 0 -- the run's backward neighbour, absorbed (reverse
 * emission puts the lowest address last). Body as recovered. */

/* fBase_make calls this on each new process. Same test order as NSMBW's
 * runCreate: not delete-requested, not deferred, still creating; then flag
 * a retry while the create loop runs (m_nowLoopProc == CREATE), or queue it on
 * the create list. */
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

/* The four Process wrappers below fBase_c::runCreate. Each runs Process with one
 * triple of fBase_c member-function pointers from .data; the triples are
 * ROM-owned constants defined below. The wrappers are fBase_c members:
 * the process lists call them through the ProcessFunction constants
 * gCreateProcessFunction, f50, f48 and f68. Each triple's vtable offsets pick one
 * do/before/after group (0/4/8, 0xc/0x10/0x14, 0x18/0x1c/0x20,
 * 0x24/0x28/0x2c), so the wrappers are NSMBW's createPack, deletePack,
 * executePack and drawPack. */

/* MWCC stores a virtual member pointer as (vtable offset, adjustment 1).
   A typed &fBase_c::Method is copied from a pool at startup, so these are
   the two words themselves and the calls cast them back. */
typedef struct {
    u32 offset;
    u32 adjust;
} FBaseSlot;
u32 fBase_c::m_rootUniqueID = 1;
FBaseSlot sBeforeRenderSlot = {0x28, 1}; /* BeforeRender */
FBaseSlot sBeforeCleanupResourcesSlot = {0x10, 1}; /* BeforeCleanupResources */
FBaseSlot sAfterCleanupResourcesSlot = {0x14, 1}; /* AfterCleanupResources */
FBaseSlot sCleanupResourcesSlot = {0x0c, 1}; /* CleanupResources */
FBaseSlot sAfterInitResourcesSlot = {0x08, 1}; /* AfterInitResources */
FBaseSlot sAfterRenderSlot = {0x2c, 1}; /* AfterRender */
FBaseSlot sBehaviorSlot = {0x18, 1}; /* Behavior */
FBaseSlot sBeforeBehaviorSlot = {0x1c, 1}; /* BeforeBehavior */
FBaseSlot sAfterBehaviorSlot = {0x20, 1}; /* AfterBehavior */
FBaseSlot sInitResourcesSlot = {0x00, 1}; /* InitResources */
FBaseSlot sBeforeInitResourcesSlot = {0x04, 1}; /* BeforeInitResources */
FBaseSlot sRenderSlot = {0x24, 1}; /* Render */
/* Defined below; the calls are emitted first. */
extern void RunAfterDeleteHook(int actorID);
extern int RunBeforeCreateHook(int actorID);

int fBase_c::createPack() {
    return Process((fBase_c::ProcessFunction &)sInitResourcesSlot,
                   (fBase_c::BeforeProcessFunction &)sBeforeInitResourcesSlot,
                   (fBase_c::AfterProcessFunction &)sAfterInitResourcesSlot);
}

int fBase_c::deletePack() {
    /* The actor ID is read before Process runs and handed to the
     * RunAfterDeleteHook hook on a result of 1. */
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

/* Scene-tree walk: GetTreeNext steps to the first child or, failing
   that, to GetTreeNextNotChild's next node outside the subtree, which is also
   where the walk ends. */
struct TreeNd {
    TreeNd *parent;
    TreeNd *child;
    TreeNd *prev;
    TreeNd *next;
    fBase_c *owner;

    TreeNd *GetTreeNext();
    TreeNd *GetTreeNextNotChild();
};

/* Is any descendant still uncreated (aliveState 0)? d_scene.cpp waits on
   this before it moves on. */
int fBase_c::checkChildProcessCreateState() {
    fBase_c::SceneNode *base = &manager.sceneNode;
    fBase_c::SceneNode *end = (fBase_c::SceneNode *)((TreeNd *)base)->GetTreeNextNotChild();
    fBase_c::SceneNode *node = base->child;
    int uncreated;
    while (node != 0 && node != end) {
        /* Materialized as 0/1 before the test, as the ROM does. */
        uncreated = !node->owner->aliveState;
        if (uncreated != 0)
            return 1;
        node = (fBase_c::SceneNode *)((TreeNd *)node)->GetTreeNext();
    }
    return 0;
}

/* Stage the arguments fBase_c::fBase_c reads while the factory runs, in
   NSMBW's setTmpCtData store order (param, profile, group type, parent). */
void fBase_c::setTmpCtData(int actorID, void *parentNode, u32 param1, int groupType) {
    m_tmpCtParam = param1;
    m_tmpCtProfName = actorID;
    m_tmpCtGroupType = groupType;
    m_tmpCtConnectParent = parentNode;
}

/* The create entry: ask the scene's hook, stage the constructor's
   arguments, run the profile's factory, then link the new process. NSMBW's
   fBase_make has the same core (setTmpCtData, classInit, runCreate on a
   built process); the scene hook and the gBaseCreationState progress steps are
   this game's own. */
/* gBaseCreationState: how far fBase_make got (the crash screen prints it). */
#define BASE_CREATE_IDLE         0
#define BASE_CREATE_HOOK         2 /* asking the scene's hook */
#define BASE_CREATE_STAGING      3
#define BASE_CREATE_CONSTRUCTING 4 /* the profile's classInit */
#define BASE_CREATE_RUNNING      5 /* runCreate */
#define NO_SPAWN_ID              0xffff /* gCurrentSpawnID */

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

/* Create a child of parent; none without a parent. */
fBase_c *fBase_c::createChild(u32 actorID, fBase_c *parent, u32 param1, int groupType) {
    if (parent == 0)
        return 0;
    return fBase_make(actorID, &parent->manager.sceneNode, param1, groupType);
}

/* Create a process at the root of the scene tree. */
int fBase_c::createRoot(int actorID, u32 param1, int groupType) {
    return (int)fBase_make(actorID, 0, param1, groupType);
}
