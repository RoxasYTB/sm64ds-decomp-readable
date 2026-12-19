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

struct ParticleAlphaView {
    char pad0[0x40];
    u16 visibility;
};

typedef struct SPLNode {
    struct SPLNode *next;
    struct SPLNode *prev;
} SPLNode;

typedef struct SPLList {
    SPLNode *head;
    int count;
} SPLList;

typedef struct SystemListView {
    u8 pad_00[0x10];
    SPLList children;
    PtclDef *mDefinition;
} SystemListView;

struct SPLTextureParam {
    u32 fmt : 4;
    u32 sizeS : 4;
    u32 sizeT : 4;
    u32 repeat : 2;
    u32 flip : 2;
    u32 color0 : 1;
};

struct SPLTexture {
    int f0;
    u32 texAddr;
    u32 pltAddr;
    struct SPLTextureParam param;
    u16 width;
    u16 height;
};

extern u32 gSPLRandomState;

struct SPLColorAnim {
    u16 startColor;
    u16 endColor;
    u8 stop1;
    u8 stop2;
    u8 stop3;
    u8 pad7;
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

struct SPLTexAnim {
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

extern VecFx16 sUpVector;
extern void (*sRotationFunctions[])(int, int, void *);
extern void (*sPlaneDrawingFunctions[])(u8, u8);
extern SPLNode *SPLList_PopFront(SPLList *list);
extern void SPLList_PushFront(SPLList *list, SPLNode *node);
extern SPLNode *SPLList_Erase(SPLList *listHead, SPLNode *node);
extern void SPLRandom_VecFx32(VecFx32 *out);
extern void SPLRandom_VecFx32_XY(VecFx32 *out);
extern void G3_LoadMtx43(void *m);
extern void G3_MultMtx43(void *m);

void SPLAnim_Scale(ParticleElement *ptcl, PtclDef *def, int lifeRate);
void SPLAnim_Color(ParticleElement *ptcl, PtclDef *data, int age);
void SPLAnim_Alpha(struct ParticleAlphaView *ptcl, PtclDef *def, int lifeRate);
void SPLAnim_Texture(ParticleElement *ptcl, PtclDef *def, int lifeRate);
void SPLAnim_ChildScale(ParticleElement *ptcl, PtclDef *def, int lifeRate);
void SPLAnim_ChildAlpha(struct ParticleAlphaView *ptcl, void *def, int lifeRate);
void SPLEmitter_EmitParticles(ParticleSystem *sys, SPLList *list);
void SPLEmitter_EmitChildren(ParticleElement *self, SystemListView *sys, SPLList *freelist);
void SPLUtil_DrawXYPlane(int tileS, int tileT);
void SPLUtil_DrawXZPlane(int tileS, int tileT);
void SPLUtil_RotateXYZ(int sin, int cos, MtxFx43 *mat);
void SPLUtil_RotateY(int sin, int cos, MtxFx43 *mat);
void SPLDraw_Billboard(ManagerView *mgr, ParticleElement *ptcl);
void SPLDraw_Child_Billboard(ManagerView *mgr, ParticleElement *ptcl);
void SPLDraw_DirectionalBillboard(ManagerView *mgr, ParticleElement *ptcl);
void SPLDraw_Child_DirectionalBillboard(ManagerView *mgr, ParticleElement *ptcl);
void SPLDraw_Polygon(ManagerView *mgr, ParticleElement *ptcl);
void SPLDraw_Child_Polygon(ManagerView *mgr, ParticleElement *ptcl);
void SPLUtil_SetTexture(struct SPLTexture *self);
void SPLUtil_SetTexture_Stub(struct SPLTexture *texture);
void SPLEmitter_Init(ParticleSystem *o, void *p18, struct Vector3 *src3);
void SPLEmitter_Update(void *manager, void *self);
void SPLManager_DoDraw(void *self);
void SPLEmitter_Emit(void *self, void *list);

#define SPL_RAND_MUL  0x5eedf715u
#define SPL_RAND_ADD  0x1b0cb173u
#define SPL_RGB555_CHANNEL_MASK 0x1f
#define SPL_RGB555_GREEN_MASK 0x3e0
#define SPL_ALPHA_MAX         31
#define SPL_LIFE_RATE_MAX     255

#endif
