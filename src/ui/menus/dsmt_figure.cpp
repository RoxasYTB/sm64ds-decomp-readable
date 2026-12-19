//cpp
/* dsmt_figure -- ov007 unit: 14 functions, .text only.
 *
 * The title menu's figures and the particle-tracking sprites that follow
 * them. ov007 is the title and
 * file-select menu program that dScDSMT_c hosts; outside dScDSMT_c it has no
 * ROM RTTI or vtable, so no class name is claimed; the file is named
 * after its module.
 *
 * What the code does. The module owns one 0x108-byte record,
 * sParticleSprites (Ov007ParticleSprites): a sprite group on the sub
 * screen, the tracking records Particle_UpdateTracking fills for it, and sixteen OBJ
 * affine matrices. ParticleSprites_Create (called from the init dispatcher,
 * StartMenu) builds the group and fills the matrices
 * (ParticleSprites_InitAffine); ParticleSprites_Destroy (called from
 * Menu_Shutdown, which tears every menu module down) frees it.
 * ParticleSprites_Update runs each frame: it pins the group's extra node to
 * the shown figure's bone 0 on screen (Figure_GetShown picks the
 * figure), looks up that figure's particle system, and moves each item onto
 * a particle (ParticleSprites_TrackParticles, whose callback ParticleSprites_ProjectParticle
 * projects a particle into screen pixels). ParticleSprites_CopyAffine copies the
 * affine matrices into the sub screen's OAM buffer.
 *
 * The figures are the two 0x1c-byte Ov007Figure records the work block
 * holds (figure, altFigure). Figure_Create builds one around an
 * Ov007Model and DestroyFigure frees it; PoseFigure poses it
 * each frame and AimParticles then aims its particle system along
 * bone 0's motion; StartAnim starts an animation on it and
 * HoldAnim holds that animation.
 *
 * Edges: the bss word is referenced by the functions from
 * ParticleSprites_Update to Ov007Figure::HoldAnim and nothing else in the
 * overlay. The .rodata tables put the figure
 * functions in the same unit: gFigureStarAnimSlots (DestroyFigure,
 * Figure_Create) lies between gFigureSubScreenYOffsets
 * (ParticleSprites_Update, ParticleSprites_ProjectParticle) and gParticleSpriteLayout
 * (ParticleSprites_Create), and one unit's .rodata is contiguous.
 * Figure_Create alone uses the bss array gFigureStarAnimFiles, right after
 * sParticleSprites. AimParticles references no ov007 data; its
 * one caller is PoseFigure and it works on the same figure record.
 * The previous function, MenuSound_StartSeq, is the last of the sound
 * module (bss from gSpeedLoopLoudFrames up to sParticleSprites); the next
 * one, MeshScene_Poke, starts dsmt_mesh_scene (bss sMeshScene).
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Display.h"
#include "Ov007SpriteGroup.h"
#include "Vector3s.h"
#include "dExtModel_c.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/fx/fx_vec.h"
#include "nitro/gx/gxcommon.h"
#include "types.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"
#include "Particle__System.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"
#include "file_cache_ids.h"

/* Particle motion (Fx16 magnitude of the bone's step) and the sparkle sprites. */
#define FIGURE_MOTION_FAST      4000 /* at or above: full particle speed */
#define FIGURE_MOTION_SLOW      500  /* at or below: the spawn interval stays at its longest */
#define FIGURE_MOTION_SPAWN_MAX 1000 /* at or above: the spawn interval is shortest */
#define FIGURE_PARTICLE_MAX_VEL 0x460 /* particle velocity at full speed */

