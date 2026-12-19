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

#define FIGURE_MOTION_FAST      4000
#define FIGURE_MOTION_SLOW      500
#define FIGURE_MOTION_SPAWN_MAX 1000
#define FIGURE_PARTICLE_MAX_VEL 0x460

#define PARTICLE_AFFINE_COUNT      16
#define PARTICLE_AFFINE_UNSCALED   (PARTICLE_AFFINE_COUNT - 1)
#define PARTICLE_AFFINE_MIN_Q12    300
#define PARTICLE_LIFE_SCALE_FULL   0xfff
#define PARTICLE_SPRITE_BANK       2
#define PARTICLE_ANIM_ITEM         1
#define PARTICLE_ANIM_EXTRA_FIRST  2
#define PARTICLE_ANIM_EXTRA_SECOND 0
#define PARTICLE_EXTRA_ANIMS       2
#define PARTICLE_ITEM_MARGIN       8
#define PARTICLE_EXTRA_MARGIN      0x20
#define PARTICLE_TRACK_MASK_NONE_EXTRA 4
#define PARTICLE_PRIORITY_Z_POS    0
#define PARTICLE_PRIORITY_Z_NEG    3

#define FIGURE_SPRITE_Y_OPENING    331
#define FIGURE_ALT_FIGURE_FRAME    124
#define FIGURE_STAR_SPRITE_FRAME   550
#define FIGURE_YAW_SPRITE_FRAMES   18

#define FIGURE_NUM_ANIM_FILES      2

typedef struct Vec3Words {
    fx32 w[3];
} Vec3Words;

typedef struct Vec3sWords {
    s16 w[3];
} Vec3sWords;

typedef struct TrackingRecord TrackingRecord;
struct TrackingRecord {
    short screenX;
    short screenY;

    short lifeScale;

    unsigned char priority : 2;
    unsigned char flags : 6;
    unsigned char pad_07;
    void *particle;
};

typedef char TrackingRecord_size_must_be_0xc[sizeof(TrackingRecord) == 0xc ? 1 : -1];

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

typedef struct Ov007ParticleSprites {
    Ov007SpriteGroup *group;
    TrackingRecord *tracking;

    int affine[PARTICLE_AFFINE_COUNT][4];
} Ov007ParticleSprites;

typedef char
    Ov007ParticleSprites_size_must_be_0x108[sizeof(Ov007ParticleSprites) == 0x108 ? 1 : -1];

Ov007ParticleSprites *sParticleSprites;
extern int gLastParticleIndex;
extern char gParticleSpritesHeapName[];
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

extern const int gFigureStarAnimSlots[2][2];
extern void *gFigureStarAnimFiles[2][2];
extern "C" void FileCache_Release(int idx);
extern "C" void *FileCache_Get(int idx);
extern "C" int Menu_IsFirstBootWithNoSave(void);
extern void Model_Update(Ov007Model *model, void *viewMatrix);
extern "C" void Model_StartBoneAnim(void *model, int anim, int a2);
extern void Model_Destroy(Ov007Model *model);
extern "C" void Model_BindBoneAnims(Ov007Model *model, void *files, int count);
extern "C" Ov007Model *Model_Create(void *file, int flags);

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

Ov007Figure *Figure_Create(int index, int figureIndex) {
    Ov007Figure *fig;
    void *file;
    int flags;

    fig = (Ov007Figure *)MenuMem_Alloc(0, sizeof(Ov007Figure));
    fig->index = index;
    fig->figureIndex = figureIndex;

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

void Ov007Figure::StartAnim(int anim, int a2) {
    Model_StartBoneAnim(this->model, anim, a2);
    this->model->visible = 1;
    this->model->animTick = 1;
}

int Ov007Figure::HoldAnim() {
    s32 *state = &this->model->boneAnim->state;
    if (*state == 0) {
        *state = 1;
        return 1;
    }
    return *state;
}

static inline int BlendFx(int from, int to, int t) {
    return (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
}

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

static inline Matrix4x3 *Bone0(Ov007Figure *fig) {
    return fig->model->model->transforms;
}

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
            int turn = FX_DivS32(yaw << 12, 0xffff );
            unsigned int scale = ((turn * FIGURE_YAW_SPRITE_FRAMES) >> 12) & 0xff;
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
