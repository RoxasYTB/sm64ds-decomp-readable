#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/sprite_group.h"
#include "engine/math/vector3_s16.h"
#include "engine/model/model_base.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_vector.h"
#include "nitro/gx/gx_shared.h"
#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_file_ids.h"
#include "menu/core/figure_view.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "nnsys/spl/spl_particle_layout.h"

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

typedef struct Vec3SWords {
    s16 w[3];
} Vec3SWords;

typedef struct TrackingRecord TrackingRecord;
struct TrackingRecord {
    short screen_x;
    short screen_y;

    short life_scale;

    unsigned char priority : 2;
    unsigned char flags : 6;
    unsigned char pad_07;
    void* particle;
};

typedef char TrackingRecordSizeMustBe0xc[sizeof(TrackingRecord) == 0xc ? 1 : -1];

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

typedef char GXOamAffineSizeMustBe0x20[sizeof(GXOamAffine) == 0x20 ? 1 : -1];

typedef struct Ov007ParticleSprites {
    Ov007SpriteGroup* group;
    TrackingRecord* tracking;

    int affine[PARTICLE_AFFINE_COUNT][4];
} Ov007ParticleSprites;

typedef char Ov007ParticleSpritesSizeMustBe0x108[sizeof(Ov007ParticleSprites) == 0x108 ? 1 : -1];

Ov007ParticleSprites* s_particle_sprites;

void Ov007Figure::aim_particles()
{
    struct ModelComponents* comps = this->model->model;
    Matrix4x3* bone0_value = comps->transforms;
    int* row = bone0_value->r.m[2];
    int yaw;
    VecFx16 motion;
    Particle::System* sys;
    int frames;
    int vel;
    int speed;
    VecFx32* pos = &bone0_value->t;
    yaw = FX_Atan2(row[0], row[2]);
    motion.x = (pos->x - this->prev_pos.x);
    motion.y = (pos->y - this->prev_pos.y);
    motion.z = (pos->z - this->prev_pos.z);
    if (this->model->anim_tick != 0) {
        this->yaw = yaw;
        *(Vec3Words*)&this->prev_pos = *(Vec3Words*)pos;
    }
    sys = (Particle::System*)menu_effect_get_system(this->particle_index);
    {
        Ov007Model* m = this->model;
        if (m->visible != 0 && (unsigned)m->bone_anim->state <= 1) {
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
                *(Vec3SWords*)&sys->direction = *(Vec3SWords*)&motion;
                vel = (short)FX_MUL(speed, FIGURE_PARTICLE_MAX_VEL);
            }
            sys->emitInterval = (((frames << 2) >> 12) + 1);
            sys->callbackVelocity = vel;
            sys->stop_generate = 0;
            *(Vec3Words*)&sys->position = *(Vec3Words*)pos;
        } else {
            sys->stop_generate = 1;
        }
    }
}

Ov007Figure* figure_create(int index, int figure_index)
{
    Ov007Figure* fig;
    BMDFile* file;
    int flags;

    fig = (Ov007Figure*)menu_mem_alloc(0, sizeof(Ov007Figure));
    fig->index = index;
    fig->figure_index = figure_index;

    fig->particle_index = (int)((index == 0) ? (char*)0 : (char*)1);

    file = (BMDFile*)file_cache_get(FILE_CACHE_FACE_DEMO_MARIOSTAR_BMD);
    g_figure_star_anim_files[index][0]
            = (BCAFile*)file_cache_get(g_figure_star_anim_slots[figure_index][index]);
    g_figure_star_anim_files[index][1] = (BCAFile*)file_cache_get(
            menu_is_first_boot_with_no_save() != 0 ? FILE_CACHE_OPENING_STAR_BCA
                                                   : FILE_CACHE_OPENING_STAR_SHORT_BCA
    );

    flags = OV007_MODEL_HALF_RATE_FILL;
    if (index == 1)
        flags |= OV007_MODEL_SKIP_TEXPAL;
    fig->model = model_create(file, flags);
    model_bind_bone_anims(fig->model, g_figure_star_anim_files[index], FIGURE_NUM_ANIM_FILES);

    fig->yaw = 0;
    fig->prev_pos.z = 0;
    fig->prev_pos.y = fig->prev_pos.z;
    fig->prev_pos.x = fig->prev_pos.y;
    fig->update = 0;
    return fig;
}

void Ov007Figure::destroy_figure()
{
    file_cache_release(FILE_CACHE_FACE_DEMO_MARIOSTAR_BMD);
    file_cache_release(g_figure_star_anim_slots[this->figure_index][this->index]);
    file_cache_release(FILE_CACHE_OPENING_STAR_BCA);
    if (this->model != 0) {
        model_destroy(this->model);
        this->model = 0;
    }
    menu_mem_free(this);
}

