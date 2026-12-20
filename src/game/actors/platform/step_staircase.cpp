#pragma defer_codegen off

#include "game/actors/platform/step_staircase.h"
#include "game/stage/stage_events.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"

#define OBJ_DORIFU_NUM_PLANK_CLSN 5
#define OBJ_DORIFU_NUM_PLANK_MODELS 5
#define OBJ_DORIFU_LAST_PLANK 4

#define OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES 2
#define OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES 2

#define OBJ_DORIFU_EVENT_BIT_PARAM_MASK 15

enum {
    STATE_AWAIT_EVENT_SET = 0,
    STATE_STEP_DOWN = 1,
    STATE_AWAIT_EVENT_CLEAR = 2,
    STATE_STEP_UP = 3
};

void da_obj_dorifu_c_emit_deleting_destructor(daObjDorifu_c* p)
{
    delete p;
}

void da_obj_dorifu_c_emit_destructor(daObjDorifu_c* p)
{
    p->~daObjDorifu_c();
}

s32 daObjDorifu_c::cleanup_resources(DaObjDorifuResources* resources)
{
    for (s32 i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; ++i) {
        if (m_plank_clsn[i].is_enabled())
            m_plank_clsn[i].disable();
        resources[i].model_file->release();
        resources[i].clsn_file->release();
    }
    return 1;
}

s32 daObjDorifu_c::render()
{
    m_plank_models[m_active_plank].render(0);
    return 1;
}

s32 daObjDorifu_c::behavior()
{
    int i;

    switch (m_state) {
        case STATE_AWAIT_EVENT_SET:
            if (Event::get_bit(m_event_bit))
                m_state = STATE_STEP_DOWN;
            break;
        case STATE_STEP_DOWN:
            if (dec_if_above0_byte(&m_step_timer) == 0) {
                m_active_plank--;
                m_step_timer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
            }
            if (m_active_plank == 0) {
                m_active_plank = 0;
                m_state = STATE_AWAIT_EVENT_CLEAR;
            }
            break;
        case STATE_AWAIT_EVENT_CLEAR:
            if (Event::get_bit(m_event_bit) == 0)
                m_state = STATE_STEP_UP;
            break;
        case STATE_STEP_UP:
            if (dec_if_above0_byte(&m_step_timer) == 0) {
                m_active_plank++;
                m_step_timer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
            }
            if (m_active_plank >= OBJ_DORIFU_LAST_PLANK) {
                m_active_plank = OBJ_DORIFU_LAST_PLANK;
                m_state = STATE_AWAIT_EVENT_SET;
            }
            break;
    }

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; i++) {
        if (i == m_active_plank) {
            if (!m_plank_clsn[i].is_enabled())
                m_plank_clsn[i].enable_for(this);
        } else {
            if (m_plank_clsn[i].is_enabled())
                m_plank_clsn[i].disable();
        }
    }
    return 1;
}

s32 daObjDorifu_c::init_resources(DaObjDorifuResources* resources)
{
    s32 i;
    s32 j;
    Mat4x3* source_mat;
    dExtSimpleModel_c* model_dst;
    dBgW_KcMbg* clsn;
    DaObjDorifuResources* clsn_resource = resources;

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_MODELS; ++i)
        m_plank_models[i].set_file(dExtSimpleModel_c::load_file(*resources[i].model_file), 1, -1);

    m_active_plank = OBJ_DORIFU_LAST_PLANK;
    m_step_timer = OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES;
    m_event_bit = create_param & OBJ_DORIFU_EVENT_BIT_PARAM_MASK;
    matrix4_x3_from_rotation_y(&m_plank_models[0].mat4x3, m_angle.y);
    m_plank_models[0].mat4x3.t.x = m_pos.x >> 3;
    m_plank_models[0].mat4x3.t.y = m_pos.y >> 3;
    m_plank_models[0].mat4x3.t.z = m_pos.z >> 3;
    m_platform_mat = m_plank_models[0].mat4x3;
    m_platform_mat.t.x = m_pos.x;
    m_platform_mat.t.y = m_pos.y;
    m_platform_mat.t.z = m_pos.z;

    j = 0;
    source_mat = &m_plank_models[0].mat4x3;
    model_dst = m_plank_models;
    clsn = m_plank_clsn;
    for (; j < OBJ_DORIFU_NUM_PLANK_MODELS; ++j) {
        model_dst->mat4x3 = *source_mat;
        clsn->set_file(
                dBgW_Kc::load_file(*clsn_resource->clsn_file),
                m_platform_mat,
                FX32_CONST(1.0),
                m_angle.y,
                *clsn_resource->clps
        );
        if (j == m_active_plank)
            clsn->enable_for(this);
        model_dst++;
        clsn_resource++;
        clsn++;
    }
    return 1;
}
