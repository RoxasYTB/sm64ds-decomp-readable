#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/swing_state.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/item/item_state.h"
#include "menu/gfx3d/menu_light.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_cursor.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/item/item_viewer.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"
#include "menu/gfx3d/mesh_stage.h"

#define MESH_COLUMNS            15
#define MESH_ROWS               14
#define MESH_WIDTH              FX32_CONST(6.0)
#define MESH_NUM_SWINGS         8
#define MESH_FIRST_SWING_VIEW   0xe
#define MESH_NUM_MATERIALS      2
#define MESH_SETTLE_FRAMES      20
#define MESH_SPRING_SHIFT       2
#define MESH_DRAW_SCALE_Z       1000
#define MESH_WAVE_HOLD_TICKS    120
#define MESH_SWING_OFFSET_SCALE 100
#define MESH_ITEM_SLID_IN       2

#define MESH_POKE_TOUCH          FX32_CONST(1.0)
#define MESH_POKE_TOUCH_LOCKED   3000
#define MESH_POKE_CURSOR         2000
#define MESH_STROKE_SPEED_DIV    30

#define MESH_PALETTE_BLUE        4
#define MESH_PALETTE_ORANGE      5
#define MESH_PALETTE_LILAC       6
#define MESH_PALETTE_TEAL        7
#define MESH_FADE_QUICK_FRAMES   30
#define MESH_FADE_SLOW_FRAMES    60
#define MESH_LIGHT_FADE_FRAMES   30

typedef struct Ov007MeshScene {
    Ov007Mesh* mesh;
    Ov007MeshMaterial* materials[MESH_NUM_MATERIALS];
    Ov007MeshWave* wave;
    Ov007Swing* swings[MESH_NUM_SWINGS];
} Ov007MeshScene;

typedef char Ov007MeshSceneSizeMustBe0x30[sizeof(Ov007MeshScene) == 0x30 ? 1 : -1];

Ov007MeshScene* s_mesh_scene;

int Ov007Mesh::pick_vertex(Ov007Camera* camera, int x, int y, int max_dist)
{
    VecFx32 local;
    camera_unproject(camera, x << 0xc, y << 0xc, -camera->distance, &local);
    {
        Ov007Grid* grid = this->grid;
        return math_find_nearest_point(this->verts, grid->columns * grid->rows, &local, max_dist, 0);
    }
}

void mesh_scene_bind_swing(Ov007Camera* camera, int idx)
{
    Ov007Sprite* e = g_menu_work->item_views[idx + MESH_FIRST_SWING_VIEW]->sprite;
    Ov007Swing* swing = s_mesh_scene->swings[idx];

    Ov007Sprite buf = *e;
    buf.depth = -camera->distance;
    buf.size_for_camera(camera);
    buf.place_in_world(camera);
    swing->place_swing(&buf.pos, buf.world_width, buf.world_height);
    swing->bind_to_mesh(s_mesh_scene->mesh);
}

void mesh_scene_create(void)
{
    int i;
    Ov007MeshMaterial* w;
    u8* bp;
    Ov007MeshMaterial* ret;

    if (s_mesh_scene != 0)
        return;

    s_mesh_scene = (Ov007MeshScene*)menu_mem_alloc(0, sizeof(Ov007MeshScene));
    s_mesh_scene->mesh = mesh_create(MESH_COLUMNS, MESH_ROWS, MESH_WIDTH, &g_mesh_template);

    w = g_mesh_material_templates;
    bp = g_mesh_material_texture_ids;
    for (i = 0; i < MESH_NUM_MATERIALS; i++) {
        ret = mesh_material_create(w);
        w++;
        s_mesh_scene->materials[i] = ret;
        s_mesh_scene->materials[i]->texture = (struct Ov007Texture*)g_menu_work->textures[*bp];
        bp++;
    }

    s_mesh_scene->wave = Ov007MeshWave::create(&g_mesh_wave_template);

    for (i = 0; i < MESH_NUM_SWINGS; i++) {
        s_mesh_scene->swings[i] = g_mesh_swing_template.create_swing();
        mesh_scene_bind_swing(g_menu_work->cameras[0], i);
    }

    for (i = 0; i <= 2; i++) {
        g_menu_work->number_sprites[i] = number_sprite_create(i);
    }

    for (i = 0; i < MESH_SETTLE_FRAMES; i++) {
        mesh_scene_update();
    }
}

