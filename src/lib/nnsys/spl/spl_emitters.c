#include "nnsys/spl/spl_private.h"

#define SPL_DRAW_BILLBOARD 0
#define SPL_DRAW_DIRECTIONAL_BILLBOARD 1
#define SPL_DRAW_POLYGON   2
#define SPL_DRAG_BASE      0x180

void spl_util_set_texture(struct SplTexture* self)
{
    struct SplTextureParam p = self->param;
    G3_TexImageParam(p.fmt, GX_TEXGEN_TEXCOORD, p.tex_size_s, p.tex_size_t, p.repeat, p.flip, p.color0, self->texAddr);
    G3_TexPlttBase(self->pltAddr, p.fmt);
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_Scale(self->width << 12, self->height << 12, 0);
    G3_MtxMode(GX_MTXMODE_POSITION);
}

void spl_util_set_texture_stub(struct SplTexture* texture)
{ }

struct H2 {
    u16 a, b;
};

void spl_emitter_init(SplSystem* origin_ptr, void* definition, struct FxVec3* position_ptr)
{
    origin_ptr->m_definition = definition;
    origin_ptr->callback_flags = 0;
    origin_ptr->position = *position_ptr;
    origin_ptr->velocity.z = 0;
    origin_ptr->velocity.y = origin_ptr->velocity.z;
    origin_ptr->velocity.x = origin_ptr->velocity.y;
    origin_ptr->age = 0;
    origin_ptr->callback_value = 0;
    {
        SplParticleData* s = origin_ptr->m_definition->data;
        *(struct H2*)&origin_ptr->direction = *(struct H2*)s->axis;
        origin_ptr->direction.z = s->axis[2];
        origin_ptr->emit_radius = origin_ptr->m_definition->data->emit_radius;
        origin_ptr->callback_param = origin_ptr->m_definition->data->callback_param;
        origin_ptr->callback_velocity = origin_ptr->m_definition->data->callback_velocity;
        origin_ptr->callback_scale = origin_ptr->m_definition->data->callback_scale;
        origin_ptr->particle_lifetime = origin_ptr->m_definition->data->particle_lifetime;
        origin_ptr->emit_interval = origin_ptr->m_definition->data->emit_interval;
        origin_ptr->base_alpha = origin_ptr->m_definition->data->base_alpha;
    }
    origin_ptr->previous = 0;
    origin_ptr->next = origin_ptr->previous;
    origin_ptr->particles2.head = 0;
    origin_ptr->particles.head = origin_ptr->particles2.head;
    origin_ptr->particles2.count = 0;
    origin_ptr->particles.count = origin_ptr->particles2.count;
    origin_ptr->callback = 0;
    origin_ptr->spare_a = 0;
    origin_ptr->spare_b = 0;
}

typedef void (*Cb1)(void*, void*, int);
typedef void (*Cb2)(u32, void*, void*);

typedef struct {
    Cb1 irq_handler;
    u32 data;
} ent1;

typedef struct {
    Cb2 irq_handler;
    u32 data;
} ent2;

typedef struct PtclNode {
    struct PtclNode* next;
    void* prev;
    FxVec3 base_position;
    FxVec3 offset;
    FxVec3 velocity;
    u16 lifetime;
    u16 age;
    u8 pad_30[0x6];
    u16 angle;
    s16 angular_speed;
    u8 pad_3a[0x2];
    u16 loopTimeFactor;
    u16 lifeRateFactor;
} PtclNode;

typedef struct {
    PtclNode* head;
    s32 count;
} ptcl_list;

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
    u32 follow_emitter : 1;
    u32 hasChildResource : 1;
    u32 : 15;
} update_flags;

typedef struct {
    update_flags flags;
    u8 pad_04[0x24];
    u16 emitter_life_time;
    u8 pad_2a[0x8];
    u8 air_resistance;
} update_data;

typedef struct {
    u16 uses_behaviors : 1;
    u16 hasScaleAnim : 1;
    u16 hasAlphaAnim : 1;
    u16 rotationType : 2;
    u16 follow_emitter : 1;
    u16 : 10;
} update_child_flags;

typedef struct {
    update_child_flags flags;
    u8 pad_02[0xb];
    u8 emission_delay;
    u8 emission_interval;
} update_child;

typedef struct {
    u8 pad_00[0x8];
    u16 loop : 1;
    u16 : 15;
} refresh_scale_anim;

typedef struct {
    u8 pad_00[0x8];
    u16 randomStartColor : 1;
    u16 loop : 1;
    u16 : 14;
} update_color_anim;

typedef struct {
    u8 pad_00[0x2];
    u16 randomRange : 8;
    u16 loop : 1;
    u16 : 7;
} update_alpha_anim;

typedef struct {
    u8 pad_00[0x8];
    u32 frameCount : 8;
    u32 step : 8;
    u32 randomizeInit : 1;
    u32 loop : 1;
    u32 : 14;
} update_tex_anim;

