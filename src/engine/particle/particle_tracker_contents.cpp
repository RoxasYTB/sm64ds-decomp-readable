#include "engine/particle/particle_engine.h"

#define PA_EMITTERS_PER_LEVEL   0x40
#define PA_NUM_BUCKETS          16
#define PA_BUCKET_MASK          0xf
#define PA_SYSTEM_SELF_DESTRUCT     0x4000
#define PA_FIXED_POLYGON_ID     5

bool dPa_c::level_c::LevelEmitter::entry(
        u32 id, u32 name_id, FxVec3& position, const Vector316f* direction, callback_c* callback
)
{
    ParticleFx::EffectSystemDef::PoolData& data = *g_particle_control->m_manager->m_definitions[name_id].data;
    data.flags &= ~PA_SYSTEM_SELF_DESTRUCT;
    m_emitter = g_particle_control->m_manager->add_system(name_id, position);
    if (m_emitter == 0)
        return false;
    if (name_id == 0x52 || name_id == 0x50) {
        if (m_emitter->polygon_ids.min <= PA_FIXED_POLYGON_ID
            && m_emitter->polygon_ids.max >= PA_FIXED_POLYGON_ID)
            m_emitter->polygon_ids.current = PA_FIXED_POLYGON_ID;
    }
    m_saved_callback_value = data.callback_value;
    data.callback_value = 0;
    if (direction != 0) {
        ParticleFx::EffectSystem* created_system = m_emitter;
        created_system->direction.x = direction->x;
        created_system->direction.y = direction->y;
        created_system->direction.z = direction->z;
    }
    if (callback != 0)
        callback->emit_particles(*m_emitter);
    m_id = id;
    m_name_id = name_id;
    m_status = 1;
    m_callback = callback;
    m_pre = 0;
    m_next = 0;
    return true;
}

void dPa_c::level_c::LevelEmitter::release_all()
{
    ParticleFx::EffectSystemDef::PoolData& data = *g_particle_control->m_manager->m_definitions[m_name_id].data;
    data.callback_value = m_saved_callback_value;
    m_emitter->terminate = 1;
    m_id = 0;
}

dPa_c::level_c::level_c()
{
    LevelEmitter* emitter = m_emitter;
    int i;
    do {
        emitter->m_id = 0;
        emitter++;
    } while (emitter != &m_emitter[PA_EMITTERS_PER_LEVEL]);
    m_last_id = 0;
    m_free_no = 0;
    for (i = 0; i < PA_NUM_BUCKETS; i++)
        m_table[i] = 0;
}

static inline int is_requested(const dPa_c::level_c::LevelEmitter* emitter)
{
    return emitter->m_status == 1;
}

void dPa_c::level_c::tick_emitters()
{
    LevelEmitter* emitter = m_emitter;
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++, emitter++) {
        if (emitter->m_id == 0)
            continue;
        if (emitter->m_callback != 0) {
            bool callback_active = emitter->m_status == 1;
            if (emitter->m_callback->on_update(*emitter->m_emitter, callback_active))
                emitter->m_status = 1;
        }
        if (is_requested(emitter)) {
            emitter->m_status = 0;
            continue;
        }
        cut_table(emitter);
        m_free_no = i;
    }
}

void dPa_c::level_c::release_all()
{
    LevelEmitter* emitter = m_emitter;
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++, emitter++) {
        if (emitter->m_id != 0) {
            emitter->m_status = 0;
            cut_table(emitter);
            m_free_no = i;
        }
    }
}

dPa_c::level_c::LevelEmitter* dPa_c::level_c::find_emitter(u32 id)
{
    if (id == 0)
        return 0;
    LevelEmitter* emitter = m_table[id & PA_BUCKET_MASK];
    while (emitter) {
        if (id == emitter->m_id)
            return emitter;
        emitter = emitter->m_next;
    }
    return 0;
}

u32 dPa_c::level_c::entry(u32 name_id, FxVec3& position, const Vector316f* direction, callback_c* callback)
{
    int i;
    for (i = 0; i < PA_EMITTERS_PER_LEVEL; i++) {
        if (m_emitter[m_free_no].m_id == 0) {
            ++m_last_id;
            if (m_last_id == 0)
                ++m_last_id;
            if (!m_emitter[m_free_no].entry(m_last_id, name_id, position, direction, callback))
                return 0;
            add_table(&m_emitter[m_free_no]);
            return m_last_id;
        }
        m_free_no = (m_free_no + 1) % 64;
    }
    return 0;
}

void dPa_c::level_c::add_table(LevelEmitter* emitter)
{
    int index = emitter->m_id & PA_BUCKET_MASK;
    LevelEmitter* head = m_table[index];
    if (head == 0) {
        m_table[index] = emitter;
    } else {
        head->m_pre = emitter;
        emitter->m_next = m_table[index];
        m_table[index] = emitter;
    }
}

void dPa_c::level_c::cut_table(LevelEmitter* emitter)
{
    LevelEmitter* pre = emitter->m_pre;
    LevelEmitter* next = emitter->m_next;
    if (pre == 0)
        m_table[emitter->m_id & PA_BUCKET_MASK] = next;
    else
        pre->m_next = next;
    if (next != 0)
        next->m_pre = pre;
    emitter->release_all();
}
