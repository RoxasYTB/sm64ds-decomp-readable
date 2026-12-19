#ifndef TRMP2SPINNER_H
#define TRMP2SPINNER_H

#include "base_types.h"
#include "engine/model/model_simple.h"

struct Trmp2Spinner {
    Trmp2Spinner();
    ~Trmp2Spinner();

    dExtSimpleModel_c m_model;
    Vector3 m_scale;
    Vector3 m_pos;
    Vector3 m_vel;
    s16 m_angle_z;
    s16 m_life_timer; 
};

typedef char Trmp2SpinnerSizeMustBe0x78[sizeof(Trmp2Spinner) == 0x78 ? 1 : -1];

#endif