#define PARTICLE_AFFINE_COUNT      16   /* OBJ affine matrices the sparkle sprites use */
#define PARTICLE_AFFINE_UNSCALED   (PARTICLE_AFFINE_COUNT - 1) /* the last: scale 1 (a fresh particle) */
#define PARTICLE_AFFINE_MIN_Q12    300  /* Q12 start of the blend whose inverse is matrix 0's scale */
#define PARTICLE_LIFE_SCALE_FULL   0xfff /* life scale of a particle projected with a fresh life */
#define PARTICLE_SPRITE_BANK       2
#define PARTICLE_ANIM_ITEM         1
#define PARTICLE_ANIM_EXTRA_FIRST  2
#define PARTICLE_ANIM_EXTRA_SECOND 0
#define PARTICLE_EXTRA_ANIMS       2    /* animation slots of the extra node */
#define PARTICLE_ITEM_MARGIN       8    /* offscreen cull margin of each particle sprite, px */
#define PARTICLE_EXTRA_MARGIN      0x20 /* offscreen cull margin of the extra node, px */
#define PARTICLE_TRACK_MASK_NONE_EXTRA 4 /* tracking mask while the extra node is hidden */
#define PARTICLE_PRIORITY_Z_POS    0    /* OAM priority of the extra node while bone 0's z is above 0 */
#define PARTICLE_PRIORITY_Z_NEG    3    /* ... and while it is 0 or below */

#define FIGURE_SPRITE_Y_OPENING    331  /* sub-screen y lift of the particle sprites under CAMERA_PRESET_OPENING, px */
#define FIGURE_ALT_FIGURE_FRAME    124  /* Figure_GetShown: frame of the main model's animation 0 from which the second figure is shown */
#define FIGURE_STAR_SPRITE_FRAME   550  /* the second figure's frame at which the sprite switches to animation 1 */
#define FIGURE_YAW_SPRITE_FRAMES   18   /* animation frames of the extra node's sprite, one per yaw step */

#define FIGURE_NUM_ANIM_FILES      2    /* animation files bound to a figure: its own and the shared opening star */


/* Vector3 declares a constructor and destructor under C++, which makes its
 * assignment copy word by word. The ROM copies these with C's ldm/stm block
 * move, which C++ keeps for a struct with an array member. */
/* Kept (#821 r72): no C++ spelling of three named ints (VecFx32, Vector3, a
   plain or tagged struct, a temporary) copies memory to memory with ldm/stm;
   the same copy compiled as C does (measured on Picker_ResetPoints). */
typedef struct Vec3Words {
    fx32 w[3];
} Vec3Words;

/* The same for Vector3s's six-byte halfword copy. */
typedef struct Vec3sWords {
    s16 w[3];
} Vec3sWords;

/* AimParticles and ParticleSprites_Update read a bone's translation
   through `pos`, a pointer to the bone matrix's t row (the SDK's VecFx32,
   math/Matrix.h). Kept (#821 r77): the Vec3Words/Vec3sWords copies stay
   under r72's measurement: their destinations are game vector types whose
   C++ assignment is memberwise. Measured with pos a Vector3 *:
   `prevPos = *pos;` gives AimParticles 0x1f0 and
   `sys->position = *pos;` 0x1ec (ROM 0x1e0). */

/* One 0xc-byte particle tracking record of the kind Particle_UpdateTracking fills (as
 * dPa_c's edStarKiraCallback_c::trackingRecords). Particle_UpdateTracking claims a free
 * record for each particle of the system, tagging it with its mask argument
 * (only when that is < 4), and calls the callback, here
 * ParticleSprites_ProjectParticle, which writes the particle's screen point. */
typedef struct TrackingRecord TrackingRecord;
struct TrackingRecord {
    short screenX; /* 0x00: ParticleSprites_ProjectParticle's first output, in pixels */
    short screenY; /* 0x02: its second output */
    /* 0x04: the callback's 0xfff, scaled down by the particle's age over its
   * lifetime (Particle_UpdateTracking); this file turns it into an affine index */
    short lifeScale;
    /* 0x06 bits 0-1: the mask the record was claimed with; this file passes
   * an OAM priority and copies it back into the node */
    unsigned char priority : 2;
    /* 0x06 bits 2-7: bit 2 is set while Particle_UpdateTracking sees the particle */
    unsigned char flags : 6;
    unsigned char pad_07;
    void *particle; /* 0x08: the tracked particle, 0 = free */
};

typedef char TrackingRecord_size_must_be_0xc[sizeof(TrackingRecord) == 0xc ? 1 : -1];

/* NitroSDK's GXOamAffine: one OBJ affine matrix, its four Q8 parameters in
 * the fourth halfword of four consecutive OAM entries. */
