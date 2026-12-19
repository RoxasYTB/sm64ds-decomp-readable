#ifndef FMANAGER_C_H
#define FMANAGER_C_H

#include "game/framework/process_queue.h"

extern "C" {
extern int (*gBeforeCreateHook)(int actorID);
extern void (*gAfterDeleteHook)(int actorID);
}
namespace ProcessTree {
struct Thing;
}

class fManager_c {
public:
    enum LOOP_PROC_e { NONE, CONNECT, CREATE, EXECUTE, DELETE, DRAW };

    static void mainLoop();

    static ProcessTree::Thing m_connectManage;
    static ProcessList m_createManage;
    static ProcessList m_executeManage;
    static ProcessList m_drawManage;
    static ProcessList m_deleteManage;
    static LOOP_PROC_e m_nowLoopProc;
};

#endif
