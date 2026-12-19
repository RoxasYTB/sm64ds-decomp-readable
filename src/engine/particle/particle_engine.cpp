#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "game/game_decls.h"
#include "msl/msl_string.h"
#include "engine/model/model_simple.h"
#include "engine/particle/particle_effects.h"
#include "engine/particle/particle_texture_data.h"
#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/os/os_cache_ops.h"
#include "engine/heap/memory_api.h"
#include "engine/particle/particle_resource.h"

#define PAL_LOW_ALIGN      8
#define PAL_HIGH_ALIGN     16
#define PARTICLE_POLYID_MIN 0x1a
#define PARTICLE_POLYID_MAX 0x3e
#define PARTICLE_POLYGON_ATTR 0x8000
#define LZ77_MAGIC_SIZE    4
#define LZ77_SIZE_SHIFT    8
#define SPL_FLAG_SELF_DESTRUCT 0x4000

void particle_manager_draw_all(ParticleFx::Coordinator* manager, Mat4x3* render_state);
extern "C" {
void decompress_lz16(const void* src, void* dst);
}

extern Mat4x3 g_view_mtx;
extern u32 s_particle_pal_vram_low_cursor;
extern u32 s_particle_pal_vram_high_cursor;
extern signed char g_current_sublevel;

#pragma cplusplus off
unsigned char s_lz77_magic[8] = { 'L', 'Z', '7', '7' };
#pragma cplusplus on

dPa_c::dPa_c()
{
    g_particle_control = this;
    m_manager = 0;
    m_running_sliding_dust_system_id = 0;
    m_mega_running_sliding_dust_system_id = 0;
    m_big_splash_system_id = 0;
    m_splash_system_id = 0;
    m_bubble_system_id = 0;
    m_ripple_system_id = 0;
    m_red_flame_system_id = 0;
    m_blue_flame_system_id = 0;
    m_flamethrower_red_a_system_id = 0;
    m_flamethrower_red_b_system_id = 0;
    m_fit_water_raised_callback.water_offset = FX32_CONST(75);
}

dPa_c::~dPa_c()
{
    if (s_particle_heap_base != 0) {
        m_level.release_all();
        ::operator delete[](s_particle_heap_base);
        s_particle_heap_base = 0;
    }
    if (m_resource_file != (void*)g_embedded_particle_resource) {
        Memory::deallocate(m_resource_file);
    }
    g_particle_control = 0;
}

extern "C" char* particle_alloc_from_heap(int size)
{
    char* block = (char*)s_particle_heap_cursor;
    s_particle_heap_cursor = block + size;
    return block;
}

namespace ParticleFx {
u32 TextureData::alloc_texture_vram(u32 size, bool is_texel4_x4)
{
    if (is_texel4_x4) {
        u32 address = s_particle_tex4_x4_vram_cursor;
        s_particle_tex4_x4_vram_cursor = address + size;
        return address;
    }

    return dExtSimpleModel_c::get_vram_offset(size);
}

u32 TextureData::alloc_palette_vram(u32 size, bool from_low_address)
{
    if (from_low_address) {
        u32 aligned_size = (size + PAL_LOW_ALIGN - 1) & ~(PAL_LOW_ALIGN - 1);
        u32 address = s_particle_pal_vram_low_cursor;
        s_particle_pal_vram_low_cursor = address + aligned_size;
        return address;
    }

    u32 aligned_size = (size + PAL_HIGH_ALIGN - 1) & ~(PAL_HIGH_ALIGN - 1);
    u32 address = s_particle_pal_vram_high_cursor - aligned_size;
    s_particle_pal_vram_high_cursor = address;
    return address;
}
}

#define PARTICLE_HEAP_SIZE          0x8c00
#define PARTICLE_NUM_SYSTEMS        40
#define PARTICLE_NUM_PARTICLES      256
#define PARTICLE_HEAP_SIZE_BOSS     0xa800
#define PARTICLE_NUM_SYSTEMS_BOSS   64
#define PARTICLE_NUM_PARTICLES_BOSS 320
#define PA_SUBLEVEL_KOOPA1_BOSS     0x24
#define PA_SUBLEVEL_KOOPA2_BOSS     0x26
#define PA_SUBLEVEL_KOOPA3_BOSS     0x28

