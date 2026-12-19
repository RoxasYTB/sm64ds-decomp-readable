#include "nnsys/spl/spl_private.h"

#define SPL_POLY_CULL_NONE   0xc0

void SPLUtil_DrawXYPlane(int tileS, int tileT) {
    fx32 s = FX32_ONE << tileS;
    fx32 t = FX32_ONE << tileT;

    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx10(-FX16_CONST(1.0), FX16_CONST(1.0), 0);
    G3_TexCoord(s, 0);
    G3_Vtx10(FX16_CONST(1.0), FX16_CONST(1.0), 0);
    G3_TexCoord(s, t);
    G3_Vtx10(FX16_CONST(1.0), -FX16_CONST(1.0), 0);
    G3_TexCoord(0, t);
    G3_Vtx10(-FX16_CONST(1.0), -FX16_CONST(1.0), 0);
    G3_End();
}

void SPLUtil_DrawXZPlane(int tileS, int tileT) {
    fx32 s = FX32_ONE << tileS;
    fx32 t = FX32_ONE << tileT;

    G3_Begin(GX_BEGIN_QUADS);
    G3_TexCoord(0, 0);
    G3_Vtx10(-FX16_CONST(1.0), 0, FX16_CONST(1.0));
    G3_TexCoord(s, 0);
    G3_Vtx10(FX16_CONST(1.0), 0, FX16_CONST(1.0));
    G3_TexCoord(s, t);
    G3_Vtx10(FX16_CONST(1.0), 0, -FX16_CONST(1.0));
    G3_TexCoord(0, t);
    G3_Vtx10(-FX16_CONST(1.0), 0, -FX16_CONST(1.0));
    G3_End();
}

void SPLUtil_RotateXYZ(int sin, int cos, MtxFx43 *mat) {
    int c = FX_MUL((FX32_CONST(1) - cos), FX32_CONST(1.0 / 3));
    int s = FX_MUL(sin, FX32_CONST(0.57735));
    int diag;
    int plus = c + s;
    int minus = c - s;
    diag = c + cos;
    mat->m[0][0] = diag;
    mat->m[1][0] = plus;
    mat->m[2][0] = minus;
    mat->m[3][0] = 0;
    mat->m[0][1] = minus;
    mat->m[1][1] = diag;
    mat->m[2][1] = plus;
    mat->m[3][1] = 0;
    mat->m[0][2] = plus;
    mat->m[1][2] = minus;
    mat->m[2][2] = diag;
    mat->m[3][2] = 0;
}

void SPLUtil_RotateY(int sin, int cos, MtxFx43 *mat) {
    mat->m[0][0] = cos;
    mat->m[1][0] = 0;
    mat->m[2][0] = sin;
    mat->m[3][0] = 0;
    mat->m[0][1] = 0;
    mat->m[1][1] = FX32_ONE;
    mat->m[2][1] = 0;
    mat->m[3][1] = 0;
    mat->m[0][2] = -sin;
    mat->m[1][2] = 0;
    mat->m[2][2] = cos;
    mat->m[3][2] = 0;
}

void SPLDraw_Billboard(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    s16 aspectRatio = sys->mDefinition->data->aspectRatio;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43 *view = mgr->mDrawMatrix;
    VecFx32 trans;
    MtxFx43 mat;
    u32 v;
    int sx;
    int sy;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->animScale);
    trans.x = ptcl->offset.x + ptcl->basePosition.x;
    trans.y = ptcl->offset.y + ptcl->basePosition.y;
    trans.z = ptcl->offset.z + ptcl->basePosition.z;
    MTX_MultVec43(&trans, view, &trans);

    {
        int idx = ptcl->angle >> 4;
        int cos;
        int sin;

        sx = FX_MUL(sy, aspectRatio);
        cos = FX_CosIdx(idx);
        sin = FX_SinIdx(idx);

        mat.m[0][0] = FX_MUL(cos, sx);
        mat.m[1][0] = FX_MUL(-sin, sy);
        mat.m[0][1] = FX_MUL(sin, sx);
        mat.m[3][0] = trans.x;
        mat.m[3][1] = trans.y;
        mat.m[2][2] = FX32_ONE;
        mat.m[3][2] = trans.z;
        mat.m[2][0] = 0;
        mat.m[1][1] = FX_MUL(cos, sy);
        mat.m[2][1] = 0;
        mat.m[0][2] = 0;
        mat.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&mat.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        PtclData *data = mgr->mCurrentSystem->mDefinition->data;
        SPLUtil_DrawXYPlane((u8)data->textureTileCountS, (u8)data->textureTileCountT);
    }
}

