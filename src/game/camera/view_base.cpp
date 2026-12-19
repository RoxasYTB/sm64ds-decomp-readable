#include "game/camera/view_base.h"

void CopyToViewMat(const Matrix4x3 *mat);

int gRunningKuppaScript;
u8 *gSavedKuppaScript;
void ClearKuppaScripts(void)
{
    gRunningKuppaScript = 0;
    gSavedKuppaScript = 0;
}

s32 dView_c::Render()
{
    CopyToViewMat(&viewMat);
    return 1;
}

void dView_c_EmitDeletingDestructor(dView_c *view)
{
    delete view;
}

void dView_c_EmitDestructor(dView_c *view)
{
    view->~dView_c();
}
