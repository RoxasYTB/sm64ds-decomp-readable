#ifndef TRMP2SPINNER_H
#define TRMP2SPINNER_H

#include "base_types.h"
#include "engine/model/model_simple.h"

struct TrampolineSpinner {
    TrampolineSpinner();
    ~TrampolineSpinner();

    dExtSimpleModel_c m_model;
    FxVec3 m_scale;
    FxVec3 m_pos;
    FxVec3 m_vel;
    s16 m_angle_z;
    s16 m_life_timer;
};

typedef char Trmp2SpinnerSizeMustBe0x78[sizeof(TrampolineSpinner) == 0x78 ? 1 : -1];

#endif