void dPa_c::initialise()
{
    signed char v = g_current_sublevel;
    unsigned int alloc_size = PARTICLE_HEAP_SIZE;
    int count_a = PARTICLE_NUM_SYSTEMS;
    int count_b = PARTICLE_NUM_PARTICLES;

    if (v == PA_SUBLEVEL_KOOPA1_BOSS || v == PA_SUBLEVEL_KOOPA2_BOSS || v == PA_SUBLEVEL_KOOPA3_BOSS) {
        count_a = PARTICLE_NUM_SYSTEMS_BOSS;
        count_b = PARTICLE_NUM_PARTICLES_BOSS;
        alloc_size = PARTICLE_HEAP_SIZE_BOSS;
    }

    {
        char* base = (char*)::operator new[](alloc_size);
        char* end = base + alloc_size;
        s_particle_heap_base = base;
        s_particle_heap_cursor = base;
        s_particle_heap_end = end;
    }

    s_particle_tex4_x4_vram_cursor = vram_get_tex4_x4_texel_data_start();
    s_particle_pal_vram_low_cursor = vram_get_palette_start();
    s_particle_pal_vram_high_cursor = vram_get_palette_end();

    m_manager = (ParticleFx::Coordinator*)spl_manager_new(
            particle_alloc_from_heap, count_a, count_b, PARTICLE_POLYID_MIN, PARTICLE_POLYID_MAX
    );
    m_manager->mPolygonAttr = PARTICLE_POLYGON_ATTR;

    if (memcmp((u8*)g_embedded_particle_resource, s_lz77_magic, LZ77_MAGIC_SIZE) != 0) {
        m_resource_file = (void*)g_embedded_particle_resource;
    } else {
        char* file = (char*)g_embedded_particle_resource;
        u32 size = *(u32*)(file + LZ77_MAGIC_SIZE) >> LZ77_SIZE_SHIFT;
        void* dst = Memory::allocate(size);
        decompress_lz16(file + LZ77_MAGIC_SIZE, dst);
        DC_StoreRange(dst, size);
        m_resource_file = dst;
    }

    spl_manager_load_resources(m_manager, (char*)m_resource_file);
    spl_manager_upload_textures_ex(m_manager, (u32(*)(u32, u32))ParticleFx::TextureData::alloc_texture_vram);
    spl_manager_upload_palettes_ex(m_manager, (u32(*)(u32, u32))ParticleFx::TextureData::alloc_palette_vram);

    if (m_resource_file != (void*)g_embedded_particle_resource) {
        HeapBase* heap = Memory::default_heap_ptr;
        alloc_size = ((ParticleArchiveHeader*)m_resource_file)->resident_size;
        heap->do_size_of(m_resource_file);
        heap->reallocate(m_resource_file, alloc_size);
    }
}

void dPa_c::refresh_frame()
{
    m_level.tick_emitters();
    spl_manager_update(m_manager);
}

