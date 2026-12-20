#ifndef FMANAGER_C_H
#define FMANAGER_C_H

#include "game/framework/process_queue.h"

extern "C" {
extern int (*g_before_create_hook)(int actor_id_value);
extern void (*g_after_delete_hook)(int actor_id_value);
}
namespace ProcessTree {
struct CallbackList;
}

class FManagerC {
public:
    enum LOOPPROCE {
        NONE,
        CONNECT,
        CREATE,
        EXECUTE,
        DELETE,
        DRAW
    };

    static void main_loop();

    static ProcessTree::CallbackList m_connect_manage;
    static ProcessChain m_create_manage;
    static ProcessChain m_execute_manage;
    static ProcessChain m_draw_manage;
    static ProcessChain m_delete_manage;
    static LOOPPROCE m_now_loop_proc;
};

#endif
