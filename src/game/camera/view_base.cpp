#include "game/camera/view_base.h"

void copy_to_view_mat(const Matrix4x3* mat);

int g_running_kuppa_script;
u8* g_saved_kuppa_script;
void clear_kuppa_scripts(void)
{
    g_running_kuppa_script = 0;
    g_saved_kuppa_script = 0;
}

s32 dView_c::render()
{
    copy_to_view_mat(&view_mat);
    return 1;
}

void d_view_c_emit_deleting_destructor(dView_c* view)
{
    delete view;
}

void d_view_c_emit_destructor(dView_c* view)
{
    view->~dView_c();
}
