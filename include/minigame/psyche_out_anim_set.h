#ifndef DMG3DESPANIMSET_C_H
#define DMG3DESPANIMSET_C_H

#include "engine/model/model_material_anim.h"
#include "engine/model/model_animated.h"

struct DMg3DEspAnimSetC {
    DMg3DEspAnimSetC();
    ~DMg3DEspAnimSetC();

    void Reset();
    void Behavior();
    void Render();
    void init_resources();

    void set_repeats(s16 repeats);
    void set_period(s16 period);
    void set_speed(s32 speed);

    dExtAnmModel_c m_models[3];
    dExtAnmMaterial_c m_material_changers[3];
    s32 m_active[3];
    s32 m_speed;
    s16 m_repeats;
    s16 m_phase;
    s16 m_period;
    u8 pad_17e[0x02];
};

typedef char DMg3DEspAnimSetCSizeMustBe0x180[
    sizeof(DMg3DEspAnimSetC) == 0x180 ? 1 : -1];

#endif