namespace ParticleFx {
void render_all()
{
    dPa_c* particle = g_particle_control;
    if (!particle)
        return;

    particle_manager_draw_all(particle->m_manager, &g_view_mtx);
}

void* EffectSystem::new_simple(u32 unique_id, fx32 x, fx32 y, fx32 z)
{
    FxVec3 pos_value;
    pos_value.x = x >> 3;
    pos_value.y = y >> 3;
    pos_value.z = z >> 3;
    return g_particle_control->m_manager->add_system(unique_id, pos_value);
}

EffectSystem* EffectSystem::from_unique_id(u32 unique_id)
{
    dPa_c::level_c::LevelEmitter* emitter = g_particle_control->m_level.find_emitter(unique_id);
    return emitter->m_emitter;
}

int EffectSystem::New(
        u32 unique_id,
        u32 definition_id,
        fx32 x,
        fx32 y,
        fx32 z,
        const Vector316f* dir_entry,
        dPa_c::level_c::callback_c* callback
)
{
    dPa_c::level_c::LevelEmitter* found;
    dPa_c::level_c* level;
    dPa_c::level_c::LevelEmitter* emitter;
    FxVec3 pos_value;
    pos_value.x = x >> 3;
    level = &g_particle_control->m_level;
    pos_value.y = y >> 3;
    pos_value.z = (z >> 1) >> 2;
    found = level->find_emitter(unique_id);
    emitter = found;
    if (emitter) {
        EffectSystem* system;
        dPa_c::level_c::callback_c* entry_callback;
        emitter->m_status = 1;
        system = emitter->m_emitter;
        system->position.x = pos_value.x;
        system->position.y = pos_value.y;
        system->position.z = pos_value.z;
        if (dir_entry != 0) {
            system->direction.x = dir_entry->x;
            system->direction.y = dir_entry->y;
            system->direction.z = dir_entry->z;
        }
        entry_callback = emitter->m_callback;
        if (entry_callback != 0) {
            entry_callback->emit_particles(*system);
        }
        return emitter->m_id;
    }
    return level->entry(definition_id, pos_value, dir_entry, callback);
}
}

namespace ParticleFx {
u32 EffectSystem::new_check_water(u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_check_water_callback);
}

u32 EffectSystem::new_check_water_ripple(
        u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry
)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_check_water_ripple_callback);
}

u32 EffectSystem::new_fit_water(u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_fit_water_callback);
}

u32 EffectSystem::new_fit_water_raised(u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_fit_water_raised_callback);
}

u32 EffectSystem::new_check_yogan(u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_check_yogan_callback);
}
}

namespace ParticleFx {
u32 EffectSystem::new_weather(
        u32 unique_id,
        u32 effect_id,
        fx32 x,
        fx32 y,
        fx32 z,
        const Vector316f* dir_entry,
        u8 num_weather_effects_now
)
{
    dPa_c::level_c::clipCallback_c* callback = &g_particle_control->m_weather_callback;
    callback->enabled = num_weather_effects_now;
    return New(unique_id, effect_id, x, y, z, dir_entry, callback);
}

u32 EffectSystem::new_clean_particle(u32 unique_id, u32 effect_id, fx32 x, fx32 y, fx32 z, const Vector316f* dir_entry)
{
    return New(unique_id, effect_id, x, y, z, dir_entry, &g_particle_control->m_clean_particle_callback);
}

void running_sliding_dust_at(fx32 x, fx32 y, fx32 z)
{
    g_particle_control->m_running_sliding_dust_system_id = EffectSystem::New(
            g_particle_control->m_running_sliding_dust_system_id,
            PTCL_RUNNING_DUST,
            x,
            y,
            z,
            0,
            &g_particle_control->m_running_sliding_dust_callback
    );
}
}

namespace ParticleFx {
void mega_running_sliding_dust_at(fx32 x, fx32 y, fx32 z)
{
    g_particle_control->m_mega_running_sliding_dust_system_id = EffectSystem::New(
            g_particle_control->m_mega_running_sliding_dust_system_id,
            PTCL_MEGA_RUNNING_DUST,
            x,
            y,
            z,
            0,
            &g_particle_control->m_mega_running_sliding_dust_callback
    );
}
}

namespace ParticleFx {
void EffectSystem::new_big_splash(fx32 x, fx32 y, fx32 z)
{
    g_particle_control->m_big_splash_system_id
            = New(g_particle_control->m_big_splash_system_id,
                  PTCL_BIG_SPLASH,
                  x,
                  y,
                  z,
                  0,
                  &g_particle_control->m_big_splash_callback);
}
}