void SPLDraw_Child_Billboard(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    s16 aspectRatio = sys->mDefinition->data->aspectRatio;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43 *view = mgr->mDrawMatrix;
    VecFx32 trans;
    MtxFx43 mat;
    u32 v;
    int sx;
    int sy;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->animScale);
    trans.x = ptcl->offset.x + ptcl->basePosition.x;
    trans.y = ptcl->offset.y + ptcl->basePosition.y;
    trans.z = ptcl->offset.z + ptcl->basePosition.z;
    MTX_MultVec43(&trans, view, &trans);

    {
        int idx = ptcl->angle >> 4;
        int cos;
        int sin;

        sx = FX_MUL(sy, aspectRatio);
        cos = FX_CosIdx(idx);
        sin = FX_SinIdx(idx);

        mat.m[0][0] = FX_MUL(cos, sx);
        mat.m[1][0] = FX_MUL(-sin, sy);
        mat.m[0][1] = FX_MUL(sin, sx);
        mat.m[3][0] = trans.x;
        mat.m[3][1] = trans.y;
        mat.m[2][2] = FX32_ONE;
        mat.m[3][2] = trans.z;
        mat.m[2][0] = 0;
        mat.m[1][1] = FX_MUL(cos, sy);
        mat.m[2][1] = 0;
        mat.m[0][2] = 0;
        mat.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&mat.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        PtclChild *child = mgr->mCurrentSystem->mDefinition->child;
        SPLUtil_DrawXYPlane((u8)child->textureTileCountS, (u8)child->textureTileCountT);
    }
}

void SPLDraw_DirectionalBillboard(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    s16 aspectRatio = sys->mDefinition->data->aspectRatio;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43 *view = mgr->mDrawMatrix;
    VecFx32 velDir;
    VecFx32 trans;
    VecFx32 dir;
    VecFx32 look;
    MtxFx33 rot;
    MtxFx43 mat;
    u32 v;
    int sx;
    s64 sy;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->animScale);
    trans.x = ptcl->offset.x + ptcl->basePosition.x;
    trans.y = ptcl->offset.y + ptcl->basePosition.y;
    trans.z = ptcl->offset.z + ptcl->basePosition.z;
    sx = FX_MUL((int)sy, aspectRatio);

    dir = ptcl->velocity;
    look.x = view->m[0][2];
    look.y = view->m[1][2];
    look.z = view->m[2][2];
    VEC_CrossProduct(&dir, &look, &dir);

    if (dir.x == 0 && dir.y == 0 && dir.z == 0)
        return;

    VEC_Normalize(&dir, &dir);
    MI_Copy36B(view, &rot);
    MTX_MultVec33(&dir, &rot, &dir);
    MTX_MultVec43(&trans, view, &trans);
    velDir = ptcl->velocity;
    VEC_Normalize(&velDir, &velDir);

    {
        int dot = FX_MUL(velDir.x, -view->m[0][2]) + FX_MUL(velDir.y, -view->m[1][2]) +
                  FX_MUL(velDir.z, -view->m[2][2]);
        int side;
        int stretch;
        int sy2;
        if (dot < 0)
            dot = -dot;
        side = FX32_ONE - dot;
        stretch = FX_MUL(side, (int)mgr->mCurrentSystem->mDefinition->data->dbbScale);
        sy2 = FX_MUL(sy, (stretch + FX32_CONST(1)));

        mat.m[0][0] = FX_MUL(dir.x, sx);
        mat.m[2][2] = FX32_ONE;
        mat.m[3][0] = trans.x;
        mat.m[3][1] = trans.y;
        mat.m[3][2] = trans.z;
        mat.m[1][0] = FX_MUL(-dir.y, sy2);
        mat.m[0][1] = FX_MUL(dir.y, sx);
        mat.m[2][0] = 0;
        mat.m[1][1] = FX_MUL(dir.x, sy2);
        mat.m[2][1] = 0;
        mat.m[0][2] = 0;
        mat.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&mat.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        PtclData *data = mgr->mCurrentSystem->mDefinition->data;
        SPLUtil_DrawXYPlane((u8)data->textureTileCountS, (u8)data->textureTileCountT);
    }
}

void SPLDraw_Child_DirectionalBillboard(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    s16 aspectRatio = sys->mDefinition->data->aspectRatio;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43 *view = mgr->mDrawMatrix;
    VecFx32 velDir;
    VecFx32 trans;
    VecFx32 dir;
    VecFx32 look;
    MtxFx33 rot;
    MtxFx43 mat;
    u32 v;
    int sx;
    s64 sy;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->animScale);
    trans.x = ptcl->offset.x + ptcl->basePosition.x;
    trans.y = ptcl->offset.y + ptcl->basePosition.y;
    trans.z = ptcl->offset.z + ptcl->basePosition.z;
    sx = FX_MUL((int)sy, aspectRatio);

    dir = ptcl->velocity;
    look.x = view->m[0][2];
    look.y = view->m[1][2];
    look.z = view->m[2][2];
    VEC_CrossProduct(&dir, &look, &dir);

    if (dir.x == 0 && dir.y == 0 && dir.z == 0)
        return;

    VEC_Normalize(&dir, &dir);
    MI_Copy36B(view, &rot);
    MTX_MultVec33(&dir, &rot, &dir);
    MTX_MultVec43(&trans, view, &trans);
    velDir = ptcl->velocity;
    VEC_Normalize(&velDir, &velDir);

    {
        int dot = FX_MUL(velDir.x, -view->m[0][2]) + FX_MUL(velDir.y, -view->m[1][2]) +
                  FX_MUL(velDir.z, -view->m[2][2]);
        int side;
        int stretch;
        int sy2;
        if (dot < 0)
            dot = -dot;
        side = FX32_ONE - dot;
        stretch = FX_MUL(side, (int)mgr->mCurrentSystem->mDefinition->data->dbbScale);
        sy2 = FX_MUL(sy, (stretch + FX32_CONST(1)));

        mat.m[0][0] = FX_MUL(dir.x, sx);
        mat.m[2][2] = FX32_ONE;
        mat.m[3][0] = trans.x;
        mat.m[3][1] = trans.y;
        mat.m[3][2] = trans.z;
        mat.m[1][0] = FX_MUL(-dir.y, sy2);
        mat.m[0][1] = FX_MUL(dir.y, sx);
        mat.m[2][0] = 0;
        mat.m[1][1] = FX_MUL(dir.x, sy2);
        mat.m[2][1] = 0;
        mat.m[0][2] = 0;
        mat.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&mat.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        PtclChild *child = mgr->mCurrentSystem->mDefinition->child;
        SPLUtil_DrawXYPlane((u8)child->textureTileCountS, (u8)child->textureTileCountT);
    }
}