void Ov007Figure::pose_figure(Ov007Model* owner, void* view_matrix)
{
    switch (owner->bone_anim->anim) {
        case 0:
            break;
        case MENU_MODEL_ANIM_TAP:
        case MENU_MODEL_ANIM_DIALOG: {
            Ov007Model* m = this->model;
            if (m->visible != 0)
                m->visible = 0;
            break;
        }
    }

    {
        Ov007Model* m = this->model;
        if (m->visible != 0 && this->index == 1 && this->figure_index == 0)
            m->visible = 0;
    }

    model_update(this->model, view_matrix);
    if (this->update != 0)
        this->update(this);
    aim_particles();
}

void Ov007Figure::start_anim(int anim, int a2)
{
    model_start_bone_anim(this->model, anim, a2);
    this->model->visible = 1;
    this->model->anim_tick = 1;
}

int Ov007Figure::hold_anim()
{
    s32* state = &this->model->bone_anim->state;
    if (*state == 0) {
        *state = 1;
        return 1;
    }
    return *state;
}

static inline int blend_fx(int from, int to, int t)
{
    return (int)(((s64)(FX32_CONST(1.0) - t) * from + (s64)t * to) >> 12);
}

void particle_sprites_init_affine(void)
{
    int i;
    for (i = 0; i < PARTICLE_AFFINE_COUNT; i++) {
        int* m = s_particle_sprites->affine[i];
        int t = FX_DivS32(i * FX32_CONST(1.0), PARTICLE_AFFINE_UNSCALED);
        int scale = FX_Inv(blend_fx(PARTICLE_AFFINE_MIN_Q12, FX32_CONST(1.0), t));
        m[0] = scale;
        m[1] = 0;
        m[2] = 0;
        m[3] = scale;
    }
}

Ov007Figure* figure_get_shown(void)
{
    Ov007Work* work = g_menu_work;
    Ov007AnimPlayer* r2;
    Ov007Figure* res = 0;
    if (work->model_ready == 0)
        return res;
    r2 = work->model->bone_anim;
    if (r2->anim == 0) {
        if (r2->frame >= FIGURE_ALT_FIGURE_FRAME) {
            if (work->figure_index == 1)
                return work->alt_figure;
        }
        return work->figure;
    }
    if (work->states[1]->current_state == TITLE_OPENING)
        res = work->figure;
    return res;
}

void particle_sprites_project_particle(
        void* pos, unsigned short* out_x, unsigned short* out_y, int* out_scale
)
{
    int x;
    int y;

    camera_project(g_menu_work->cameras[0], pos, &x, &y);

    if (g_menu_work->camera_preset == CAMERA_PRESET_OPENING) {
        y = y + FIGURE_SPRITE_Y_OPENING;
    } else {
        y = y + g_figure_sub_screen_y_offsets[g_menu_work->figure_index];
    }

    *out_x = x;
    *out_y = y;
    *out_scale = PARTICLE_LIFE_SCALE_FULL;
}

void particle_sprites_track_particles(void* system, Ov007SpriteGroup* grp)
{
    int i;
    int priority;
    Ov007OamNode* extra;
    TrackingRecord* rec;
    Ov007SpriteItem* item;

    extra = grp->extra->node;
    if (extra->visible != 0)
        priority = extra->priority;
    else
        priority = PARTICLE_TRACK_MASK_NONE_EXTRA;
    Particle_UpdateTracking(
            system,
            s_particle_sprites->tracking,
            *grp->layout,
            (u8)priority,
            (void*)&particle_sprites_project_particle
    );

    for (i = 0; i < *grp->layout; i++) {
        item = grp->items[i];
        rec = &s_particle_sprites->tracking[i];
        item->node->visible = rec->particle != 0;
        item->node->x = rec->screen_x << 12;
        item->node->y = rec->screen_y << 12;
        item->node->priority = rec->priority;
        item->node->affine_index = (rec->life_scale << 4) >> 12;
        if (rec->particle != 0)
            item->cull_offscreen();
    }
}

void particle_sprites_create(void)
{
    Ov007SpriteBank** banks;
    Ov007SpriteItem* item;
    int i;

    banks = g_menu_work->display->sprite_banks;

    s_particle_sprites = (Ov007ParticleSprites*)menu_mem_alloc(0, sizeof(Ov007ParticleSprites));
    s_particle_sprites->group = Ov007SpriteGroup::create(&g_particle_sprite_layout, PARTICLE_EXTRA_ANIMS);

    s_particle_sprites->tracking = (TrackingRecord*)menu_mem_alloc(
            g_particle_sprites_heap_name, g_particle_sprite_layout * sizeof(TrackingRecord)
    );

    s_particle_sprites->group->add_to_list(g_menu_work->display->oam_list_sub);

    for (i = 0; i < s_particle_sprites->group->layout[0]; i++) {
        item = s_particle_sprites->group->items[i];
        item->node->anims[0] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_ITEM];
        item->margin = PARTICLE_ITEM_MARGIN;
        sprite_set_animation(item->node, 0, 1, 0, 0);
        ParticleTrack_Clear((char*)&s_particle_sprites->tracking[i]);
    }

    item = s_particle_sprites->group->extra;
    item->node->anims[0] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_EXTRA_FIRST];
    item->node->anims[1] = &banks[PARTICLE_SPRITE_BANK]->anims[PARTICLE_ANIM_EXTRA_SECOND];
    item->margin = PARTICLE_EXTRA_MARGIN;

    particle_sprites_init_affine();
}