typedef struct GXOamAffine {
    unsigned short _0[3];
    short PA;
    unsigned short _1[3];
    short PB;
    unsigned short _2[3];
    short PC;
    unsigned short _3[3];
    short PD;
} GXOamAffine;

typedef char GXOamAffine_size_must_be_0x20[sizeof(GXOamAffine) == 0x20 ? 1 : -1];

/* sParticleSprites: the 0x108-byte record ParticleSprites_Create
 * allocates; medium-confidence name. */
typedef struct Ov007ParticleSprites {
    Ov007SpriteGroup *group;  /* 0x00 */
    TrackingRecord *tracking; /* 0x04: one per item */
    /* 0x08: sixteen OBJ affine matrices (PA, PB, PC, PD in Q12);
   * ParticleSprites_InitAffine fills each with a uniform scale */
    int affine[PARTICLE_AFFINE_COUNT][4];
} Ov007ParticleSprites;

typedef char
    Ov007ParticleSprites_size_must_be_0x108[sizeof(Ov007ParticleSprites) == 0x108 ? 1 : -1];

Ov007ParticleSprites *sParticleSprites;
extern int gLastParticleIndex;
extern char gParticleSpritesHeapName[]; /* "2DEffect" */
extern int gParticleSpriteLayout;
extern const u16 gFigureSubScreenYOffsets[];

extern "C" void Particle_UpdateTracking(void *sys, TrackingRecord *buf, int count, unsigned int mask,
                              void *cb);
extern "C" void ParticleTrack_Clear(char *self);
extern "C" void Sprite_SetAnimation(Ov007OamNode *node, int animIndex, int mode, int rev,
                                    int frame);
extern void *MenuEffect_GetSystem(int i);
extern void Camera_Project(struct Ov007Camera *cam, void *pos, int *outX, int *outY);
extern void SpriteGroup_Destroy(Ov007SpriteGroup *grp);
extern "C" void SpriteGroup_AddToList(Ov007SpriteGroup *grp, Ov007OamList *list);
extern "C" Ov007SpriteGroup *SpriteGroup_Create(int *layout, int extraAnims);
extern "C" void SpriteItem_CullOffscreen(Ov007SpriteItem *item);

/* the figure and its files */
extern const int gFigureStarAnimSlots[2][2]; /* [figureIndex][index]: animation file */
extern void *gFigureStarAnimFiles[2][2];
extern "C" void FileCache_Release(int idx);
extern "C" void *FileCache_Get(int idx);
extern "C" int Menu_IsFirstBootWithNoSave(void);
extern void Model_Update(Ov007Model *model, void *viewMatrix);
extern "C" void Model_StartBoneAnim(void *model, int anim, int a2);
extern void Model_Destroy(Ov007Model *model);
extern "C" void Model_BindBoneAnims(Ov007Model *model, void *files, int count);
extern "C" Ov007Model *Model_Create(void *file, int flags);

/* Points the figure's particle system along bone 0's motion: on the frames
 * the model steps, refreshes the figure's yaw and remembered position; while
 * the model is shown and its animation is not finished, moves the system to
 * the bone and aims it along the motion since the last step, faster and
 * spawning more often the faster the bone moves; otherwise hides it. */