void mesh_scene_destroy(void)
{
    int i;
    Ov007MeshScene* g;

    g = s_mesh_scene;
    if (g == 0) {
        return;
    }

    {
        Ov007Mesh* mesh = g->mesh;
        if (mesh != 0) {
            mesh_destroy(mesh);
            s_mesh_scene->mesh = 0;
        }
    }

    {
        Ov007MeshWave* wave = s_mesh_scene->wave;
        if (wave != 0) {
            wave->destroy();
            s_mesh_scene->wave = 0;
        }
    }

    for (i = 0; i < MESH_NUM_MATERIALS; i++) {
        if (s_mesh_scene->materials[i] != 0) {
            menu_mem_free(s_mesh_scene->materials[i]);
            s_mesh_scene->materials[i] = 0;
        }
    }

    for (i = 0; i < MESH_NUM_SWINGS; i++) {
        s_mesh_scene->swings[i]->free_swing();
    }

    for (i = 0; i <= 2; i++) {
        if (g_menu_work->number_sprites[i] != 0) {
            g_menu_work->number_sprites[i]->destroy();
            g_menu_work->number_sprites[i] = 0;
        }
    }

    menu_mem_free(s_mesh_scene);
    s_mesh_scene = 0;
}

void mesh_scene_update(void)
{
    s16 palette;
    int diffuse_target;
    int ambient_target;
    Ov007Mesh* mesh;

    mesh = s_mesh_scene->mesh;

    if (g_menu_work->touch->cur.touch != 0) {
        int strength;
        if (input_lock_is_set(0) == 0)
            strength = MESH_POKE_TOUCH;
        else
            strength = MESH_POKE_TOUCH_LOCKED;
        if (g_menu_work->touch->held_frames != 0) {
            int dy = g_menu_work->touch->delta_y;
            int dx = g_menu_work->touch->delta_x;
            int speed = FX_DivS32(FX_Sqrt((dx * dx + dy * dy) << 12), MESH_STROKE_SPEED_DIV);
            int t = FX_MUL(strength, speed);
            if (t >= FX32_CONST(1.0))
                t = FX32_CONST(1.0);
            strength = (((s64)t * t) >> 12);
        }
        mesh_scene_poke(g_menu_work->touch->cur.x, g_menu_work->touch->cur.y, strength);
    } else {
        Ov007MenuState* cursor = cursor_get_state();
        int state;
        if (cursor->state_ticks == 0) {
            state = cursor->current_state;
            if (state >= 0 && state < MENU_ITEM_VIEW_COUNT) {
                state = cursor->previous_state;
                if (state >= 0 && state < MENU_ITEM_VIEW_COUNT) {
                    Ov007ItemView* view = g_menu_work->item_views[state];
                    Ov007Item* item = view->item;
                    mesh_scene_poke(item->pos_x >> 0xc, item->pos_y >> 0xc, MESH_POKE_CURSOR);
                }
            }
        }
    }

    s_mesh_scene->wave->Update(mesh);
    mesh_step_springs(mesh, MESH_SPRING_SHIFT);

    for (int i = 0; i < MESH_NUM_SWINGS; i++) {
        Ov007Swing* swing = s_mesh_scene->swings[i];
        Ov007ItemView* view = g_menu_work->item_views[i + MESH_FIRST_SWING_VIEW];
        if (view->item->state->state_work == MESH_ITEM_SLID_IN)
            mesh_scene_bind_swing(g_menu_work->cameras[0], i);
        if (view->item->visible != 0) {
            swing->step_swing(MESH_SPRING_SHIFT);
            swing->get_sprite_offset(&view->sprite->pos_offset, &view->sprite->rot_x, &view->sprite->rot_y);
            view->sprite->pos_offset.x = FX_MUL(view->sprite->pos_offset.x, MESH_SWING_OFFSET_SCALE);
            view->sprite->pos_offset.y = FX_MUL(view->sprite->pos_offset.y, MESH_SWING_OFFSET_SCALE);
        }
    }

    int fade_frames;
    switch (g_menu_work->states[STATES_STEP]->current_state) {
        case FILE_ACTION_BUTTONS:
        case FILE_SLOTS:
        case FILE_LEAVE:
        case FILE_CHOICE_READY:
            palette = MESH_PALETTE_BLUE;
            fade_frames = MESH_FADE_QUICK_FRAMES;
            diffuse_target = GX_RGB(31, 31, 31);
            ambient_target = GX_RGB(0, 0, 18);
            break;
        case FILE_RECORDS_WAIT:
        case FILE_RECORDS_PICK:
        case FILE_RECORDS_SHOW:
        case FILE_RECORDS_SWITCH:
        case FILE_RECORDS_HIDE:
            palette = MESH_PALETTE_ORANGE;
            fade_frames = MESH_FADE_SLOW_FRAMES;
            diffuse_target = GX_RGB(28, 26, 21);
            ambient_target = GX_RGB(24, 11, 0);
            break;
        case FILE_COPY_PICK:
        case FILE_COPY_RUN:
            palette = MESH_PALETTE_LILAC;
            fade_frames = MESH_FADE_SLOW_FRAMES;
            diffuse_target = GX_RGB(26, 24, 24);
            ambient_target = GX_RGB(31, 29, 31);
            break;
        case FILE_ERASE_PICK:
        case FILE_ERASE_RUN:
            fade_frames = MESH_FADE_SLOW_FRAMES;
            diffuse_target = GX_RGB(31, 31, 31);
            ambient_target = GX_RGB(0, 15, 18);
            palette = MESH_PALETTE_TEAL;
            break;
        default:
            break;
    }

    menu_fade_toon_palette(palette, fade_frames);

    {
        Ov007MeshMaterial* mat = s_mesh_scene->materials[1];
        int ticks = g_menu_work->palette_state->state_ticks;
        u16* diffuse = &mat->diffuse;
        u16* ambient = &mat->ambient;
        int ratio = progress_ratio(ticks, fade_frames);
        *diffuse = color_blend(ratio, *diffuse, diffuse_target);
        *ambient = color_blend(ratio, *ambient, ambient_target);
    }

    {
        int ratio;
        Ov007MenuState* file_state = g_menu_work->states[STATES_BUTTONS];
        int color = GX_RGB(31, 31, 31);
        ratio = FX32_CONST(1.0);
        int state = file_state->current_state;
        if (state == BUTTONS_RECORDS) {
            color = GX_RGB(15, 15, 15);
            ratio = progress_ratio(file_state->state_ticks, MESH_LIGHT_FADE_FRAMES);
        } else if (state == BUTTONS_RECORDS_PICK) {
            ratio = progress_ratio(file_state->state_ticks, MESH_LIGHT_FADE_FRAMES);
        }
        g_menu_work->lights[0]->color = color_blend(ratio, g_menu_work->lights[0]->color, color);
    }
}

void mesh_scene_draw(void)
{
    VecFx32 v = g_mesh_draw_origin;
    v.z += FX32_CONST(0.125);
    mesh_draw(s_mesh_scene->mesh, s_mesh_scene->materials[0], &v, MESH_DRAW_SCALE_Z, 1);
    mesh_update_normals(s_mesh_scene->mesh);
    v.z += FX32_CONST(0.125);
    mesh_draw(s_mesh_scene->mesh, s_mesh_scene->materials[1], &v, MESH_DRAW_SCALE_Z, 1);
}

void mesh_scene_poke(int x, int y, int strength)
{
    Ov007Mesh* mesh = s_mesh_scene->mesh;
    Ov007Camera* camera = g_menu_work->cameras[0];
    int res = mesh->pick_vertex(camera, x, y, -1);
    if (res == -1)
        return;
    {
        int m = FX_ModS32(res, mesh->grid->columns);
        int d = FX_DivS32(res, mesh->grid->columns);
        mesh_push(mesh, m, d, strength);
    }
    s_mesh_scene->wave->delay = MESH_WAVE_HOLD_TICKS;
}