extern void MTX_Scale43_(Matrix4x3 *m, int sx, int sy, int sz);
extern void G3_LoadMtx43(void *m);
extern void G3_MultMtx43(void *m);

void SPLDraw_Polygon(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    Matrix4x3 out;
    Matrix4x3 rot;
    Matrix4x3 scl;
    u32 v;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    {
        PtclData *data = mgr->mCurrentSystem->mDefinition->data;
        int idx = ptcl->angle >> 4;
        sRotationFunctions[data->polygonRotAxis](FX_SinIdx(idx), FX_CosIdx(idx), &rot);
    }

    {
        PtclData *data = mgr->mCurrentSystem->mDefinition->data;
        int sy = FX_MUL(ptcl->scale, ptcl->animScale);
        int sx = FX_MUL(sy, data->aspectRatio);
        MTX_Scale43_(&scl, sx, sy, sy);
    }

    MTX_Concat43(&scl, &rot, &out);

    out.t.x = ptcl->offset.x + ptcl->basePosition.x;
    out.t.y = ptcl->offset.y + ptcl->basePosition.y;
    out.t.z = ptcl->offset.z + ptcl->basePosition.z;

    G3_LoadMtx43(mgr->mDrawMatrix);
    G3_MultMtx43(&out);

    G3_Color(ptcl->color);
    {
        PtclData *data = mgr->mCurrentSystem->mDefinition->data;
        sPlaneDrawingFunctions[data->polygonReferencePlane](data->textureTileCountS,
                                                            data->textureTileCountT);
    }
}

void SPLDraw_Child_Polygon(ManagerView *mgr, ParticleElement *ptcl) {
    ParticleSystem *sys = mgr->mCurrentSystem;
    int alpha = (ptcl->visibility.baseAlpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    Matrix4x3 out;
    Matrix4x3 rot;
    Matrix4x3 scl;
    u32 v;

    v = sys->polygonIDs.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        PolygonIDs *ids = &sys->polygonIDs;
        ids->current++;
        if (sys->polygonIDs.current > sys->polygonIDs.max)
            ids->current = sys->polygonIDs.min;
    }

    if (alpha == 0)
        return;

    {
        PtclChild *child = mgr->mCurrentSystem->mDefinition->child;
        int idx = ptcl->angle >> 4;
        sRotationFunctions[child->flags.polygonRotAxis](FX_SinIdx(idx), FX_CosIdx(idx), &rot);
    }

    {
        PtclDef *def = mgr->mCurrentSystem->mDefinition;
        int sy = FX_MUL(ptcl->scale, ptcl->animScale);
        s16 aspectRatio = def->data->aspectRatio;
        int sx = FX_MUL(sy, aspectRatio);
        MTX_Scale43_(&scl, sx, sy, sy);
    }

    MTX_Concat43(&rot, &scl, &out);

    out.t.x = ptcl->offset.x + ptcl->basePosition.x;
    out.t.y = ptcl->offset.y + ptcl->basePosition.y;
    out.t.z = ptcl->offset.z + ptcl->basePosition.z;

    G3_LoadMtx43(mgr->mDrawMatrix);
    G3_MultMtx43(&out);

    G3_Color(ptcl->color);
    {
        PtclChild *child = mgr->mCurrentSystem->mDefinition->child;
        sPlaneDrawingFunctions[child->flags.polygonReferencePlane](child->textureTileCountS,
                                                                   child->textureTileCountT);
    }
}

void (*sPlaneDrawingFunctions[])(u8, u8) = {
    (void (*)(u8, u8))SPLUtil_DrawXYPlane,
    (void (*)(u8, u8))SPLUtil_DrawXZPlane,
};

void (*sRotationFunctions[])(int, int, void *) = {
    (void (*)(int, int, void *))SPLUtil_RotateY,
    (void (*)(int, int, void *))SPLUtil_RotateXYZ,
};
