#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_engine.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_file_ids.h"
#include "engine/model/model_simple.h"
#include "game/game_decls.h"
#include "menu/core/menu_file_cache.h"
#include "menu/core/menu_effects.h"
#include "menu/gfx2d/menu_texture_loader.h"

#define MENU_EFFECT_HEAP_SIZE      0x3c00
#define MENU_EFFECT_SYSTEMS        2
#define MENU_EFFECT_PARTICLES      200
#define MENU_EFFECT_POLYGON_ID_MIN 0x23
#define MENU_EFFECT_POLYGON_ID_MAX 0x25

int g_menu_effect_palette_vram_high;
int g_menu_effect_palette_vram_low;
int g_menu_effect_texture_vram_high;
int g_menu_effect_texture_vram_low;
int g_menu_effect_heap_used;
char* g_menu_effect_heap;
ParticleFx::Coordinator* g_menu_effect_manager;
ParticleFx::EffectSystem* g_menu_effect_systems[2];

u32 menu_effect_alloc_texture_vram(u32 size, u32 is_texel4_x4)
{
    int r;
    if (is_texel4_x4) {
        r = g_menu_effect_texture_vram_low;
        g_menu_effect_texture_vram_low = r + size;
    } else {
        r = g_menu_effect_texture_vram_high - size;
        g_menu_effect_texture_vram_high = r;
    }
    return r;
}

u32 menu_effect_alloc_palette_vram(u32 size, u32 from_low_address)
{
    int r;
    if (from_low_address) {
        r = g_menu_effect_palette_vram_low;
        g_menu_effect_palette_vram_low = r + size;
    } else {
        r = g_menu_effect_palette_vram_high - size;
        g_menu_effect_palette_vram_high = r;
    }
    return r;
}

char* menu_effect_alloc(int x)
{
    char* rv = g_menu_effect_heap + g_menu_effect_heap_used;
    g_menu_effect_heap_used += (x << 1) - (x & ~3);
    return rv;
}

void menu_effect_create(void)
{
    int i;
    ParticleFx::EffectSystem* empty;
    g_menu_effect_heap = (char*)menu_mem_alloc(g_menu_effect_heap_name, MENU_EFFECT_HEAP_SIZE);
    g_menu_effect_heap_used = 0;
    g_menu_effect_manager = (ParticleFx::Coordinator*)spl_manager_new(
            menu_effect_alloc,
            MENU_EFFECT_SYSTEMS,
            MENU_EFFECT_PARTICLES,
            MENU_EFFECT_POLYGON_ID_MIN,
            MENU_EFFECT_POLYGON_ID_MAX
    );
    i = 0;
    empty = 0;
    do {
        g_menu_effect_systems[i] = empty;
        i++;
    } while (i < MENU_EFFECT_SYSTEMS);
    spl_manager_load_resources(
            g_menu_effect_manager, static_cast<char*>(file_cache_get(FILE_CACHE_MDST_KIRA1_SPA_BIN))
    );
}

void menu_effect_upload_vram(void)
{
    g_menu_effect_texture_vram_low = texture_get_next_texture_slot();
    g_menu_effect_texture_vram_high = vram_get_tex_end();
    g_menu_effect_palette_vram_low = texture_get_next_palette_slot();
    g_menu_effect_palette_vram_high = vram_get_palette_end();
    spl_manager_upload_textures_ex(g_menu_effect_manager, menu_effect_alloc_texture_vram);
    spl_manager_upload_palettes_ex(g_menu_effect_manager, menu_effect_alloc_palette_vram);
}

void menu_effect_destroy(void)
{
    file_cache_release(FILE_CACHE_MDST_KIRA1_SPA_BIN);
    if (g_menu_effect_heap == 0)
        return;
    menu_mem_free(g_menu_effect_heap);
    g_menu_effect_heap = 0;
}

void menu_effect_spawn(int idx, void* pos)
{
    if (g_menu_effect_systems[idx] == 0) {
        ParticleFx::EffectSystem* system;
        g_menu_effect_systems[idx] = g_menu_effect_manager->add_system(0, *static_cast<FxVec3*>(pos));
        system = g_menu_effect_systems[idx];
        system->stop_generate = 1;
    }
}

void menu_effect_remove(int c)
{
    ParticleFx::EffectSystem* system = g_menu_effect_systems[c];
    if (!system)
        return;
    particle_manager_free_system_particles(g_menu_effect_manager, system);
    g_menu_effect_systems[c] = 0;
}

void menu_effect_remove_all()
{
    int i;
    for (i = 0; i < 2; i++) {
        menu_effect_remove(i);
    }
}

void* menu_effect_get_system(int i)
{
    return g_menu_effect_systems[i];
}

void menu_effect_update_and_draw(Mat4x3* view_matrix, int update)
{
    if (update) {
        spl_manager_update(g_menu_effect_manager);
    }
    particle_manager_draw_all(g_menu_effect_manager, view_matrix);
}

char g_menu_effect_heap_name[] = { 'E', 'f', 'f', 'e', 'c', 't', 0, 0 };
