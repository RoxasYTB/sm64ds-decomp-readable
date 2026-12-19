#include "nnsys/spl/spl_private.h"

#define SPL_DRAW_BILLBOARD 0
#define SPL_DRAW_DIRECTIONAL_BILLBOARD 1
#define SPL_DRAW_POLYGON   2
#define SPL_DRAG_BASE      0x180

void SPLUtil_SetTexture(struct SPLTexture* self)
{
    struct SPLTextureParam p = self->param;
    G3_TexImageParam(p.fmt, GX_TEXGEN_TEXCOORD, p.sizeS, p.sizeT, p.repeat, p.flip, p.color0, self->texAddr);
    G3_TexPlttBase(self->pltAddr, p.fmt);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_Scale(self->width << 12, self->height << 12, 0);
    G3_MtxMode(GX_MTXMODE_POSITION);
}

void SPLUtil_SetTexture_Stub(struct SPLTexture* texture)
{ }

struct H2 {
    u16 a, b;
};

void SPLEmitter_Init(ParticleSystem* o, void* p18, struct Vector3* src3)
{
    o->mDefinition = p18;
    o->callbackFlags = 0;
    o->position = *src3;
    o->velocity.z = 0;
    o->velocity.y = o->velocity.z;
    o->velocity.x = o->velocity.y;
    o->age = 0;
    o->callbackValue = 0;
    {
        PtclData* s = o->mDefinition->data;
        *(struct H2*)&o->direction = *(struct H2*)s->axis;
        o->direction.z = s->axis[2];
        o->emitRadius = o->mDefinition->data->emitRadius;
        o->callbackParam = o->mDefinition->data->callbackParam;
        o->callbackVelocity = o->mDefinition->data->callbackVelocity;
        o->callbackScale = o->mDefinition->data->callbackScale;
        o->particleLifetime = o->mDefinition->data->particleLifetime;
        o->emitInterval = o->mDefinition->data->emitInterval;
        o->baseAlpha = o->mDefinition->data->baseAlpha;
    }
    o->previous = 0;
    o->next = o->previous;
    o->particles2.head = 0;
    o->particles.head = o->particles2.head;
    o->particles2.count = 0;
    o->particles.count = o->particles2.count;
    o->callback = 0;
    o->m6c = 0;
    o->m70 = 0;
}

typedef void (*Cb1)(void*, void*, int);
typedef void (*Cb2)(u32, void*, void*);

typedef struct {
    Cb1 func;
    u32 data;
} Ent1;

typedef struct {
    Cb2 func;
    u32 data;
} Ent2;

typedef struct PtclNode {
    struct PtclNode* next;
    void* prev;
    Vector3 basePosition;
    Vector3 offset;
    Vector3 velocity;
    u16 lifetime;
    u16 age;
    u8 pad_30[0x6];
    u16 angle;
    s16 angularSpeed;
    u8 pad_3a[0x2];
    u16 loopTimeFactor;
    u16 lifeRateFactor;
} PtclNode;

typedef struct {
    PtclNode* head;
    s32 count;
} PtclList;

typedef struct {
    u32 emissionType : 4;
    u32 drawType : 2;
    u32 circleAxis : 2;
    u32 hasScaleAnim : 1;
    u32 hasColorAnim : 1;
    u32 hasAlphaAnim : 1;
    u32 hasTexAnim : 1;
    u32 hasRotation : 1;
    u32 randomInitAngle : 1;
    u32 : 1;
    u32 followEmitter : 1;
    u32 hasChildResource : 1;
    u32 : 15;
} UpdateFlags;

typedef struct {
    UpdateFlags flags;
    u8 pad_04[0x24];
    u16 emitterLifeTime;
    u8 pad_2a[0x8];
    u8 airResistance;
} UpdateData;

typedef struct {
    u16 usesBehaviors : 1;
    u16 hasScaleAnim : 1;
    u16 hasAlphaAnim : 1;
    u16 rotationType : 2;
    u16 followEmitter : 1;
    u16 : 10;
} UpdateChildFlags;

typedef struct {
    UpdateChildFlags flags;
    u8 pad_02[0xb];
    u8 emissionDelay;
    u8 emissionInterval;
} UpdateChild;

typedef struct {
    u8 pad_00[0x8];
    u16 loop : 1;
    u16 : 15;
} UpdateScaleAnim;

typedef struct {
    u8 pad_00[0x8];
    u16 randomStartColor : 1;
    u16 loop : 1;
    u16 : 14;
} UpdateColorAnim;

typedef struct {
    u8 pad_00[0x2];
    u16 randomRange : 8;
    u16 loop : 1;
    u16 : 7;
} UpdateAlphaAnim;

typedef struct {
    u8 pad_00[0x8];
    u32 frameCount : 8;
    u32 step : 8;
    u32 randomizeInit : 1;
    u32 loop : 1;
    u32 : 14;
} UpdateTexAnim;