void Ov007Figure::AimParticles() {
    struct ModelComponents *comps = this->model->model;
    Matrix4x3 *bone0 = comps->transforms;
    int *row = bone0->r.m[2];
    int yaw;
    VecFx16 motion;
    Particle::System *sys;
    int frames;
    int vel;
    int speed;
    VecFx32 *pos = &bone0->t;
    yaw = FX_Atan2(row[0], row[2]);
    motion.x = (pos->x - this->prevPos.x);
    motion.y = (pos->y - this->prevPos.y);
    motion.z = (pos->z - this->prevPos.z);
    if (this->model->animTick != 0) {
        this->yaw = yaw;
        *(Vec3Words *)&this->prevPos = *(Vec3Words *)pos;
    }
    sys = (Particle::System *)MenuEffect_GetSystem(this->particleIndex);
    {
        Ov007Model *m = this->model;
        if (m->visible != 0 && (unsigned)m->boneAnim->state <= 1) {
            vel = 0;
            frames = FX32_CONST(1.0);
            if (motion.x != 0 || motion.y != 0 || motion.z != 0) {
                int mag = (short)VEC_Fx16Mag(&motion);
                int t;
                if (mag <= 0)
                    speed = 0;
                else if (mag >= FIGURE_MOTION_FAST)
                    speed = FX32_CONST(1.0);
                else
                    speed = FX_Div(mag, FIGURE_MOTION_FAST);
                if (mag <= FIGURE_MOTION_SLOW)
                    t = 0;
                else if (mag >= FIGURE_MOTION_SPAWN_MAX)
                    t = FX32_CONST(1.0);
                else
                    t = FX_Div(mag - FIGURE_MOTION_SLOW, FIGURE_MOTION_SPAWN_MAX - FIGURE_MOTION_SLOW);
                frames -= t;
                VEC_Fx16Normalize(&motion, &motion);
                *(Vec3sWords *)&sys->direction = *(Vec3sWords *)&motion;
                vel = (short)FX_MUL(speed, FIGURE_PARTICLE_MAX_VEL);
            }
            sys->emitInterval = (((frames << 2) >> 12) + 1);
            sys->callbackVelocity = vel;
            sys->stopGenerate = 0;
            *(Vec3Words *)&sys->position = *(Vec3Words *)pos;
        } else {
            sys->stopGenerate = 1;
        }
    }
}

/* Builds figure `index` (0 the figure, 1 the second) for the work block's
 * figureIndex: makes the model from file 3, then hands Model_BindBoneAnims
 * two animation files to bind to it -- the figure's own from
 * gFigureStarAnimSlots and a shared one (0xe, or 0xf when
 * Menu_IsFirstBootWithNoSave returns 0). */
Ov007Figure *Figure_Create(int index, int figureIndex) {
    Ov007Figure *fig;
    void *file;
    int flags;

    fig = (Ov007Figure *)MenuMem_Alloc(0, sizeof(Ov007Figure));
    fig->index = index;
    fig->figureIndex = figureIndex;
    /* Only a pointer-typed conditional gives the ROM's arm order (moveq #0
     * before movne #1); every int spelling tried swaps the two. */
    fig->particleIndex = (int)((index == 0) ? (char *)0 : (char *)1);

    file = FileCache_Get(FILE_CACHE_FACE_DEMO_MARIOSTAR_BMD);
    gFigureStarAnimFiles[index][0] = FileCache_Get(gFigureStarAnimSlots[figureIndex][index]);
    gFigureStarAnimFiles[index][1] = FileCache_Get(Menu_IsFirstBootWithNoSave() != 0 ? FILE_CACHE_OPENING_STAR_BCA : FILE_CACHE_OPENING_STAR_SHORT_BCA);

    flags = OV007_MODEL_HALF_RATE_FILL;
    if (index == 1)
        flags |= OV007_MODEL_SKIP_TEXPAL;
    fig->model = Model_Create(file, flags);
    Model_BindBoneAnims(fig->model, gFigureStarAnimFiles[index], FIGURE_NUM_ANIM_FILES);

    fig->yaw = 0;
    fig->prevPos.z = 0;
    fig->prevPos.y = fig->prevPos.z;
    fig->prevPos.x = fig->prevPos.y;
    fig->update = 0;
    return fig;
}

/* Frees a figure built by Figure_Create: releases its files (3, its
 * animation file, 0xe) and its model. It always releases 0xe, even when
 * Figure_Create loaded 0xf instead. */
void Ov007Figure::DestroyFigure() {
    FileCache_Release(FILE_CACHE_FACE_DEMO_MARIOSTAR_BMD);
    FileCache_Release(gFigureStarAnimSlots[this->figureIndex][this->index]);
    FileCache_Release(FILE_CACHE_OPENING_STAR_BCA);
    if (this->model != 0) {
        Model_Destroy(this->model);
        this->model = 0;
    }
    MenuMem_Free(this);
}

