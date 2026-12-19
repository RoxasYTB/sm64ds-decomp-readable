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
    Ov007Mesh *mesh;
    Ov007MeshMaterial *materials[MESH_NUM_MATERIALS];
    Ov007MeshWave *wave;
    Ov007Swing *swings[MESH_NUM_SWINGS];
} Ov007MeshScene;

typedef char Ov007MeshScene_size_must_be_0x30[sizeof(Ov007MeshScene) == 0x30 ? 1 : -1];

Ov007MeshScene *sMeshScene;

int Ov007Mesh::PickVertex(Ov007Camera *camera, int x, int y, int maxDist) {
    VecFx32 local;
    Camera_Unproject(camera, x << 0xc, y << 0xc, -camera->distance, &local);
    {
        Ov007Grid *grid = this->grid;
        return Math_FindNearestPoint(this->verts, grid->columns * grid->rows, &local, maxDist, 0);
    }
}

void MeshScene_BindSwing(Ov007Camera *camera, int idx) {
    Ov007Sprite *e = gMenuWork->itemViews[idx + MESH_FIRST_SWING_VIEW]->sprite;
    Ov007Swing *swing = sMeshScene->swings[idx];

    Ov007Sprite buf = *e;
    buf.depth = -camera->distance;
    buf.SizeForCamera(camera);
    buf.PlaceInWorld(camera);
    swing->PlaceSwing(&buf.pos, buf.worldWidth, buf.worldHeight);
    swing->BindToMesh(sMeshScene->mesh);
}

void MeshScene_Create(void) {
    int i;
    Ov007MeshMaterial *w;
    u8 *bp;
    Ov007MeshMaterial *ret;

    if (sMeshScene != 0)
        return;

    sMeshScene = (Ov007MeshScene *)MenuMem_Alloc(0, sizeof(Ov007MeshScene));
    sMeshScene->mesh = Mesh_Create(MESH_COLUMNS, MESH_ROWS, MESH_WIDTH, &gMeshTemplate);

    w = gMeshMaterialTemplates;
    bp = gMeshMaterialTextureIds;
    for (i = 0; i < MESH_NUM_MATERIALS; i++) {
        ret = MeshMaterial_Create(w);
        w++;
        sMeshScene->materials[i] = ret;
        sMeshScene->materials[i]->texture = (struct Ov007Texture *)gMenuWork->textures[*bp];
        bp++;
    }

    sMeshScene->wave = Ov007MeshWave::Create(&gMeshWaveTemplate);

    for (i = 0; i < MESH_NUM_SWINGS; i++) {
        sMeshScene->swings[i] = gMeshSwingTemplate.CreateSwing();
        MeshScene_BindSwing(gMenuWork->cameras[0], i);
    }

    for (i = 0; i <= 2; i++) {
        gMenuWork->numberSprites[i] = NumberSprite_Create(i);
    }

    for (i = 0; i < MESH_SETTLE_FRAMES; i++) {
        MeshScene_Update();
    }
}

void MeshScene_Destroy(void) {
    int i;
    Ov007MeshScene *g;

    g = sMeshScene;
    if (g == 0) {
        return;
    }

    {
        Ov007Mesh *mesh = g->mesh;
        if (mesh != 0) {
            Mesh_Destroy(mesh);
            sMeshScene->mesh = 0;
        }
    }

    {
        Ov007MeshWave *wave = sMeshScene->wave;
        if (wave != 0) {
            wave->Destroy();
            sMeshScene->wave = 0;
        }
    }

    for (i = 0; i < MESH_NUM_MATERIALS; i++) {
        if (sMeshScene->materials[i] != 0) {
            MenuMem_Free(sMeshScene->materials[i]);
            sMeshScene->materials[i] = 0;
        }
    }

    for (i = 0; i < MESH_NUM_SWINGS; i++) {
        sMeshScene->swings[i]->FreeSwing();
    }

    for (i = 0; i <= 2; i++) {
        if (gMenuWork->numberSprites[i] != 0) {
            gMenuWork->numberSprites[i]->Destroy();
            gMenuWork->numberSprites[i] = 0;
        }
    }

    MenuMem_Free(sMeshScene);
    sMeshScene = 0;
}

