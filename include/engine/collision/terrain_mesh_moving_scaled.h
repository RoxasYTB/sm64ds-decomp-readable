#ifndef DBGW_KCMBGSCLY_H
#define DBGW_KCMBGSCLY_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifdef __cplusplus

struct dBgW_KcMbgSclY : dBgW_KcMbg {
    fx32 scale_y;
    fx32 inv_scale_y;

    virtual ~dBgW_KcMbgSclY();
    virtual void virtual08();
    virtual void get_normal(s16 tri_id, Vector3 &res);
    virtual int detect_clsn(dBgCh_Gnd &ray);
    virtual int detect_clsn(dBgCh_Lin &ray);
    virtual int detect_clsn(dBgCh_SphCrr &sphere);

    dBgW_KcMbgSclY();

    void set_file(KCLFile *file, const Matrix4x3 &mat, fx32 scale, s16 ang_y, CLPSBlock &clps);
    void set_scale_y(fx32 scale_y);
    s32 get_scale_y();
    void to_collider_space(Vector3 *, Vector3 *);
    void to_world_space(Vector3 *, Vector3 *);
};

typedef char DBgWKcMbgSclYSizeMustBe0x1d0[sizeof(dBgW_KcMbgSclY) == 0x1d0 ? 1 : -1];

#endif

#endif