/* Poses a figure for the frame: hides its model while the main model plays
 * animation 1 or 2, and hides the second figure while figureIndex is 0;
 * then poses the model under viewMatrix, runs the figure's hook and
 * AimParticles. */
void Ov007Figure::PoseFigure(Ov007Model *owner, void *viewMatrix) {
    switch (owner->boneAnim->anim) {
    case 0:
        break;
    case MENU_MODEL_ANIM_TAP:
    case MENU_MODEL_ANIM_DIALOG: {
        Ov007Model *m = this->model;
        if (m->visible != 0)
            m->visible = 0;
        break;
    }
    }

    {
        Ov007Model *m = this->model;
        if (m->visible != 0 && this->index == 1 && this->figureIndex == 0)
            m->visible = 0;
    }

    Model_Update(this->model, viewMatrix);
    if (this->update != 0)
        this->update(this);
    AimParticles();
}

/* Starts animation `anim` on the figure's model and shows it. */
void Ov007Figure::StartAnim(int anim, int a2) {
    Model_StartBoneAnim(this->model, anim, a2);
    this->model->visible = 1;
    this->model->animTick = 1;
}

/* Holds the figure's bone animation if it is playing; returns its state. */
int Ov007Figure::HoldAnim() {
    s32 *state = &this->model->boneAnim->state;
    if (*state == 0) {
        *state = 1;
        return 1;
    }
    return *state;
}

/* from + (to - from) * t, with t a Q12 weight. */
static inline int BlendFx(int from, int to, int t) {
    return (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
}

/* Fills the sixteen affine matrices with uniform scales: matrix i scales by
 * the reciprocal of a Q12 blend from 0x12c (i = 0) to 1 (i = 15). */
void ParticleSprites_InitAffine(void) {
    int i;
    for (i = 0; i < PARTICLE_AFFINE_COUNT; i++) {
        int *m = sParticleSprites->affine[i];
        int t = FX_DivS32(i * FX32_CONST(1.0), PARTICLE_AFFINE_UNSCALED);
        int scale = FX_Inv(BlendFx(PARTICLE_AFFINE_MIN_Q12, FX32_CONST(1.0), t));
        m[0] = scale;
        m[1] = 0;
        m[2] = 0;
        m[3] = scale;
    }
}

/* Picks a figure: none while the model is not ready; while the model's
 * bone animation is animation 0, the figure (or, from frame 0x7c on with
 * figureIndex 1, the second figure); otherwise the figure only in main
 * state 0xb. */
Ov007Figure *Figure_GetShown(void) {
    Ov007Work *work = gMenuWork;
    Ov007AnimPlayer *r2;
    Ov007Figure *res = 0;
    if (work->modelReady == 0)
        return res;
    r2 = work->model->boneAnim;
    if (r2->anim == 0) {
        if (r2->frame >= FIGURE_ALT_FIGURE_FRAME) {
            if (work->figureIndex == 1)
                return work->altFigure;
        }
        return work->figure;
    }
    if (work->states[1]->currentState == TITLE_OPENING)
        res = work->figure;
    return res;
}

/* Particle_UpdateTracking's callback: projects a particle at pos through camera 0 into
 * screen pixels, lifted by the figure's row (or 0x14b for camera preset
 * 4), with a full life scale. */
void ParticleSprites_ProjectParticle(void *pos, unsigned short *outX, unsigned short *outY, int *outScale) {
    int x;
    int y;

    Camera_Project(gMenuWork->cameras[0], pos, &x, &y);

    if (gMenuWork->cameraPreset == CAMERA_PRESET_OPENING) {
        y = y + FIGURE_SPRITE_Y_OPENING;
    } else {
        y = y + gFigureSubScreenYOffsets[gMenuWork->figureIndex];
    }

    *outX = x;
    *outY = y;
    *outScale = PARTICLE_LIFE_SCALE_FULL;
}

/* Moves each item's node onto the particle it tracks: Particle_UpdateTracking updates
 * the tracking records (claiming new ones at the extra node's priority while
 * that node is visible), then every item shows while its record holds a
 * particle, at the record's screen point. */
void ParticleSprites_TrackParticles(void *system, Ov007SpriteGroup *grp) {
    int i;
    int priority;
    Ov007OamNode *extra;
    TrackingRecord *rec;
    Ov007SpriteItem *item;

    extra = grp->extra->node;
    if (extra->visible != 0)
        priority = extra->priority;
    else
        priority = PARTICLE_TRACK_MASK_NONE_EXTRA;
    Particle_UpdateTracking(system, sParticleSprites->tracking, *grp->layout, (u8)priority,
                  (void *)&ParticleSprites_ProjectParticle);

    for (i = 0; i < *grp->layout; i++) {
        item = grp->items[i];
        rec = &sParticleSprites->tracking[i];
        item->node->visible = rec->particle != 0;
        item->node->x = rec->screenX << 12;
        item->node->y = rec->screenY << 12;
        item->node->priority = rec->priority;
        item->node->affineIndex = (rec->lifeScale << 4) >> 12;
        if (rec->particle != 0)
            SpriteItem_CullOffscreen(item);
    }
}

/* Builds the sprite group (and its tracking records) at
 * sParticleSprites in the sub OAM list: every item shows sprite bank 2's
 * animation 1 with an 8-pixel margin, the extra record animations 2 and 0
 * with a 0x20-pixel one. */
void ParticleSprites_Create(void) {
    Ov007SpriteBank **banks;
    Ov007SpriteItem *item;
    int i;

    banks = gMenuWork->display->spriteBanks;

    sParticleSprites = (Ov007ParticleSprites *)MenuMem_Alloc(0, sizeof(Ov007ParticleSprites));
    sParticleSprites->group = SpriteGroup_Create(&gParticleSpriteLayout, PARTICLE_EXTRA_ANIMS);

    sParticleSprites->tracking = (TrackingRecord *)MenuMem_Alloc(
        gParticleSpritesHeapName, gParticleSpriteLayout * sizeof(TrackingRecord));

    SpriteGroup_AddToList(sParticleSprites->group, gMenuWork->display->oamListSub);

    for (i = 0; i < sParticleSprites->group->layout[0]; i++) {
        item = sParticleSprites->group->items[i];
        item->node->anims[0] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_ITEM];
        item->margin = PARTICLE_ITEM_MARGIN;
        Sprite_SetAnimation(item->node, 0, 1, 0, 0);
        ParticleTrack_Clear((char *)&sParticleSprites->tracking[i]);
    }

    item = sParticleSprites->group->extra;
    item->node->anims[0] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_EXTRA_FIRST];
    item->node->anims[1] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_EXTRA_SECOND];
    item->margin = PARTICLE_EXTRA_MARGIN;

    ParticleSprites_InitAffine();
}

