#include "nnsys/spl/spl_private.h"

#define SPL_POLY_CULL_NONE   0xc0

void spl_util_draw_xy_plane(int tileS, int tileT)
{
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

void spl_util_draw_xz_plane(int tileS, int tileT)
{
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

void spl_util_rotate_xyz(int sin, int cos, MtxFx43* matrix)
{
    int c = FX_MUL((FX32_CONST(1) - cos), FX32_CONST(1.0 / 3));
    int s = FX_MUL(sin, FX32_CONST(0.57735));
    int diag;
    int plus = c + s;
    int minus = c - s;
    diag = c + cos;
    matrix->m[0][0] = diag;
    matrix->m[1][0] = plus;
    matrix->m[2][0] = minus;
    matrix->m[3][0] = 0;
    matrix->m[0][1] = minus;
    matrix->m[1][1] = diag;
    matrix->m[2][1] = plus;
    matrix->m[3][1] = 0;
    matrix->m[0][2] = plus;
    matrix->m[1][2] = minus;
    matrix->m[2][2] = diag;
    matrix->m[3][2] = 0;
}

void spl_util_rotate_y(int sin, int cos, MtxFx43* matrix)
{
    matrix->m[0][0] = cos;
    matrix->m[1][0] = 0;
    matrix->m[2][0] = sin;
    matrix->m[3][0] = 0;
    matrix->m[0][1] = 0;
    matrix->m[1][1] = FX32_ONE;
    matrix->m[2][1] = 0;
    matrix->m[3][1] = 0;
    matrix->m[0][2] = -sin;
    matrix->m[1][2] = 0;
    matrix->m[2][2] = cos;
    matrix->m[3][2] = 0;
}

void spl_draw_billboard(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    s16 aspect_ratio = sys->m_definition->data->aspect_ratio;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43* view = mgr->mDrawMatrix;
    VecFx32 trans;
    MtxFx43 matrix;
    u32 v;
    int sx;
    int sy;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
    trans.x = ptcl->offset.x + ptcl->base_position.x;
    trans.y = ptcl->offset.y + ptcl->base_position.y;
    trans.z = ptcl->offset.z + ptcl->base_position.z;
    MTX_MultVec43(&trans, view, &trans);

    {
        int index = ptcl->angle >> 4;
        int cos;
        int sin;

        sx = FX_MUL(sy, aspect_ratio);
        cos = FX_CosIdx(index);
        sin = FX_SinIdx(index);

        matrix.m[0][0] = FX_MUL(cos, sx);
        matrix.m[1][0] = FX_MUL(-sin, sy);
        matrix.m[0][1] = FX_MUL(sin, sx);
        matrix.m[3][0] = trans.x;
        matrix.m[3][1] = trans.y;
        matrix.m[2][2] = FX32_ONE;
        matrix.m[3][2] = trans.z;
        matrix.m[2][0] = 0;
        matrix.m[1][1] = FX_MUL(cos, sy);
        matrix.m[2][1] = 0;
        matrix.m[0][2] = 0;
        matrix.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&matrix.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        SplParticleData* data = mgr->mCurrentSystem->m_definition->data;
        spl_util_draw_xy_plane((u8)data->textureTileCountS, (u8)data->textureTileCountT);
    }
}

void spl_draw_child_billboard(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    s16 aspect_ratio = sys->m_definition->data->aspect_ratio;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43* view = mgr->mDrawMatrix;
    VecFx32 trans;
    MtxFx43 matrix;
    u32 v;
    int sx;
    int sy;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
    trans.x = ptcl->offset.x + ptcl->base_position.x;
    trans.y = ptcl->offset.y + ptcl->base_position.y;
    trans.z = ptcl->offset.z + ptcl->base_position.z;
    MTX_MultVec43(&trans, view, &trans);

    {
        int index = ptcl->angle >> 4;
        int cos;
        int sin;

        sx = FX_MUL(sy, aspect_ratio);
        cos = FX_CosIdx(index);
        sin = FX_SinIdx(index);

        matrix.m[0][0] = FX_MUL(cos, sx);
        matrix.m[1][0] = FX_MUL(-sin, sy);
        matrix.m[0][1] = FX_MUL(sin, sx);
        matrix.m[3][0] = trans.x;
        matrix.m[3][1] = trans.y;
        matrix.m[2][2] = FX32_ONE;
        matrix.m[3][2] = trans.z;
        matrix.m[2][0] = 0;
        matrix.m[1][1] = FX_MUL(cos, sy);
        matrix.m[2][1] = 0;
        matrix.m[0][2] = 0;
        matrix.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&matrix.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        SplChildDef* child = mgr->mCurrentSystem->m_definition->child;
        spl_util_draw_xy_plane((u8)child->textureTileCountS, (u8)child->textureTileCountT);
    }
}

void spl_draw_directional_billboard(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    s16 aspect_ratio = sys->m_definition->data->aspect_ratio;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43* view = mgr->mDrawMatrix;
    VecFx32 vel_dir;
    VecFx32 trans;
    VecFx32 dir_entry;
    VecFx32 look;
    MtxFx33 rot;
    MtxFx43 matrix;
    u32 v;
    int sx;
    s64 sy;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
    trans.x = ptcl->offset.x + ptcl->base_position.x;
    trans.y = ptcl->offset.y + ptcl->base_position.y;
    trans.z = ptcl->offset.z + ptcl->base_position.z;
    sx = FX_MUL((int)sy, aspect_ratio);

    dir_entry = ptcl->velocity;
    look.x = view->m[0][2];
    look.y = view->m[1][2];
    look.z = view->m[2][2];
    VEC_CrossProduct(&dir_entry, &look, &dir_entry);

    if (dir_entry.x == 0 && dir_entry.y == 0 && dir_entry.z == 0)
        return;

    VEC_Normalize(&dir_entry, &dir_entry);
    MI_Copy36B(view, &rot);
    MTX_MultVec33(&dir_entry, &rot, &dir_entry);
    MTX_MultVec43(&trans, view, &trans);
    vel_dir = ptcl->velocity;
    VEC_Normalize(&vel_dir, &vel_dir);

    {
        int dot = FX_MUL(vel_dir.x, -view->m[0][2]) + FX_MUL(vel_dir.y, -view->m[1][2])
                + FX_MUL(vel_dir.z, -view->m[2][2]);
        int side;
        int stretch;
        int sy2;
        if (dot < 0)
            dot = -dot;
        side = FX32_ONE - dot;
        stretch = FX_MUL(side, (int)mgr->mCurrentSystem->m_definition->data->dbbScale);
        sy2 = FX_MUL(sy, (stretch + FX32_CONST(1)));

        matrix.m[0][0] = FX_MUL(dir_entry.x, sx);
        matrix.m[2][2] = FX32_ONE;
        matrix.m[3][0] = trans.x;
        matrix.m[3][1] = trans.y;
        matrix.m[3][2] = trans.z;
        matrix.m[1][0] = FX_MUL(-dir_entry.y, sy2);
        matrix.m[0][1] = FX_MUL(dir_entry.y, sx);
        matrix.m[2][0] = 0;
        matrix.m[1][1] = FX_MUL(dir_entry.x, sy2);
        matrix.m[2][1] = 0;
        matrix.m[0][2] = 0;
        matrix.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&matrix.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        SplParticleData* data = mgr->mCurrentSystem->m_definition->data;
        spl_util_draw_xy_plane((u8)data->textureTileCountS, (u8)data->textureTileCountT);
    }
}

void spl_draw_child_directional_billboard(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    s16 aspect_ratio = sys->m_definition->data->aspect_ratio;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    const MtxFx43* view = mgr->mDrawMatrix;
    VecFx32 vel_dir;
    VecFx32 trans;
    VecFx32 dir_entry;
    VecFx32 look;
    MtxFx33 rot;
    MtxFx43 matrix;
    u32 v;
    int sx;
    s64 sy;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
    trans.x = ptcl->offset.x + ptcl->base_position.x;
    trans.y = ptcl->offset.y + ptcl->base_position.y;
    trans.z = ptcl->offset.z + ptcl->base_position.z;
    sx = FX_MUL((int)sy, aspect_ratio);

    dir_entry = ptcl->velocity;
    look.x = view->m[0][2];
    look.y = view->m[1][2];
    look.z = view->m[2][2];
    VEC_CrossProduct(&dir_entry, &look, &dir_entry);

    if (dir_entry.x == 0 && dir_entry.y == 0 && dir_entry.z == 0)
        return;

    VEC_Normalize(&dir_entry, &dir_entry);
    MI_Copy36B(view, &rot);
    MTX_MultVec33(&dir_entry, &rot, &dir_entry);
    MTX_MultVec43(&trans, view, &trans);
    vel_dir = ptcl->velocity;
    VEC_Normalize(&vel_dir, &vel_dir);

    {
        int dot = FX_MUL(vel_dir.x, -view->m[0][2]) + FX_MUL(vel_dir.y, -view->m[1][2])
                + FX_MUL(vel_dir.z, -view->m[2][2]);
        int side;
        int stretch;
        int sy2;
        if (dot < 0)
            dot = -dot;
        side = FX32_ONE - dot;
        stretch = FX_MUL(side, (int)mgr->mCurrentSystem->m_definition->data->dbbScale);
        sy2 = FX_MUL(sy, (stretch + FX32_CONST(1)));

        matrix.m[0][0] = FX_MUL(dir_entry.x, sx);
        matrix.m[2][2] = FX32_ONE;
        matrix.m[3][0] = trans.x;
        matrix.m[3][1] = trans.y;
        matrix.m[3][2] = trans.z;
        matrix.m[1][0] = FX_MUL(-dir_entry.y, sy2);
        matrix.m[0][1] = FX_MUL(dir_entry.y, sx);
        matrix.m[2][0] = 0;
        matrix.m[1][1] = FX_MUL(dir_entry.x, sy2);
        matrix.m[2][1] = 0;
        matrix.m[0][2] = 0;
        matrix.m[1][2] = 0;
        G3_Identity();
        G3_MultMtx43(&matrix.m[0][0]);
    }

    G3_Color(ptcl->color);
    {
        SplChildDef* child = mgr->mCurrentSystem->m_definition->child;
        spl_util_draw_xy_plane((u8)child->textureTileCountS, (u8)child->textureTileCountT);
    }
}

extern void MTX_Scale43_(Mat4x3* m, int sx, int sy, int sz);
extern void G3_LoadMtx43(void* m);
extern void G3_MultMtx43(void* m);

void spl_draw_polygon(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    Mat4x3 output;
    Mat4x3 rot;
    Mat4x3 scl;
    u32 v;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    {
        SplParticleData* data = mgr->mCurrentSystem->m_definition->data;
        int index = ptcl->angle >> 4;
        s_rotation_funcs[data->polygonRotAxis](FX_SinIdx(index), FX_CosIdx(index), &rot);
    }

    {
        SplParticleData* data = mgr->mCurrentSystem->m_definition->data;
        int sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
        int sx = FX_MUL(sy, data->aspect_ratio);
        MTX_Scale43_(&scl, sx, sy, sy);
    }

    MTX_Concat43(&scl, &rot, &output);

    output.t.x = ptcl->offset.x + ptcl->base_position.x;
    output.t.y = ptcl->offset.y + ptcl->base_position.y;
    output.t.z = ptcl->offset.z + ptcl->base_position.z;

    G3_LoadMtx43(mgr->mDrawMatrix);
    G3_MultMtx43(&output);

    G3_Color(ptcl->color);
    {
        SplParticleData* data = mgr->mCurrentSystem->m_definition->data;
        s_plane_draw_funcs[data->polygonReferencePlane](data->textureTileCountS, data->textureTileCountT);
    }
}

void spl_draw_child_polygon(SplManagerView* mgr, SplElement* ptcl)
{
    SplSystem* sys = mgr->mCurrentSystem;
    int alpha = (ptcl->visibility.base_alpha * (ptcl->visibility.animAlpha + 1)) >> 5;
    Mat4x3 output;
    Mat4x3 rot;
    Mat4x3 scl;
    u32 v;

    v = sys->polygon_ids.current << 24;
    v |= mgr->mPolygonAttr | SPL_POLY_CULL_NONE;
    v |= alpha << 16;
    REG_POLYGON_ATTR = v;
    REG_POLYGON_ATTR;
    {
        SplPolygonIds* ids = &sys->polygon_ids;
        ids->current++;
        if (sys->polygon_ids.current > sys->polygon_ids.max)
            ids->current = sys->polygon_ids.min;
    }

    if (alpha == 0)
        return;

    {
        SplChildDef* child = mgr->mCurrentSystem->m_definition->child;
        int index = ptcl->angle >> 4;
        s_rotation_funcs[child->flags.polygonRotAxis](FX_SinIdx(index), FX_CosIdx(index), &rot);
    }

    {
        SplParticleDef* def = mgr->mCurrentSystem->m_definition;
        int sy = FX_MUL(ptcl->scale, ptcl->anim_scale);
        s16 aspect_ratio = def->data->aspect_ratio;
        int sx = FX_MUL(sy, aspect_ratio);
        MTX_Scale43_(&scl, sx, sy, sy);
    }

    MTX_Concat43(&rot, &scl, &output);

    output.t.x = ptcl->offset.x + ptcl->base_position.x;
    output.t.y = ptcl->offset.y + ptcl->base_position.y;
    output.t.z = ptcl->offset.z + ptcl->base_position.z;

    G3_LoadMtx43(mgr->mDrawMatrix);
    G3_MultMtx43(&output);

    G3_Color(ptcl->color);
    {
        SplChildDef* child = mgr->mCurrentSystem->m_definition->child;
        s_plane_draw_funcs[child->flags.polygonReferencePlane](
                child->textureTileCountS, child->textureTileCountT
        );
    }
}

void (*s_plane_draw_funcs[])(u8, u8) = {
    (void (*)(u8, u8))spl_util_draw_xy_plane,
    (void (*)(u8, u8))spl_util_draw_xz_plane,
};

void (*s_rotation_funcs[])(int, int, void*) = {
    (void (*)(int, int, void*))spl_util_rotate_y,
    (void (*)(int, int, void*))spl_util_rotate_xyz,
};