typedef struct {
    UpdateData* data;
    UpdateScaleAnim* scaleAnim;
    UpdateColorAnim* colorAnim;
    UpdateAlphaAnim* alphaAnim;
    UpdateTexAnim* texAnim;
    UpdateChild* child;
    Ent2* behaviors;
    u16 behaviorCount;
} UpdateDef;

typedef struct {
    void* next;
    void* previous;
    PtclList particles;
    PtclList particles2;
    UpdateDef* def;
    u32 terminate : 1;
    u32 stopGenerate : 1;
    u32 : 30;
    Vector3 position;
    Vector3 velocity;
    u16 age;
    u8 pad_3a[0x1e];
    u8 emitInterval;
    u8 pad_59[0xf];
    void (*callback)(void*);
} PtclSystem;

typedef struct {
    u8 pad_00[0x14];
    PtclList freeParticles;
} PtclManager;

void SPLEmitter_Update(void* manager, void* self)
{
    UpdateDef* sb;
    PtclNode* next;
    UpdateChild* cfg;
    s32 drag;
    s32 followEmitter;
    s32 emitChildren;
    PtclNode* childNext;
    UpdateFlags flags;
    u16 emitterLifeTime;
    u16 behaviorCount;
    PtclNode* node;
    u8 time[2];
    Ent1 table1[4];
    Ent1 tableB[4];
    s32 acc[3];
    UpdateData* data;
    int childTime;
    s32 i;
    s32 n;
    PtclSystem* sys = (PtclSystem*)self;
    PtclManager* mgr = (PtclManager*)manager;

    sb = sys->def;
    cfg = sb->child;
    data = sb->data;
    flags = data->flags;
    i = 0;
    n = 0;
    drag = data->airResistance + SPL_DRAG_BASE;
    emitterLifeTime = data->emitterLifeTime;
    behaviorCount = sb->behaviorCount;

    if (emitterLifeTime == 0 || sys->age < emitterLifeTime) {
        if (sys->age % sys->emitInterval == 0) {
            if (!sys->terminate && !sys->stopGenerate) {
                SPLEmitter_EmitParticles(self, (SPLList*)&mgr->freeParticles);
            }
        }
    }

    if (flags.hasScaleAnim) {
        table1[n].func = (Cb1)SPLAnim_Scale;
        table1[n++].data = sb->scaleAnim->loop;
    }
    if (flags.hasColorAnim) {
        UpdateColorAnim* anim = sb->colorAnim;
        if (!anim->randomStartColor) {
            table1[n].func = (Cb1)SPLAnim_Color;
            table1[n++].data = anim->loop;
        }
    }
    if (flags.hasAlphaAnim) {
        table1[n].func = (Cb1)SPLAnim_Alpha;
        table1[n++].data = sb->alphaAnim->loop;
    }
    if (flags.hasTexAnim) {
        UpdateTexAnim* anim = sb->texAnim;
        if (!anim->randomizeInit) {
            table1[n].func = (Cb1)SPLAnim_Texture;
            table1[n].data = anim->loop;
            n += 1;
        }
    }

    node = sys->particles.head;
    if (node != 0) {
        followEmitter = flags.followEmitter;
        emitChildren = flags.hasChildResource;
        do {
            u16 ratio;
            s32 j;

            next = node->next;
            ratio = node->age;

            time[0] = (u8)((node->lifeRateFactor * ratio) >> 8);
            time[1] = (u8)((node->loopTimeFactor * ratio) >> 8);

            i = 0;
            if (n > 0) {
                do {
                    table1[i].func(node, sb, time[table1[i].data]);
                    i += 1;
                } while (i < n);
            }

            j = 0;
            acc[2] = 0;
            acc[1] = 0;
            acc[0] = 0;

            if (followEmitter != 0) {
                node->basePosition = sys->position;
            }

            if ((s32)behaviorCount > 0) {
                do {
                    Ent2* tbl2 = sb->behaviors;
                    tbl2[j].func(tbl2[j].data, node, &acc[0]);
                    j += 1;
                } while (j < behaviorCount);
            }

            node->angle += node->angularSpeed;
            node->velocity.x = (node->velocity.x * drag) >> 9;
            node->velocity.y = (node->velocity.y * drag) >> 9;
            node->velocity.z = (node->velocity.z * drag) >> 9;
            node->velocity.x += acc[0];
            node->velocity.y += acc[1];
            node->velocity.z += acc[2];
            node->offset.x += node->velocity.x + sys->velocity.x;
            node->offset.y += node->velocity.y + sys->velocity.y;
            node->offset.z += node->velocity.z + sys->velocity.z;

            if (emitChildren != 0) {
                u16 life = node->age;
                s32 a = node->lifetime << 12;
                s32 b = (cfg->emissionDelay + 1) << 12;
                s32 r1 = FX_MUL(a, b);
                s32 r0 = (life << 12) - (r1 >> 8);
                if (life != 0 && r0 >= 0 && ((r0 >> 12) % cfg->emissionInterval) == 0) {
                    SPLEmitter_EmitChildren((ParticleElement*)node, self, (SPLList*)&mgr->freeParticles);
                }
            }

            node->age++;
            if (node->age > node->lifetime) {
                SPLList_PushFront(
                        (SPLList*)&mgr->freeParticles,
                        (SPLNode*)SPLList_Erase((SPLList*)&sys->particles, (SPLNode*)node)
                );
            }

            node = next;
        } while (next != 0);
    }

    if (flags.hasChildResource) {
        s32 n2 = 0;
        PtclNode* child;
        s32 k;

        if (cfg->flags.hasScaleAnim) {
            tableB[0].func = (Cb1)SPLAnim_ChildScale;
            tableB[0].data = 0;
            n2 += 1;
        }
        if (cfg->flags.hasAlphaAnim) {
            tableB[n2].func = (Cb1)SPLAnim_ChildAlpha;
            tableB[n2].data = 0;
            n2 += 1;
        }
        child = sys->particles2.head;
        if (!cfg->flags.usesBehaviors) {
            behaviorCount = 0;
        }

        if (child != 0) {
            do {
                u16 lifetime;
                u16 age;

                age = child->age;
                childNext = child->next;
                lifetime = child->lifetime;
                time[0] = (u8)((age << 8) / lifetime);

                k = 0;
                if (n2 > 0) {
                    childTime = time[0];
                    do {
                        tableB[k].func(child, sb, childTime);
                        k += 1;
                    } while (k < n2);
                }

                k = 0;
                acc[2] = 0;
                acc[1] = 0;
                acc[0] = 0;

                if (cfg->flags.followEmitter) {
                    child->basePosition = sys->position;
                }

                if ((s32)behaviorCount > 0) {
                    do {
                        Ent2* tbl2 = sb->behaviors;
                        tbl2[k].func(tbl2[k].data, child, &acc[0]);
                        k += 1;
                    } while (k < behaviorCount);
                }

                child->angle += child->angularSpeed;
                child->velocity.x = (child->velocity.x * drag) >> 9;
                child->velocity.y = (child->velocity.y * drag) >> 9;
                child->velocity.z = (child->velocity.z * drag) >> 9;
                child->velocity.x += acc[0];
                child->velocity.y += acc[1];
                child->velocity.z += acc[2];
                child->offset.x += child->velocity.x + sys->velocity.x;
                child->offset.y += child->velocity.y + sys->velocity.y;
                child->offset.z += child->velocity.z + sys->velocity.z;
                child->age++;

                if (child->age > child->lifetime) {
                    SPLList_PushFront(
                            (SPLList*)&mgr->freeParticles,
                            (SPLNode*)SPLList_Erase((SPLList*)&sys->particles2, (SPLNode*)child)
                    );
                }

                child = childNext;
            } while (childNext != 0);
        }
    }

    sys->age++;

    {
        void (*cb)(void*) = sys->callback;
        if (cb == 0) {
            return;
        }
        cb(self);
    }
}