/* Frees the particle sprite group and its record. */
void ParticleSprites_Destroy(void) {
    if (sParticleSprites == 0)
        return;
    if (sParticleSprites->tracking != 0) {
        MenuMem_Free(sParticleSprites->tracking);
        sParticleSprites->tracking = 0;
    }
    if (sParticleSprites->group != 0) {
        SpriteGroup_Destroy(sParticleSprites->group);
        sParticleSprites->group = 0;
    }
    MenuMem_Free(sParticleSprites);
    sParticleSprites = 0;
}

/* Once MenuEffect_GetSystem has particle systems 0 and 1, copies the sixteen
 * affine matrices into the sub screen's OAM buffer, Q12 down to Q8. */
void ParticleSprites_CopyAffine(void) {
    GXOamAttr *oam = (GXOamAttr *)gMenuWork->display->oamSub;
    int i;
    if (MenuEffect_GetSystem(0) == 0)
        return;
    if (MenuEffect_GetSystem(1) == 0)
        return;
    for (i = 0; i < PARTICLE_AFFINE_COUNT; i++) {
        int *s = sParticleSprites->affine[i];
        GXOamAffine *d = (GXOamAffine *)(oam + i * 4);
        d->PA = (s[0] >> 4);
        d->PB = (s[1] >> 4);
        d->PC = (s[2] >> 4);
        d->PD = (s[3] >> 4);
    }
}

