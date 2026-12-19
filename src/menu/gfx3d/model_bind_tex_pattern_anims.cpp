#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_pattern_anim_file.h"

void model_bind_tex_pattern_anims(Ov007Model *m, struct BTPFile **files, int n) {
    int i;

    m->num_tex_seq_anims = n;
    m->tex_seq_anims = files;
    m->tex_seq_anim = Ov007AnimPlayer::create();
    for (i = 0; i < n; i++) {
        if (m->tex_seq_anims[i])
            btp_bind_to_model(m->model->model_file, m->tex_seq_anims[i]);
    }
}
