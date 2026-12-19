#ifndef DSMT_FIGURE_H
#define DSMT_FIGURE_H

#include "base_types.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx2d/sprite_group.h"
#include "engine/animation/bone_anim_file.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char g_particle_sprites_heap_name[];
extern const int g_figure_star_anim_slots[2][2];
extern const u16 g_figure_sub_screen_y_offsets[2];
extern int g_last_particle_index;
extern int g_particle_sprite_layout;
extern struct BCAFile* g_figure_star_anim_files[2][2];

#ifdef __cplusplus
}
#endif

Ov007Figure* figure_create(int index, int figure_index);
Ov007Figure* figure_get_shown(void);
int particle_sprites_update(void);
void particle_sprites_copy_affine(void);
void particle_sprites_create(void);
void particle_sprites_destroy(void);
void particle_sprites_init_affine(void);
void particle_sprites_project_particle(
        void* pos, unsigned short* out_x, unsigned short* out_y, int* out_scale
);
void particle_sprites_track_particles(void* system, Ov007SpriteGroup* grp);

#endif
