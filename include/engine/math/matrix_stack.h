#ifndef SM64DS_MATH_MTXSTACK_H
#define SM64DS_MATH_MTXSTACK_H

#include "game/game_common.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_matrix33.h"
#include "nitro/fx/fx_matrix43.h"

#ifdef __cplusplus
extern "C" {
#endif

void Matrix4x3_FromRotationX(Matrix4x3 *, int);
void Matrix4x3_FromRotationY(Matrix4x3 *m, int angle);
void Matrix4x3_FromRotationZ(Matrix4x3 *, int);
void Matrix4x3_FromTranslation(Matrix4x3 *m, int x, int y, int z);
void Matrix4x3_ApplyInPlaceToRotationX(Matrix4x3 *, short);
void Matrix4x3_ApplyInPlaceToRotationY(Matrix4x3 *m, short angle);
void Matrix4x3_ApplyInPlaceToRotationZ(Matrix4x3 *, short);
void Matrix4x3_ApplyInPlaceToTranslation(Matrix4x3 *m, int x, int y, int z);
void Matrix4x3_ApplyInPlaceToScale(Matrix4x3 *, int, int, int);
void Matrix4x3_ApplyInPlaceToRotationXYZExt(Matrix4x3 *m, int x, int y, int z);
void Matrix4x3_ApplyInPlaceToRotationZXYExt(Matrix4x3 *, int, int, int);
void Matrix4x3_FromRotationXYZExt(Matrix4x3 *, int, int, int);
void Matrix4x3_FromRotationZXYExt(Matrix4x3 *, int, int, int);
void MTX_Concat43(const Matrix4x3 *a, const Matrix4x3 *b, Matrix4x3 *out);
void MTX_Identity43_(Matrix4x3 *);
void MTX_RotX43_(Matrix4x3 *, int, int);
void MTX_RotY43_(Matrix4x3 *, int, int);
void MTX_RotZ43_(Matrix4x3 *, int, int);
void MTX_Scale43_(Matrix4x3 *, int, int, int);
void MTX_Scale43_Veneer(Matrix4x3 *, int, int, int);

void Matrix4x3_FromScaleRotationTranslation(Matrix4x3 *, int, int, int, unsigned short, unsigned short, unsigned short, int, int, int);
void Matrix4x3_AddScaledProduct(const Matrix4x3 *, const Matrix4x3 *, Matrix4x3 *, fx32);
extern Matrix4x3 gScratchMtx;

#ifdef __cplusplus
}

struct MtxStack {
    static Matrix4x3 &get() {
        return gScratchMtx;
    }
    static void copy(const Matrix4x3 &m) {
        gScratchMtx = m;
    }
    static void concat(const Matrix4x3 &m) {
        MTX_Concat43(&m, &gScratchMtx, &gScratchMtx);
    }
    static void transS(int x, int y, int z) {
        Matrix4x3_FromTranslation(&gScratchMtx, x, y, z);
    }
    static void transM(int x, int y, int z) {
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, x, y, z);
    }
    static void transM(const Vector3 &t) {
        transM(t.x, t.y, t.z);
    }
    static void YrotM(short y) {
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, y);
    }
    static void XYZrotM(int x, int y, int z) {
        Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, x, y, z);
    }
    static void XYZrotM(const Vector3_16 &r) {
        XYZrotM(r.x, r.y, r.z);
    }
};

inline void MTX_MultVec33(const VecFx32 *vec, const Matrix3x3 *m, VecFx32 *dst) {
    MTX_MultVec33(vec, (const MtxFx33 *)m, dst);
}
inline void MTX_MultVec43(const VecFx32 *vec, const Matrix4x3 *m, VecFx32 *dst) {
    MTX_MultVec43(vec, (const MtxFx43 *)m, dst);
}
inline int MTX_Inverse43(const Matrix4x3 *src, Matrix4x3 *dst) {
    return MTX_Inverse43((const MtxFx43 *)src, (MtxFx43 *)dst);
}
#endif

#endif
