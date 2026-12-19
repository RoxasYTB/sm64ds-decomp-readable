#ifndef DBGW_KCMBGSCLY_H
#define DBGW_KCMBGSCLY_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifdef __cplusplus

struct dBgW_KcMbgSclY : dBgW_KcMbg {
    fx32 scaleY;
    fx32 invScaleY;

    virtual ~dBgW_KcMbgSclY();
    virtual void Virtual08();
    virtual void GetNormal(s16 triID, Vector3 &res);
    virtual int DetectClsn(dBgCh_Gnd &ray);
    virtual int DetectClsn(dBgCh_Lin &ray);
    virtual int DetectClsn(dBgCh_SphCrr &sphere);

    dBgW_KcMbgSclY();

    void SetFile(KCL_File *file, const Matrix4x3 &mat, fx32 scale, s16 angY, CLPS_Block &clps);
    void SetScaleY(fx32 scaleY);
    s32 GetScaleY();
    void ToColliderSpace(Vector3 *, Vector3 *);
    void ToWorldSpace(Vector3 *, Vector3 *);
};

typedef char dBgW_KcMbgSclY_size_must_be_0x1d0[sizeof(dBgW_KcMbgSclY) == 0x1d0 ? 1 : -1];

#endif

#endif