void MeshScene_Update(void) {
    s16 palette;
    int diffuseTarget;
    int ambientTarget;
    Ov007Mesh *mesh;

    mesh = sMeshScene->mesh;

    if (gMenuWork->touch->cur.touch != 0) {
        int strength;
        if (InputLock_IsSet(0) == 0)
            strength = MESH_POKE_TOUCH;
        else
            strength = MESH_POKE_TOUCH_LOCKED;
        if (gMenuWork->touch->heldFrames != 0) {
            int dy = gMenuWork->touch->deltaY;
            int dx = gMenuWork->touch->deltaX;
            int speed = FX_DivS32(FX_Sqrt((dx * dx + dy * dy) << 12), MESH_STROKE_SPEED_DIV);
            int t = FX_MUL(strength, speed);
            if (t >= FX32_CONST(1.0))
                t = FX32_CONST(1.0);
            strength = (((s64)t * t) >> 12);
        }
        MeshScene_Poke(gMenuWork->touch->cur.x, gMenuWork->touch->cur.y, strength);
    } else {
        Ov007MenuState *cursor = Cursor_GetState();
        int state;
        if (cursor->stateTicks == 0) {
            state = cursor->currentState;
            if (state >= 0 && state < MENU_ITEM_VIEW_COUNT) {
                state = cursor->previousState;
                if (state >= 0 && state < MENU_ITEM_VIEW_COUNT) {
                    Ov007ItemView *view = gMenuWork->itemViews[state];
                    Ov007Item *item = view->item;
                    MeshScene_Poke(item->posX >> 0xc, item->posY >> 0xc, MESH_POKE_CURSOR);
                }
            }
        }
    }

    sMeshScene->wave->Update(mesh);
    Mesh_StepSprings(mesh, MESH_SPRING_SHIFT);

    for (int i = 0; i < MESH_NUM_SWINGS; i++) {
        Ov007Swing *swing = sMeshScene->swings[i];
        Ov007ItemView *view = gMenuWork->itemViews[i + MESH_FIRST_SWING_VIEW];
        if (view->item->state->stateWork == MESH_ITEM_SLID_IN)
            MeshScene_BindSwing(gMenuWork->cameras[0], i);
        if (view->item->visible != 0) {
            swing->StepSwing(MESH_SPRING_SHIFT);
            swing->GetSpriteOffset(&view->sprite->posOffset, &view->sprite->rotX,
                                       &view->sprite->rotY);
            view->sprite->posOffset.x = FX_MUL(view->sprite->posOffset.x, MESH_SWING_OFFSET_SCALE);
            view->sprite->posOffset.y = FX_MUL(view->sprite->posOffset.y, MESH_SWING_OFFSET_SCALE);
        }
    }

    int fadeFrames;
    switch (gMenuWork->states[STATES_STEP]->currentState) {
    case FILE_ACTION_BUTTONS:
    case FILE_SLOTS:
    case FILE_LEAVE:
    case FILE_CHOICE_READY:
        palette = MESH_PALETTE_BLUE;
        fadeFrames = MESH_FADE_QUICK_FRAMES;
        diffuseTarget = GX_RGB(31, 31, 31);
        ambientTarget = GX_RGB(0, 0, 18);
        break;
    case FILE_RECORDS_WAIT:
    case FILE_RECORDS_PICK:
    case FILE_RECORDS_SHOW:
    case FILE_RECORDS_SWITCH:
    case FILE_RECORDS_HIDE:
        palette = MESH_PALETTE_ORANGE;
        fadeFrames = MESH_FADE_SLOW_FRAMES;
        diffuseTarget = GX_RGB(28, 26, 21);
        ambientTarget = GX_RGB(24, 11, 0);
        break;
    case FILE_COPY_PICK:
    case FILE_COPY_RUN:
        palette = MESH_PALETTE_LILAC;
        fadeFrames = MESH_FADE_SLOW_FRAMES;
        diffuseTarget = GX_RGB(26, 24, 24);
        ambientTarget = GX_RGB(31, 29, 31);
        break;
    case FILE_ERASE_PICK:
    case FILE_ERASE_RUN:
        fadeFrames = MESH_FADE_SLOW_FRAMES;
        diffuseTarget = GX_RGB(31, 31, 31);
        ambientTarget = GX_RGB(0, 15, 18);
        palette = MESH_PALETTE_TEAL;
        break;
    default:
        break;
    }

    Menu_FadeToonPalette(palette, fadeFrames);

    {
        Ov007MeshMaterial *mat = sMeshScene->materials[1];
        int ticks = gMenuWork->paletteState->stateTicks;
        u16 *diffuse = &mat->diffuse;
        u16 *ambient = &mat->ambient;
        int ratio = ProgressRatio(ticks, fadeFrames);
        *diffuse = Color_Blend(ratio, *diffuse, diffuseTarget);
        *ambient = Color_Blend(ratio, *ambient, ambientTarget);
    }

    {
        int ratio;
        Ov007MenuState *fileState = gMenuWork->states[STATES_BUTTONS];
        int color = GX_RGB(31, 31, 31);
        ratio = FX32_CONST(1.0);
        int state = fileState->currentState;
        if (state == BUTTONS_RECORDS) {
            color = GX_RGB(15, 15, 15);
            ratio = ProgressRatio(fileState->stateTicks, MESH_LIGHT_FADE_FRAMES);
        } else if (state == BUTTONS_RECORDS_PICK) {
            ratio = ProgressRatio(fileState->stateTicks, MESH_LIGHT_FADE_FRAMES);
        }
        gMenuWork->lights[0]->color =
            Color_Blend(ratio, gMenuWork->lights[0]->color, color);
    }
}

void MeshScene_Draw(void) {
    VecFx32 v = gMeshDrawOrigin;
    v.z += FX32_CONST(0.125);
    Mesh_Draw(sMeshScene->mesh, sMeshScene->materials[0], &v, MESH_DRAW_SCALE_Z, 1);
    Mesh_UpdateNormals(sMeshScene->mesh);
    v.z += FX32_CONST(0.125);
    Mesh_Draw(sMeshScene->mesh, sMeshScene->materials[1], &v, MESH_DRAW_SCALE_Z, 1);
}

void MeshScene_Poke(int x, int y, int strength) {
    Ov007Mesh *mesh = sMeshScene->mesh;
    Ov007Camera *camera = gMenuWork->cameras[0];
    int res = mesh->PickVertex(camera, x, y, -1);
    if (res == -1)
        return;
    {
        int m = FX_ModS32(res, mesh->grid->columns);
        int d = FX_DivS32(res, mesh->grid->columns);
        Mesh_Push(mesh, m, d, strength);
    }
    sMeshScene->wave->delay = MESH_WAVE_HOLD_TICKS;
}
