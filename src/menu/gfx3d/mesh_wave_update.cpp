#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_state.h"
#include "menu/gfx3d/menu_mesh.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"

#define MESH_WAVE_COUNT 4
#define WAVE_ROWS_A 0
#define WAVE_COLUMNS_A 1
#define WAVE_ROWS_B 2
#define WAVE_COLUMNS_B 3
#define WAVE_START_JITTER_FRAMES 60
#define WAVE_CHANCE_SCALE 10000
#define WAVE_CHANCE_PER_UNIT 10
#define WAVE_IDLE_STATE (-2)

void Ov007MeshWave::Step(Ov007Mesh* mesh, int i)
{
    Ov007MenuState* state;
    Ov007MeshWaveParams* params;
    int line;
    int amplitude;
    int count;
    int speed;
    int spread;
    int lines;
    int ticks;
    int j;

    state = waves[i];
    params = this->params;
    speed = params->speed;
    line = state->current_state;
    spread = params->spread;
    amplitude = params->amplitude;

    if (state->state_ticks == 0)
        waves[i]->state_ticks = math_random(WAVE_START_JITTER_FRAMES);
    ticks = waves[i]->state_ticks;

    if (i == WAVE_ROWS_A || i == WAVE_ROWS_B) {
        Ov007Grid* grid = mesh->grid;
        count = grid->rows;
        lines = grid->columns;
    } else if (i == WAVE_COLUMNS_A || i == WAVE_COLUMNS_B) {
        Ov007Grid* grid = mesh->grid;
        count = grid->columns;
        lines = grid->rows;
    }

    if (line >= 0 && line < lines) {
        int keep = params->keep_chance;
        if (math_random(WAVE_CHANCE_SCALE) <= keep * WAVE_CHANCE_PER_UNIT - 1) {
            u16 base;
            u16 step = (u16)FX_DivS32(spread, count);
            base = (u16)(ticks * speed);
            for (j = 0; j < count; j++) {
                fx16 sine = FX_SinIdx((u16)(base + j * step) >> 4);
                int val = FX_MUL(amplitude, sine);
                if (i == 0) {
                    mesh->grid->row_lists[j]->items[line]->force.z += val;
                } else if (i == 1) {
                    mesh->grid->row_lists[line]->items[j]->force.z += val;
                }
            }
            return;
        }
    }

    if (line == -1) {
        if (line != -1)
            return;
        if (ticks < params->min_idle)
            return;
    }
    {
        int idle_value = params->idle_chance;
        if (math_random(WAVE_CHANCE_SCALE) <= idle_value * WAVE_CHANCE_PER_UNIT - 1) {
            waves[i]->requested_state = -1;
            return;
        }
    }
    waves[i]->requested_state = math_random(lines);
}

Ov007MeshWave* Ov007MeshWave::create(Ov007MeshWaveParams* params)
{
    Ov007MeshWave* wave = (Ov007MeshWave*)menu_mem_alloc(0, sizeof(Ov007MeshWave));
    int i;
    for (i = 0; i < MESH_WAVE_COUNT; i++) {
        wave->waves[i] = (Ov007MenuState*)Ov007MenuState::create(WAVE_IDLE_STATE);
    }
    wave->params = params;
    wave->delay = 0;
    wave->frame = 0;
    return wave;
}

void Ov007MeshWave::destroy()
{
    int i;
    for (i = 0; i < MESH_WAVE_COUNT; i++) {
        menu_state_free(waves[i]);
    }
    menu_mem_free(this);
}

void Ov007MeshWave::Update(Ov007Mesh* mesh)
{
    int i;
    if (delay <= 0) {
        for (i = 0; i < MESH_WAVE_COUNT; i++) {
            menu_state_update(waves[i]);
            switch (i) {
                case WAVE_ROWS_A:
                case WAVE_COLUMNS_A:
                    Step(mesh, i);
                    break;
                case WAVE_ROWS_B:
                case WAVE_COLUMNS_B:
                    break;
            }
        }
    } else {
        delay--;
        if (delay <= 0)
            delay = 0;
    }
    frame++;
}