void SPLManager_DoDraw(void* self)
{
    ManagerView* mgr = self;
    ParticleSystem* system = mgr->mCurrentSystem;
    PtclDef* def = system->mDefinition;
    ParticleElement* n;
    PtclData* data = def->data;
    void (*draw)(ManagerView*, ParticleElement*) = 0;
    void (*setTexture)(struct SPLTexture*);

    SPLUtil_SetTexture(&mgr->mTextures[data->texture]);

    switch (data->drawType) {
        case 0:
            draw = SPLDraw_Billboard;
            break;
        case 1:
            draw = SPLDraw_DirectionalBillboard;
            break;
        case SPL_DRAW_POLYGON:
            draw = SPLDraw_Polygon;
            break;
    }

    setTexture = data->hasTexAnim ? SPLUtil_SetTexture : SPLUtil_SetTexture_Stub;

    n = system->particles.head;
    if (n != 0) {
        do {
            setTexture(&mgr->mTextures[n->texture]);
            draw(mgr, n);
            n = n->next;
        } while (n != 0);
    }

    if (!data->hasChildResource)
        return;

    SPLUtil_SetTexture(&mgr->mTextures[def->child->texture]);

    switch (def->child->flags.drawType) {
        case 0:
            draw = SPLDraw_Child_Billboard;
            break;
        case 1:
            draw = SPLDraw_Child_DirectionalBillboard;
            break;
        case SPL_DRAW_POLYGON:
            draw = SPLDraw_Child_Polygon;
            break;
    }

    n = system->particles2.head;
    if (n == 0)
        return;
    do {
        draw(mgr, n);
        n = n->next;
    } while (n != 0);
}

void SPLEmitter_Emit(void* self, void* list)
{
    SPLEmitter_EmitParticles(self, list);
}