/* The figure's bone 0 transform. */
static inline Matrix4x3 *Bone0(Ov007Figure *fig) {
    return fig->model->model->transforms;
}

/* One frame: pins the extra node to the shown figure's bone 0 on screen
 * (animation by the figure and its frame, size by the bone's tilt, OAM
 * priority by its depth), runs the figure's particle system through the
 * item nodes, and shows the extra node only while the figure's model is
 * visible. Returns whether it is shown. */
int ParticleSprites_Update(void) {
    int modelVisible = 0;
    int shown;
    Ov007OamNode *node;
    void *system = 0;
    Ov007Figure *fig;
    int particleIndex;
    int screenX, screenY;

    node = sParticleSprites->group->extra->node;
    fig = Figure_GetShown();

    if (fig == 0) {
        particleIndex = gLastParticleIndex;
    } else {
        u8 kind = fig->figureIndex;
        VecFx32 *pos;

        switch (kind) {
        case 0:
            if (node->animIndex != 0)
                Sprite_SetAnimation(node, 0, 1, 0, 0);
            break;
        case 1: {
            int frame = fig->model->boneAnim->frame;
            if (frame >= FIGURE_STAR_SPRITE_FRAME) {
                if (node->animIndex != 1)
                    Sprite_SetAnimation(node, 1, 1, 0, 0);
            } else {
                if (node->animIndex != 0)
                    Sprite_SetAnimation(node, 0, 1, 0, 0);
            }
        } break;
        }

        pos = &Bone0(fig)->t;
        Camera_Project(gMenuWork->cameras[0], pos, &screenX, &screenY);

        if (gMenuWork->cameraPreset == CAMERA_PRESET_OPENING)
            screenY += FIGURE_SPRITE_Y_OPENING;
        else
            screenY += gFigureSubScreenYOffsets[gMenuWork->figureIndex];

        {
            int x = (short)screenX << 12;
            int y = (short)screenY << 12;
            node->x = x;
            node->y = y;
        }

        {
            int *row = Bone0(fig)->r.m[2];
            int yaw = FX_Atan2(row[0], row[2]);
            int turn = FX_DivS32(yaw << 12, 0xffff /* a full turn */);
            unsigned int scale = ((turn * FIGURE_YAW_SPRITE_FRAMES) >> 12) & 0xff; /* wraps a negative turn into 0..255 */
            if (scale >= FIGURE_YAW_SPRITE_FRAMES)
                scale = FIGURE_YAW_SPRITE_FRAMES - 1;
            if (node->animIndex == 0)
                Sprite_SetAnimation(node, 0, 0, 0, scale);
        }

        if (node->animIndex == 0)
            node->affineIndex = PARTICLE_AFFINE_UNSCALED;
        else
            node->affineIndex = -1;

        if (pos->z > 0)
            node->priority = PARTICLE_PRIORITY_Z_POS;
        else
            node->priority = PARTICLE_PRIORITY_Z_NEG;

        modelVisible = fig->model->visible;
        particleIndex = fig->particleIndex;
    }

    gLastParticleIndex = particleIndex;
    if (particleIndex != -1)
        system = MenuEffect_GetSystem(particleIndex);

    if (system != 0) {
        Ov007OamNode *q = sParticleSprites->group->root;
        if (q->visible == 0)
            q->visible = 1;
        ParticleSprites_TrackParticles(system, sParticleSprites->group);
    } else {
        Ov007OamNode *q = sParticleSprites->group->root;
        if (q->visible != 0)
            q->visible = 0;
    }

    SpriteItem_CullOffscreen(sParticleSprites->group->extra);

    shown = node->visible;
    if (shown != 0 && modelVisible != 0)
        shown = 1;
    else
        shown = 0;
    node->visible = shown;
    return shown;
}

extern const u16 gFigureSubScreenYOffsets[2] = {0x136, 0xf2};
extern const int gFigureStarAnimSlots[2][2] = {
    11,
    0,
    12,
    13,
};
int gLastParticleIndex = 0xffffffff;
char gParticleSpritesHeapName[] = {'2', 'D', 'E', 'f', 'f', 'e', 'c', 't', 0, 0, 0, 0};
