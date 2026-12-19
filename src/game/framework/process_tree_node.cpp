#include "game/framework/process_tree_node.h"
#include "game/framework/process_root.h"

#pragma defer_codegen off

extern void *gExecutingProcessNode;

char sLoopProcNameDraw[8] = "DRAW";
char sLoopProcNameNull[8] = "NULL";
char sLoopProcNameDelete[8] = "DELETE";
char sLoopProcNameCreate[8] = "CREATE";
extern char sLoopProcNameExecute[8], sLoopProcNameConnect[8];

extern const char *const sLoopProcNames[6] = {
    sLoopProcNameNull, sLoopProcNameConnect, sLoopProcNameCreate, sLoopProcNameExecute, sLoopProcNameDelete, sLoopProcNameDraw,
};

namespace Absorb02043fdc {
struct ProcessListDescriptor {
    void *RunEachNode();
};
}

fLiNdBaPr_c::~fLiNdBaPr_c() {
    if (gExecutingProcessNode == this)
        gExecutingProcessNode = 0;
}

fLiNdBa_c::~fLiNdBa_c() {
    if (gExecutingProcessNode == this)
        gExecutingProcessNode = 0;
}

namespace ProcessTree {
struct Thing {
    fBase_c::SceneNode *head;
    fBase_c::ProcessFunction callback;

    Thing(fBase_c::ProcessFunction &p) {
        callback = p;
        head = 0;
    }
    int RunCallbacks();
};
}

extern fBase_c::ProcessFunction gConnectProcessFunction;
extern fBase_c::ProcessFunction gCreateProcessFunction, gExecuteProcessFunction, gDrawProcessFunction, gDeleteProcessFunction;

#include "game/framework/process_manager.h"

#define LIFECYCLE_CONTINUE 2

ProcessTree::Thing fManager_c::m_connectManage(gConnectProcessFunction);
ProcessList fManager_c::m_createManage(gCreateProcessFunction);
ProcessList fManager_c::m_executeManage(gExecuteProcessFunction);
ProcessList fManager_c::m_drawManage(gDrawProcessFunction);
ProcessList fManager_c::m_deleteManage(gDeleteProcessFunction);

void fManager_c::mainLoop() {
    m_nowLoopProc = DELETE;
    ((Absorb02043fdc::ProcessListDescriptor *)&m_deleteManage)->RunEachNode();
    m_nowLoopProc = CREATE;
    ((Absorb02043fdc::ProcessListDescriptor *)&m_createManage)->RunEachNode();
    m_nowLoopProc = EXECUTE;
    ((Absorb02043fdc::ProcessListDescriptor *)&m_executeManage)->RunEachNode();
    m_nowLoopProc = DRAW;
    ((Absorb02043fdc::ProcessListDescriptor *)&m_drawManage)->RunEachNode();
    m_nowLoopProc = CONNECT;
    m_connectManage.RunCallbacks();
    m_nowLoopProc = NONE;
}

const char *ProcessList::GetLoopProcName(int i) {
    return sLoopProcNames[i];
}

struct TreeNd {
    fBase_c::SceneNode *GetTreeNext();
};

namespace ProcessTree {
int Thing::RunCallbacks() {
    fBase_c::SceneNode *node;
    if (callback == 0)
        return 1;
    node = head;
    while (node) {
        fBase_c::SceneNode *next = ((TreeNd *)node)->GetTreeNext();
        (node->owner->*callback)();
        node = next;
    }
    return 1;
}
}

struct LifecycleSequence {
    virtual void v00();
    virtual void v04();
    virtual int v08(void *p);
    virtual void m3(void *p);

    s16 state;
    s16 idx;
    void **arr;
    int f0c;
    s16 f10;
    s16 f12;

    int RunEntries(int flag);
    int StepPending();
    void UndoStarted();
};

int LifecycleSequence::StepPending() {
    if (state == 1)
        state = RunEntries(0);
    if (state == 1)
        return 0;
    return 1;
}

int LifecycleSequence::RunEntries(int flag) {
    void **arr = this->arr;
    s16 i;

    if (arr == 0 || this->state == LIFECYCLE_CONTINUE)
        return LIFECYCLE_CONTINUE;

    i = this->idx;
    while (this->arr[this->idx] != 0) {
        this->state = this->v08(arr[i]);
        if (this->state != LIFECYCLE_CONTINUE)
            break;
        this->idx++;
        this->f12 = 0;
        if (flag == 0)
            break;
        i = this->idx;
        arr = this->arr;
    }
    return this->state;
}

void LifecycleSequence::UndoStarted() {
    if (arr == 0)
        return;
    if (state == 0)
        return;
    idx--;
    if (idx < 0)
        return;
    do {
        m3(arr[idx]);
        idx--;
    } while (idx >= 0);
}