typedef struct {
    update_data* data;
    refresh_scale_anim* scaleAnim;
    update_color_anim* colorAnim;
    update_alpha_anim* alphaAnim;
    update_tex_anim* texAnim;
    update_child* child;
    ent2* behaviors;
    u16 behavior_count;
} update_def;

typedef struct {
    void* next;
    void* previous;
    ptcl_list particles;
    ptcl_list particles2;
    update_def* def;
    u32 terminate : 1;
    u32 stop_generate : 1;
    u32 : 30;
    FxVec3 position;
    FxVec3 velocity;
    u16 age;
    u8 pad_3a[0x1e];
    u8 emit_interval;
    u8 pad_59[0xf];
    void (*callback)(void*);
} ptcl_system;

typedef struct {
    u8 pad_00[0x14];
    ptcl_list freeParticles;
} ptcl_manager;

void spl_emitter_update(void* manager, void* self)
{
    update_def* sb;
    PtclNode* next;
    update_child* cfg;
    s32 drag_factor;
    s32 follow_emitter;
    s32 emit_children;
    PtclNode* child_next;
    update_flags flags;
    u16 emitter_life_time;
    u16 behavior_count;
    PtclNode* node;
    u8 time[2];
    ent1 table1[4];
    ent1 table_b[4];
    s32 accel[3];
    update_data* data;
    int child_time;
    s32 index;
    s32 num_items;
    ptcl_system* spl_system = (ptcl_system*)self;
    ptcl_manager* mgr = (ptcl_manager*)manager;

    sb = spl_system->def;
    cfg = sb->child;
    data = sb->data;
    flags = data->flags;
    index = 0;
    num_items = 0;
    drag_factor = data->air_resistance + SPL_DRAG_BASE;
    emitter_life_time = data->emitter_life_time;
    behavior_count = sb->behavior_count;

    if (emitter_life_time == 0 || spl_system->age < emitter_life_time) {
        if (spl_system->age % spl_system->emit_interval == 0) {
            if (!spl_system->terminate && !spl_system->stop_generate) {
                spl_emitter_emit_particles(self, (SplList*)&mgr->freeParticles);
            }
        }
    }

    if (flags.hasScaleAnim) {
        table1[num_items].irq_handler = (Cb1)spl_anim_scale;
        table1[num_items++].data = sb->scaleAnim->loop;
    }
    if (flags.hasColorAnim) {
        update_color_anim* anim = sb->colorAnim;
        if (!anim->randomStartColor) {
            table1[num_items].irq_handler = (Cb1)spl_anim_color;
            table1[num_items++].data = anim->loop;
        }
    }
    if (flags.hasAlphaAnim) {
        table1[num_items].irq_handler = (Cb1)spl_anim_alpha;
        table1[num_items++].data = sb->alphaAnim->loop;
    }
    if (flags.hasTexAnim) {
        update_tex_anim* anim = sb->texAnim;
        if (!anim->randomizeInit) {
            table1[num_items].irq_handler = (Cb1)spl_anim_texture;
            table1[num_items].data = anim->loop;
            num_items += 1;
        }
    }

    node = spl_system->particles.head;
    if (node != 0) {
        follow_emitter = flags.follow_emitter;
        emit_children = flags.hasChildResource;
        do {
            u16 ratio;
            s32 inner;

            next = node->next;
            ratio = node->age;

            time[0] = (u8)((node->lifeRateFactor * ratio) >> 8);
            time[1] = (u8)((node->loopTimeFactor * ratio) >> 8);

            index = 0;
            if (num_items > 0) {
                do {
                    table1[index].irq_handler(node, sb, time[table1[index].data]);
                    index += 1;
                } while (index < num_items);
            }

            inner = 0;
            accel[2] = 0;
            accel[1] = 0;
            accel[0] = 0;

            if (follow_emitter != 0) {
                node->base_position = spl_system->position;
            }

            if ((s32)behavior_count > 0) {
                do {
                    ent2* tbl2 = sb->behaviors;
                    tbl2[inner].irq_handler(tbl2[inner].data, node, &accel[0]);
                    inner += 1;
                } while (inner < behavior_count);
            }

            node->angle += node->angular_speed;
            node->velocity.x = (node->velocity.x * drag_factor) >> 9;
            node->velocity.y = (node->velocity.y * drag_factor) >> 9;
            node->velocity.z = (node->velocity.z * drag_factor) >> 9;
            node->velocity.x += accel[0];
            node->velocity.y += accel[1];
            node->velocity.z += accel[2];
            node->offset.x += node->velocity.x + spl_system->velocity.x;
            node->offset.y += node->velocity.y + spl_system->velocity.y;
            node->offset.z += node->velocity.z + spl_system->velocity.z;

            if (emit_children != 0) {
                u16 life = node->age;
                s32 lifetime_fx = node->lifetime << 12;
                s32 delay_fx = (cfg->emission_delay + 1) << 12;
                s32 delay_age = FX_MUL(lifetime_fx, delay_fx);
                s32 age_after_delay = (life << 12) - (delay_age >> 8);
                if (life != 0 && age_after_delay >= 0
                    && ((age_after_delay >> 12) % cfg->emission_interval) == 0) {
                    spl_emitter_emit_children((SplElement*)node, self, (SplList*)&mgr->freeParticles);
                }
            }

            node->age++;
            if (node->age > node->lifetime) {
                spl_list_push_front(
                        (SplList*)&mgr->freeParticles,
                        (SplNode*)spl_list_erase((SplList*)&spl_system->particles, (SplNode*)node)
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
            table_b[0].irq_handler = (Cb1)spl_anim_child_scale;
            table_b[0].data = 0;
            n2 += 1;
        }
        if (cfg->flags.hasAlphaAnim) {
            table_b[n2].irq_handler = (Cb1)spl_anim_child_alpha;
            table_b[n2].data = 0;
            n2 += 1;
        }
        child = spl_system->particles2.head;
        if (!cfg->flags.uses_behaviors) {
            behavior_count = 0;
        }

        if (child != 0) {
            do {
                u16 lifetime;
                u16 age;

                age = child->age;
                child_next = child->next;
                lifetime = child->lifetime;
                time[0] = (u8)((age << 8) / lifetime);

                k = 0;
                if (n2 > 0) {
                    child_time = time[0];
                    do {
                        table_b[k].irq_handler(child, sb, child_time);
                        k += 1;
                    } while (k < n2);
                }

                k = 0;
                accel[2] = 0;
                accel[1] = 0;
                accel[0] = 0;

                if (cfg->flags.follow_emitter) {
                    child->base_position = spl_system->position;
                }

                if ((s32)behavior_count > 0) {
                    do {
                        ent2* tbl2 = sb->behaviors;
                        tbl2[k].irq_handler(tbl2[k].data, child, &accel[0]);
                        k += 1;
                    } while (k < behavior_count);
                }

                child->angle += child->angular_speed;
                child->velocity.x = (child->velocity.x * drag_factor) >> 9;
                child->velocity.y = (child->velocity.y * drag_factor) >> 9;
                child->velocity.z = (child->velocity.z * drag_factor) >> 9;
                child->velocity.x += accel[0];
                child->velocity.y += accel[1];
                child->velocity.z += accel[2];
                child->offset.x += child->velocity.x + spl_system->velocity.x;
                child->offset.y += child->velocity.y + spl_system->velocity.y;
                child->offset.z += child->velocity.z + spl_system->velocity.z;
                child->age++;

                if (child->age > child->lifetime) {
                    spl_list_push_front(
                            (SplList*)&mgr->freeParticles,
                            (SplNode*)spl_list_erase((SplList*)&spl_system->particles2, (SplNode*)child)
                    );
                }

                child = child_next;
            } while (child_next != 0);
        }
    }

    spl_system->age++;

    {
        void (*cb)(void*) = spl_system->callback;
        if (cb == 0) {
            return;
        }
        cb(self);
    }
}

void spl_manager_do_draw(void* self)
{
    SplManagerView* mgr = self;
    SplSystem* system = mgr->mCurrentSystem;
    SplParticleDef* def = system->m_definition;
    SplElement* num_items;
    SplParticleData* data = def->data;
    void (*draw)(SplManagerView*, SplElement*) = 0;
    void (*set_texture)(struct SplTexture*);

    spl_util_set_texture(&mgr->mTextures[data->texture]);

    switch (data->drawType) {
        case 0:
            draw = spl_draw_billboard;
            break;
        case 1:
            draw = spl_draw_directional_billboard;
            break;
        case SPL_DRAW_POLYGON:
            draw = spl_draw_polygon;
            break;
    }

    set_texture = data->hasTexAnim ? spl_util_set_texture : spl_util_set_texture_stub;

    num_items = system->particles.head;
    if (num_items != 0) {
        do {
            set_texture(&mgr->mTextures[num_items->texture]);
            draw(mgr, num_items);
            num_items = num_items->next;
        } while (num_items != 0);
    }

    if (!data->hasChildResource)
        return;

    spl_util_set_texture(&mgr->mTextures[def->child->texture]);

    switch (def->child->flags.drawType) {
        case 0:
            draw = spl_draw_child_billboard;
            break;
        case 1:
            draw = spl_draw_child_directional_billboard;
            break;
        case SPL_DRAW_POLYGON:
            draw = spl_draw_child_polygon;
            break;
    }

    num_items = system->particles2.head;
    if (num_items == 0)
        return;
    do {
        draw(mgr, num_items);
        num_items = num_items->next;
    } while (num_items != 0);
}

void spl_emitter_emit(void* self, void* list)
{
    spl_emitter_emit_particles(self, list);
}
