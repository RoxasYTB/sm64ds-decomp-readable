//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Mesh.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"

#define MESH_WAVE_COUNT 4 /* waves 0..3; only 0 and 1 are stepped */
#define WAVE_ROWS_A 0 /* waves 0 and 2 run along the rows (count = rows) */
#define WAVE_COLUMNS_A 1
#define WAVE_ROWS_B 2
#define WAVE_COLUMNS_B 3
#define WAVE_START_JITTER_FRAMES 60 /* a wave's first tick count is random below this */
#define WAVE_CHANCE_SCALE 10000 /* keepChance and idleChance are per thousand: Math_Random(10000) <= chance * WAVE_CHANCE_PER_UNIT - 1 */
#define WAVE_CHANCE_PER_UNIT 10 /* WAVE_CHANCE_SCALE / 1000 */
#define WAVE_IDLE_STATE (-2)

extern "C" int Math_Random(int);
extern "C" void *MenuState_Create(int initialState);
extern "C" void MenuState_Free(void *state);
extern "C" void MenuState_Update(Ov007MenuState *state);

/* Steps wave i over the mesh: while it holds a line and keepChance wins it
 * adds a travelling sine to the z force of every point on that line;
 * otherwise, once any idle time is served, it re-rolls to idle or to a
 * random line. */
void MeshWave_Step(Ov007MeshWave *wave, Ov007Mesh *mesh, int i) {
    Ov007MenuState *state;
    Ov007MeshWaveParams *params;
    int line;
    int amplitude;
    int count;
    int speed;
    int spread;
    int lines;
    int ticks;
    int j;

    state = wave->waves[i];
    params = wave->params;
    speed = params->speed;
    line = state->currentState;
    spread = params->spread;
    amplitude = params->amplitude;

    if (state->stateTicks == 0)
        wave->waves[i]->stateTicks = Math_Random(WAVE_START_JITTER_FRAMES);
    ticks = wave->waves[i]->stateTicks;

    if (i == WAVE_ROWS_A || i == WAVE_ROWS_B) {
        Ov007Grid *grid = mesh->grid;
        count = grid->rows;
        lines = grid->columns;
    } else if (i == WAVE_COLUMNS_A || i == WAVE_COLUMNS_B) {
        Ov007Grid *grid = mesh->grid;
        count = grid->columns;
        lines = grid->rows;
    }

    if (line >= 0 && line < lines) {
        int keep = params->keepChance;
        if (Math_Random(WAVE_CHANCE_SCALE) <= keep * WAVE_CHANCE_PER_UNIT - 1) {
            u16 base;
            u16 step = (u16)FX_DivS32(spread, count);
            base = (u16)(ticks * speed);
            for (j = 0; j < count; j++) {
                fx16 sine = FX_SinIdx((u16)(base + j * step) >> 4);
                int val = FX_MUL(amplitude, sine);
                if (i == 0) {
                    mesh->grid->rowLists[j]->items[line]->force.z += val;
                } else if (i == 1) {
                    mesh->grid->rowLists[line]->items[j]->force.z += val;
                }
            }
            return;
        }
    }

    if (line == -1) {
        if (line != -1)
            return;
        if (ticks < params->minIdle)
            return;
    }
    {
        int idle = params->idleChance;
        if (Math_Random(WAVE_CHANCE_SCALE) <= idle * WAVE_CHANCE_PER_UNIT - 1) {
            wave->waves[i]->requestedState = -1;
            return;
        }
    }
    wave->waves[i]->requestedState = Math_Random(lines);
}

/* Allocates a mesh wave over the template params: four idle waves
 * (MenuState_Create(WAVE_IDLE_STATE)), no delay. */
Ov007MeshWave *MeshWave_Create(Ov007MeshWaveParams *params) {
    Ov007MeshWave *wave = (Ov007MeshWave *)MenuMem_Alloc(0, sizeof(Ov007MeshWave));
    int i;
    for (i = 0; i < MESH_WAVE_COUNT; i++) {
        wave->waves[i] = (Ov007MenuState *)MenuState_Create(WAVE_IDLE_STATE);
    }
    wave->params = params;
    wave->delay = 0;
    wave->frame = 0;
    return wave;
}

/* Frees a mesh wave and its four wave states. */
void MeshWave_Destroy(Ov007MeshWave *wave) {
    int i;
    for (i = 0; i < MESH_WAVE_COUNT; i++) {
        MenuState_Free(wave->waves[i]);
    }
    MenuMem_Free(wave);
}

/* One tick of a mesh wave over mesh: once the delay has run out, ticks the
 * four wave states and steps waves 0 and 1 (MeshWave_Step); counts
 * frame up every call. */
void MeshWave_Update(Ov007MeshWave *wave, Ov007Mesh *mesh) {
    int i;
    if (wave->delay <= 0) {
        for (i = 0; i < MESH_WAVE_COUNT; i++) {
            MenuState_Update(wave->waves[i]);
            switch (i) {
            case WAVE_ROWS_A:
            case WAVE_COLUMNS_A:
                MeshWave_Step(wave, mesh, i);
                break;
            case WAVE_ROWS_B:
            case WAVE_COLUMNS_B:
                break;
            }
        }
    } else {
        wave->delay--;
        if (wave->delay <= 0)
            wave->delay = 0;
    }
    wave->frame++;
}
