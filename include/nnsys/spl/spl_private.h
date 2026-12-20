#ifndef PRIVATE_SPL_INTERNAL_H
#define PRIVATE_SPL_INTERNAL_H

#include "game/game_common.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/fx/fx_matrix43.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_vector.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/mi/mi_memory_ops.h"
#include "nnsys/spl/spl_particle_layout.h"
#include "base_types.h"

struct SplAlphaView {
    char pad0[0x40];
    u16 visibility;
};

typedef struct SplNode {
    struct SplNode* next;
    struct SplNode* prev;
} SplNode;

typedef struct SplList {
    SplNode* head;
    int count;
} SplList;

typedef struct SplSystemListView {
    u8 pad_00[0x10];
    SplList children;
    SplParticleDef* m_definition;
} SplSystemListView;

struct SplTextureParam {
    u32 fmt : 4;
    u32 tex_size_s : 4;
    u32 tex_size_t : 4;
    u32 repeat : 2;
    u32 flip : 2;
    u32 color0 : 1;
};

struct SplTexture {
    int f0;
    u32 texAddr;
    u32 pltAddr;
    struct SplTextureParam param;
    u16 width;
    u16 height;
};

extern u32 gSPLRandomState;

struct SplColorAnim {
    u16 start_color;
    u16 endColor;
    u8 stop1;
    u8 stop2;
    u8 stop3;
    u8 pad_byte_07;
    union {
        u16 all;
        struct {
            u16 randomStartColor : 1;
            u16 loop : 1;
            u16 interpolate : 1;
            u16 : 13;
        };
    } flags;
};

struct SplTexAnim {
    u8 textures[8];
    union {
        u32 all;
        struct {
            u32 frameCount : 8;
            u32 step : 8;
            u32 randomizeInit : 1;
            u32 loop : 1;
            u32 : 14;
        };
    } param;
};

extern VecFx16 s_up_vector;
extern void (*s_rotation_funcs[])(int, int, void*);
extern void (*s_plane_draw_funcs[])(u8, u8);
extern SplNode* spl_list_pop_front(SplList* list);
extern void spl_list_push_front(SplList* list, SplNode* node);
extern SplNode* spl_list_erase(SplList* s_list_head, SplNode* node);
extern void spl_random_vec_fx32(VecFx32* out);
extern void spl_random_vec_fx32_xy(VecFx32* out);
extern void G3_LoadMtx43(void* m);
extern void G3_MultMtx43(void* m);

void spl_anim_scale(SplElement* ptcl, SplParticleDef* def, int life_rate);
void spl_anim_color(SplElement* ptcl, SplParticleDef* data, int age);
void spl_anim_alpha(struct SplAlphaView* ptcl, SplParticleDef* def, int life_rate);
void spl_anim_texture(SplElement* ptcl, SplParticleDef* def, int life_rate);
void spl_anim_child_scale(SplElement* ptcl, SplParticleDef* def, int life_rate);
void spl_anim_child_alpha(struct SplAlphaView* ptcl, void* def, int life_rate);
void spl_emitter_emit_particles(SplSystem* sys, SplList* list);
void spl_emitter_emit_children(SplElement* self, SplSystemListView* sys, SplList* freelist);
void spl_util_draw_xy_plane(int tileS, int tileT);
void spl_util_draw_xz_plane(int tileS, int tileT);
void spl_util_rotate_xyz(int sin, int cos, MtxFx43* mat);
void spl_util_rotate_y(int sin, int cos, MtxFx43* mat);
void spl_draw_billboard(SplManagerView* mgr, SplElement* ptcl);
void spl_draw_child_billboard(SplManagerView* mgr, SplElement* ptcl);
void spl_draw_directional_billboard(SplManagerView* mgr, SplElement* ptcl);
void spl_draw_child_directional_billboard(SplManagerView* mgr, SplElement* ptcl);
void spl_draw_polygon(SplManagerView* mgr, SplElement* ptcl);
void spl_draw_child_polygon(SplManagerView* mgr, SplElement* ptcl);
void spl_util_set_texture(struct SplTexture* self);
void spl_util_set_texture_stub(struct SplTexture* texture);
void spl_emitter_init(SplSystem* system, void* definition, struct FxVec3* position_ptr);
void spl_emitter_update(void* manager, void* self);
void spl_manager_do_draw(void* self);
void spl_emitter_emit(void* self, void* list);

#define SPL_RAND_MUL  0x5eedf715u
#define SPL_RAND_ADD  0x1b0cb173u
#define SPL_RGB555_CHANNEL_MASK 0x1f
#define SPL_RGB555_GREEN_MASK 0x3e0
#define SPL_ALPHA_MAX         31
#define SPL_LIFE_RATE_MAX     255

#endif
