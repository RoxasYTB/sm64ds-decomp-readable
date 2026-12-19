//cpp
/* dsmt_mesh_scene -- ov007 unit: 7 functions, .text only.
 *
 * The title menu's rippling mesh backdrop. ov007 is the title and
 * file-select menu program that dScDSMT_c hosts; outside dScDSMT_c it has no
 * ROM RTTI or vtable, so no class name is claimed; the file is named
 * after its module.
 *
 * What the code does. The module owns one 0x30-byte record,
 * sMeshScene (Ov007MeshScene): a grid mesh (Mesh_Create),
 * two materials it is drawn with, a wave that ripples it, and eight swings,
 * one per menu item, that tie item sprites to the mesh.
 * MeshScene_Create builds it and MeshScene_Destroy tears it down;
 * MeshScene_Update runs each frame: it pokes the mesh under the stylus
 * or the cursor's item (MeshScene_Poke, through PickVertex's
 * pick), ripples it, lets each item's swing move its sprite, and blends the
 * second material and the first light by the menu state.
 * MeshScene_BindSwing binds a swing to its item's sprite and
 * MeshScene_Draw draws the mesh with both materials.
 *
 * Edges: the bss word is referenced by these functions and
 * nothing else in the overlay; PickVertex references no data and
 * is called only by MeshScene_Poke. The previous function,
 * AimParticles, references no ov007 data and is called only from
 * PoseFigure; the next one, ScreenFade_Update, starts the
 * screen-fade module (dsmt_screen_fade, bss sScreenFade).
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "common.h"
#include "nitro/fx/fx.h"
#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Sprite.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "Ov007Swing.h"
#include "Ov007Camera.h"
#include "Ov007Item.h"
#include "Ov007Light.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"
#include "Ov007MenuMem.h"

#define MESH_COLUMNS            15
#define MESH_ROWS               14
#define MESH_WIDTH              FX32_CONST(6.0)
#define MESH_NUM_SWINGS         8    /* one per swinging item view */
#define MESH_FIRST_SWING_VIEW   0xe  /* itemViews index of the first swinging item */
#define MESH_NUM_MATERIALS      2
#define MESH_SETTLE_FRAMES      20   /* frames MeshScene_Create runs to settle the mesh */
#define MESH_SPRING_SHIFT       2    /* integration shift of Mesh_StepSprings and StepSwing */
#define MESH_DRAW_SCALE_Z       1000 /* Mesh_Draw's z scale */
#define MESH_WAVE_HOLD_TICKS    120  /* ticks the waves stay off after a poke */
#define MESH_SWING_OFFSET_SCALE 100  /* Q12 factor on a swing's sprite offset */
#define MESH_ITEM_SLID_IN       2    /* item state stateWork once its file slot has finished sliding (ItemView_UpdateFileSlot): the swing is rebound */

/* Poke strengths (Q12). A touch pokes at full strength, or at 3000 while input is locked; a
 * stroke scales it by the finger speed. The cursor's settled item pokes with 2000. */
#define MESH_POKE_TOUCH          FX32_CONST(1.0)
#define MESH_POKE_TOUCH_LOCKED   3000
#define MESH_POKE_CURSOR         2000
#define MESH_STROKE_SPEED_DIV    30 /* finger delta length divided by this gives the stroke speed */

/* The toon palette (Menu_FadeToonPalette) and fade length the backdrop uses for each group of steps. */
#define MESH_PALETTE_BLUE        4
#define MESH_PALETTE_ORANGE      5
#define MESH_PALETTE_LILAC       6
#define MESH_PALETTE_TEAL        7
#define MESH_FADE_QUICK_FRAMES   30
#define MESH_FADE_SLOW_FRAMES    60
#define MESH_LIGHT_FADE_FRAMES   30 /* ticks the first light takes to turn grey or back */

/* sMeshScene: the 0x30-byte record MeshScene_Create allocates
 * and fills; medium-confidence name. The slot names follow their builders. */
typedef struct Ov007MeshScene {
    Ov007Mesh *mesh;                 /* 0x00: Mesh_Create */
    Ov007MeshMaterial *materials[MESH_NUM_MATERIALS]; /* 0x04: MeshScene_Draw draws the mesh with each */
    Ov007MeshWave *wave;             /* 0x0c: MeshWave_Create */
    Ov007Swing *swings[MESH_NUM_SWINGS];           /* 0x10: CreateSwing, one per item */
} Ov007MeshScene;

typedef char Ov007MeshScene_size_must_be_0x30[sizeof(Ov007MeshScene) == 0x30 ? 1 : -1];

Ov007MeshScene *sMeshScene;
extern VecFx32 gMeshDrawOrigin;
extern Ov007MeshParams gMeshTemplate;
extern u8 gMeshMaterialTextureIds[];
extern Ov007MeshWaveParams gMeshWaveTemplate;
extern Ov007SwingParams gMeshSwingTemplate;
extern Ov007MeshMaterial gMeshMaterialTemplates[2];

