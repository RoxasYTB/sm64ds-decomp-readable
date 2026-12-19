#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void model_bind_bone_anims(MenuModel* model, struct BCAFile** files, int n)
{
    model->num_bone_anims = n;
    model->bone_anims = files;
    model->bone_anim = MenuAnimPlayer::create();
}