void particle_sprites_destroy(void)
{
    if (s_particle_sprites == 0)
        return;
    if (s_particle_sprites->tracking != 0) {
        menu_mem_free(s_particle_sprites->tracking);
        s_particle_sprites->tracking = 0;
    }
    if (s_particle_sprites->group != 0) {
        s_particle_sprites->group->destroy();
        s_particle_sprites->group = 0;
    }
    menu_mem_free(s_particle_sprites);
    s_particle_sprites = 0;
}

void particle_sprites_copy_affine(void)
{
    GXOamAttr* oam = (GXOamAttr*)g_menu_work->display->oam_sub;
    int i;
    if (menu_effect_get_system(0) == 0)
        return;
    if (menu_effect_get_system(1) == 0)
        return;
    for (i = 0; i < PARTICLE_AFFINE_COUNT; i++) {
        int* s = s_particle_sprites->affine[i];
        GXOamAffine* d = (GXOamAffine*)(oam + i * 4);
        d->PA = (s[0] >> 4);
        d->PB = (s[1] >> 4);
        d->PC = (s[2] >> 4);
        d->PD = (s[3] >> 4);
    }
}

static inline Matrix4x3* bone0(Ov007Figure* fig)
{
    return fig->model->model->transforms;
}

int particle_sprites_update(void)
{
    int model_visible = 0;
    int shown;
    Ov007OamNode* node;
    void* system = 0;
    Ov007Figure* fig;
    int particle_index;
    int screen_x, screen_y;

    node = s_particle_sprites->group->extra->node;
    fig = figure_get_shown();

    if (fig == 0) {
        particle_index = g_last_particle_index;
    } else {
        u8 kind = fig->figure_index;
        VecFx32* pos;

        switch (kind) {
            case 0:
                if (node->anim_index != 0)
                    sprite_set_animation(node, 0, 1, 0, 0);
                break;
            case 1: {
                int frame = fig->model->bone_anim->frame;
                if (frame >= FIGURE_STAR_SPRITE_FRAME) {
                    if (node->anim_index != 1)
                        sprite_set_animation(node, 1, 1, 0, 0);
                } else {
                    if (node->anim_index != 0)
                        sprite_set_animation(node, 0, 1, 0, 0);
                }
            } break;
        }

        pos = &bone0(fig)->t;
        camera_project(g_menu_work->cameras[0], pos, &screen_x, &screen_y);

        if (g_menu_work->camera_preset == CAMERA_PRESET_OPENING)
            screen_y += FIGURE_SPRITE_Y_OPENING;
        else
            screen_y += g_figure_sub_screen_y_offsets[g_menu_work->figure_index];

        {
            int x = (short)screen_x << 12;
            int y = (short)screen_y << 12;
            node->x = x;
            node->y = y;
        }

        {
            int* row = bone0(fig)->r.m[2];
            int yaw = FX_Atan2(row[0], row[2]);
            int turn = FX_DivS32(yaw << 12, 0xffff);
            unsigned int scale = ((turn * FIGURE_YAW_SPRITE_FRAMES) >> 12) & 0xff;
            if (scale >= FIGURE_YAW_SPRITE_FRAMES)
                scale = FIGURE_YAW_SPRITE_FRAMES - 1;
            if (node->anim_index == 0)
                sprite_set_animation(node, 0, 0, 0, scale);
        }

        if (node->anim_index == 0)
            node->affine_index = PARTICLE_AFFINE_UNSCALED;
        else
            node->affine_index = -1;

        if (pos->z > 0)
            node->priority = PARTICLE_PRIORITY_Z_POS;
        else
            node->priority = PARTICLE_PRIORITY_Z_NEG;

        model_visible = fig->model->visible;
        particle_index = fig->particle_index;
    }

    g_last_particle_index = particle_index;
    if (particle_index != -1)
        system = menu_effect_get_system(particle_index);

    if (system != 0) {
        Ov007OamNode* q = s_particle_sprites->group->root;
        if (q->visible == 0)
            q->visible = 1;
        particle_sprites_track_particles(system, s_particle_sprites->group);
    } else {
        Ov007OamNode* q = s_particle_sprites->group->root;
        if (q->visible != 0)
            q->visible = 0;
    }

    s_particle_sprites->group->extra->cull_offscreen();

    shown = node->visible;
    if (shown != 0 && model_visible != 0)
        shown = 1;
    else
        shown = 0;
    node->visible = shown;
    return shown;
}

extern const u16 g_figure_sub_screen_y_offsets[2] = { 0x136, 0xf2 };
extern const int g_figure_star_anim_slots[2][2] = {
    11,
    0,
    12,
    13,
};
int g_last_particle_index = 0xffffffff;
char g_particle_sprites_heap_name[] = { '2', 'D', 'E', 'f', 'f', 'e', 'c', 't', 0, 0, 0, 0 };