extern "C" Ov007MenuState *Cursor_GetState(void);
extern Ov007Sprite *NumberSprite_Create(int index);
extern "C" void Menu_FadeToonPalette(short n, int frames);
extern "C" void Camera_Unproject(Ov007Camera *camera, int x, int y, int z, VecFx32 *out);
extern int InputLock_IsSet(int i);
extern "C" int Math_FindNearestPoint(VecFx32 *arr, int count, VecFx32 *target, int maxDist, int *out);
extern "C" unsigned short Color_Blend(int t, int a, int b);
extern void MeshWave_Update(Ov007MeshWave *wave, Ov007Mesh *mesh);
extern void MeshWave_Destroy(Ov007MeshWave *wave);
extern Ov007MeshWave *MeshWave_Create(Ov007MeshWaveParams *params);
extern "C" void Mesh_Push(Ov007Mesh *mesh, int i, int j, int t);
extern "C" void Mesh_Draw(Ov007Mesh *mesh, Ov007MeshMaterial *mat, VecFx32 *pos,
                                    int scaleZ, int smooth);
extern "C" void Mesh_UpdateNormals(Ov007Mesh *mesh);
extern "C" void Mesh_StepSprings(Ov007Mesh *mesh, int shift);
extern void Mesh_Destroy(Ov007Mesh *mesh);
extern "C" Ov007Mesh *Mesh_Create(int columns, int rows, int width,
                                          Ov007MeshParams *params);
extern "C" Ov007MeshMaterial *MeshMaterial_Create(Ov007MeshMaterial *src);

/* Defined below, after their callers (ROM order). */
void MeshScene_Poke(int x, int y, int strength);
extern "C" void MeshScene_Update(void);

/* Picks the grid point of the mesh under screen point (x, y): the point is
 * unprojected through the camera at the camera's depth, then
 * Math_FindNearestPoint finds the mesh vertex nearest it. Returns its index,
 * or -1. */
int Ov007Mesh::PickVertex(Ov007Camera *camera, int x, int y, int maxDist) {
    VecFx32 local;
    Camera_Unproject(camera, x << 0xc, y << 0xc, -camera->distance, &local);
    {
        Ov007Grid *grid = this->grid;
        return Math_FindNearestPoint(this->verts, grid->columns * grid->rows, &local, maxDist, 0);
    }
}

/* Places swing idx on item view idx + 0xe's sprite: a copy of the sprite,
 * set the camera's distance in front of it (camera is cameras[0] for both
 * callers), is sized and moved into the world, and the swing takes its
 * position and world size and is bound to the mesh. */
void MeshScene_BindSwing(Ov007Camera *camera, int idx) {
    Ov007Sprite *e = gMenuWork->itemViews[idx + MESH_FIRST_SWING_VIEW]->sprite;
    Ov007Swing *swing = sMeshScene->swings[idx];

    Ov007Sprite buf = *e;
    buf.depth = -camera->distance;
    Sprite_SizeForCamera(&buf, camera);
    Sprite_PlaceInWorld(&buf, camera);
    swing->PlaceSwing(&buf.pos, buf.worldWidth, buf.worldHeight);
    swing->BindToMesh(sMeshScene->mesh);
}

/* Builds the mesh scene once: the 0xf x 0xe grid mesh, its two materials
 * (each given one of the menu's textures), the wave and the eight swings
 * (each bound to its item), then the manager's three number sprites, and
 * runs the frame 0x14 times to settle the mesh. */
extern "C" void MeshScene_Create(void) {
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

    sMeshScene->wave = MeshWave_Create(&gMeshWaveTemplate);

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

/* Tears down the mesh scene: frees the mesh, the wave, both materials and
 * the eight swings, then the manager's number sprites and the scene itself. */
extern "C" void MeshScene_Destroy(void) {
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
            MeshWave_Destroy(wave);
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
            Sprite_Destroy(gMenuWork->numberSprites[i]);
            gMenuWork->numberSprites[i] = 0;
        }
    }

    MenuMem_Free(sMeshScene);
    sMeshScene = 0;
}

/* One frame of the backdrop: pokes the mesh under the stylus (harder for a
 * fast stroke) or, with no touch, under the cursor's settled item; ripples
 * and steps the mesh; lets each visible item's swing move its sprite; then
 * blends the second material towards the colours of the current main state
 * and the first light towards grey in the file-select states 0xa / 0xb. */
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
        /* the menu cursor's state (Cursor_GetState returns
         * Ov007Cursor::state) */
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

    MeshWave_Update(sMeshScene->wave, mesh);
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
    /* the file select's steps; the title's steps 0 and 1 land in the first group too */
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

/* Draws the mesh twice, once with each material, 0x200 and 0x400 in front
 * of the template point gMeshDrawOrigin. */
void MeshScene_Draw(void) {
    VecFx32 v = gMeshDrawOrigin;
    v.z += FX32_CONST(0.125);
    Mesh_Draw(sMeshScene->mesh, sMeshScene->materials[0], &v, MESH_DRAW_SCALE_Z, 1);
    Mesh_UpdateNormals(sMeshScene->mesh);
    v.z += FX32_CONST(0.125);
    Mesh_Draw(sMeshScene->mesh, sMeshScene->materials[1], &v, MESH_DRAW_SCALE_Z, 1);
}

/* Pokes the mesh at screen point (x, y): PickVertex picks the
 * grid point under it through the camera, Mesh_Push pushes that
 * point with that strength, and the waves hold off for 0x78 ticks. */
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