namespace ParticleFx {
u32 EffectSystem::new_splash(fx32 x, fx32 y, fx32 z)
{
    dPa_c* particle = g_particle_control;
    u32 result = New(particle->m_splash_system_id, PTCL_SPLASH, x, y, z, 0, &particle->m_big_splash_callback);
    g_particle_control->m_splash_system_id = result;
    return result;
}

u32 EffectSystem::new_bubble(fx32 x, fx32 y, fx32 z)
{
    dPa_c* particle = g_particle_control;
    u32 result = New(particle->m_bubble_system_id, PTCL_BUBBLE, x, y, z, 0, &particle->m_bubble_callback);
    g_particle_control->m_bubble_system_id = result;
    return result;
}
}

namespace ParticleFx {
u32 EffectSystem::new_ripple(fx32 x, fx32 y, fx32 z)
{
    dPa_c* particle = g_particle_control;
    u32 result = New(particle->m_ripple_system_id, PTCL_RIPPLE, x, y, z, 0, &particle->m_ripple_callback);
    g_particle_control->m_ripple_system_id = result;
    return result;
}
}

namespace ParticleFx {
u32 EffectSystem::new_red_flame(fx32 x, fx32 y, fx32 z)
{
    dPa_c* particle = g_particle_control;
    u32 result = New(
            particle->m_red_flame_system_id, PTCL_OBJ_RED_FIRE, x, y, z, 0, &particle->m_red_flame_callback
    );
    g_particle_control->m_red_flame_system_id = result;
    return result;
}

u32 EffectSystem::new_blue_flame(fx32 x, fx32 y, fx32 z)
{
    dPa_c* particle = g_particle_control;
    u32 result = New(
            particle->m_blue_flame_system_id, PTCL_OBJ_BLUE_FIRE, x, y, z, 0, &particle->m_blue_flame_callback
    );
    g_particle_control->m_blue_flame_system_id = result;
    return result;
}

void EffectSystem::new_flamethrower_red_a(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity)
{
    g_particle_control->m_flamethrower_red_a_callback.scale = scale;
    g_particle_control->m_flamethrower_red_a_callback.velocity = velocity;
    g_particle_control->m_flamethrower_red_a_system_id
            = New(g_particle_control->m_flamethrower_red_a_system_id,
                  PTCL_FLAMETHROWER_RED_A,
                  x,
                  y,
                  z,
                  0,
                  &g_particle_control->m_flamethrower_red_a_callback);
}

void EffectSystem::new_flamethrower_red_b(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity)
{
    g_particle_control->m_flamethrower_red_b_callback.scale = scale;
    g_particle_control->m_flamethrower_red_b_callback.velocity = velocity;
    g_particle_control->m_flamethrower_red_b_system_id
            = New(g_particle_control->m_flamethrower_red_b_system_id,
                  PTCL_FLAMETHROWER_RED_B,
                  x,
                  y,
                  z,
                  0,
                  &g_particle_control->m_flamethrower_red_b_callback);
}

void EffectSystem::new_flamethrower_blue_a(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity)
{
    g_particle_control->m_flamethrower_blue_a_callback.scale = scale;
    g_particle_control->m_flamethrower_blue_a_callback.velocity = velocity;
    g_particle_control->m_flamethrower_blue_a_system_id
            = New(g_particle_control->m_flamethrower_blue_a_system_id,
                  PTCL_FLAMETHROWER_BLUE_A,
                  x,
                  y,
                  z,
                  0,
                  &g_particle_control->m_flamethrower_blue_a_callback);
}

void EffectSystem::new_flamethrower_blue_b(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity)
{
    g_particle_control->m_flamethrower_blue_b_callback.scale = scale;
    g_particle_control->m_flamethrower_blue_b_callback.velocity = velocity;
    g_particle_control->m_flamethrower_blue_b_system_id
            = New(g_particle_control->m_flamethrower_blue_b_system_id,
                  PTCL_FLAMETHROWER_BLUE_B,
                  x,
                  y,
                  z,
                  0,
                  &g_particle_control->m_flamethrower_blue_b_callback);
}
}

namespace ParticleFx {
void set_self_destruct_flag(u32 definition_id)
{
    g_particle_control->m_manager->m_definitions[definition_id].data->flags |= SPL_FLAG_SELF_DESTRUCT;
}
}
