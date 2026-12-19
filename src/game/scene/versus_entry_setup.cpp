#include "game/scene/versus_entry_scene.h"
#include "game/scene/versus_entry_mesh.h"
#include "engine/model/model_file.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "engine/heap/memory_api.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"

#define ENTRY_RIPPLE_FRAMES 100
#define ENTRY_GRID_DIM      20
#define ENTRY_MAT_TEX_FMT(p)    (((p) >> 0x1a) & 7)
#define ENTRY_MAT_TEX_SIZE_S(p) (((p) >> 0x14) & 7)
#define ENTRY_MAT_TEX_SIZE_T(p) (((p) >> 0x17) & 7)
#define ENTRY_MESH_POLYGON_ATTR 0x11f0088
#define ENTRY_SMALL_PALETTE_BYTES 8
#define ENTRY_TOUCH_SCALE_SHIFT 3
#define ENTRY_NORMAL_AXIS(c)    ((c) >> 3 & 0x3ff)
#define ENTRY_RIPPLE_SPEED      0x18444
#define ENTRY_RIPPLE_AMPLITUDE  0x3a000
#define ENTRY_RIPPLE_DECAY      0x947
#define ENTRY_RIPPLE_WAVELENGTH 364
#define ENTRY_TEX_EXTENT        0x80000
#define ENTRY_MESH_HANDLER_BEHAVIOR 1
#define ENTRY_MESH_HANDLER_RENDER   2

enum EntryMeshFileId {
    FILE_RAINBOW_BMD = 0x8418,
};

#pragma defer_codegen off

void* d_sc_entry_c_class_init_entry(void)
{
    return new dScEntry_c;
}

extern "C" {
void G3_LoadMtx43(void*);
}
unsigned int vram_alloc_palette(const void*, unsigned int);
unsigned int vram_alloc_palette_from_end(const void*, unsigned int);

extern Mat4x3 g_view_mtx;

extern ModelFileRefB entry_mesh_texture_file;
extern entry_mesh_handler entry_mesh_handlers[3];

void VsEntryMesh::send_material()
{
    REG_DIF_AMB = m_material.dif_amb;
    REG_SPE_EMI = m_material.spe_emi;
    G3_TexImageParam(
            (GXTexFmt)ENTRY_MAT_TEX_FMT(m_material.param),
            GX_TEXGEN_NONE,
            (GXTexSizeS)ENTRY_MAT_TEX_SIZE_S(m_material.param),
            (GXTexSizeT)ENTRY_MAT_TEX_SIZE_T(m_material.param),
            GX_TEXREPEAT_NONE,
            GX_TEXFLIP_NONE,
            (GXTexPlttColor0)((m_material.param >> 0x1d) & 1),
            m_material.texAddr
    );
    G3_TexPlttBase(m_material.pltAddr, (GXTexFmt)ENTRY_MAT_TEX_FMT(m_material.param));
    REG_POLYGON_ATTR = ENTRY_MESH_POLYGON_ATTR;
}

void VsEntryMesh::calc_matrix()
{
    matrix4_x3_from_translation(
            &g_scratch_mtx, (m_pos.x - FX32_CONST(250)) >> 3, (m_pos.y - FX32_CONST(250)) >> 3, m_pos.z >> 3
    );
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    m_mtx = g_scratch_mtx;
    MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
    m_inv_mtx = g_scratch_mtx;
}

struct BMDMaterialColors {
    char pad_00[0x28];
    int dif_amb;
    int spe_emi;
};
typedef char BMDMaterialColorsSizeMustBe0x30[sizeof(BMDMaterialColors) == 0x30 ? 1 : -1];

int VsEntryMesh::load_texture(BMDFile* file)
{
    char* d;
    BMDTexture* tex;
    BMDPalette* pal;
    int sz;

    tex = file->textures;
    d = (char*)file->materials;
    pal = file->palettes;

    m_material.texAddr
            = dExtSimpleModel_c::load_compressed_texture_to_vram(tex->data, tex->size, tex->data + tex->size);
    sz = pal->size;
    if (sz <= ENTRY_SMALL_PALETTE_BYTES)
        m_material.pltAddr = vram_alloc_palette(pal->data, sz);
    else
        m_material.pltAddr = vram_alloc_palette_from_end(pal->data, sz);
    m_material.dif_amb = ((BMDMaterialColors*)d)->dif_amb;
    m_material.spe_emi = ((BMDMaterialColors*)d)->spe_emi;
    m_material.param = tex->flags;
    if (m_material.texAddr == 0 || m_material.pltAddr == 0)
        return 0;
    return 1;
}

void VsEntryMesh::touch_at(FxVec3* touch)
{
    FxVec3 origin;
    FxVec3 r;
    FxVec3 out;
    origin.x = 0;
    origin.y = FX32_CONST(350);
    origin.z = -FX32_CONST(800);
    vec3_sub(&out, &origin, touch);
    vec3_asr(&r, &out, ENTRY_TOUCH_SCALE_SHIFT);
    r.x = r.x + FX32_CONST(250);
    r.y = r.y + FX32_CONST(250);
    start_ripple(r.x, r.y);
}

void VsEntryMesh::calc_normals()
{
    VecFx32 ej;
    VecFx32 ei;
    VecFx32 n;
    VsEntryMeshVertex* p;
    int i;
    int j;

    p = m_vertices;

    for (i = 0; i < m_grid_dim[1]; i++) {
        for (j = 0; j < m_grid_dim[0]; j++) {
            int* q;
            int z = 0;
            q = (int*)&ej;
            q[0] = z;
            q[1] = z;
            q[2] = z;
            q = (int*)&ei;
            q[0] = z;
            q[1] = z;
            q[2] = z;
            q = (int*)&n;
            q[0] = z;
            q[1] = z;
            q[2] = z;

            if (j == 0)
                VEC_Subtract(&p->pos, &(p + 1)->pos, &ej);
            else if (j == m_grid_dim[0] - 1)
                VEC_Subtract(&(p - 1)->pos, &p->pos, &ej);
            else
                VEC_Subtract(&(p - 1)->pos, &(p + 1)->pos, &ej);

            if (i == 0)
                VEC_Subtract(&p->pos, &(p + m_grid_dim[1])->pos, &ei);
            else if (i == m_grid_dim[1] - 1)
                VEC_Subtract(&(p - m_grid_dim[1])->pos, &p->pos, &ei);
            else
                VEC_Subtract(&(p - m_grid_dim[1])->pos, &(p + m_grid_dim[1])->pos, &ei);

            VEC_CrossProduct(&ej, &ei, &n);
            n.z >>= 1;
            VEC_Normalize(&n, &n);
            p->normal = ENTRY_NORMAL_AXIS(n.x) | (ENTRY_NORMAL_AXIS(n.y) << 10)
                    | (ENTRY_NORMAL_AXIS(n.z) << 20);
            p++;
        }
    }
}

void VsEntryMesh::pin_border()
{
    int i;
    for (i = 0; i < m_num_vertices; i++) {
        VsEntryMeshVertex* v = &m_vertices[i];
        if (v->pos.x == 0 || v->pos.x == FX32_CONST(500) || v->pos.y == 0 || v->pos.y == FX32_CONST(500))
            v->pos.z = 0;
    }
}

int VsEntryMesh::ripple_height(int dist)
{
    int cnt = m_ripple_timer;
    int amp, slope, decay, envelope, idx, sine;
    short phase;
    if (cnt == 0)
        return 0;
    if (dist > (ENTRY_RIPPLE_FRAMES - cnt) * ENTRY_RIPPLE_SPEED)
        return 0;
    phase = ripple_phase(dist);
    amp = ripple_amplitude(ENTRY_RIPPLE_FRAMES - m_ripple_timer);
    slope = FX_Div(amp, FX32_CONST(900));
    decay = FX_MUL((-slope), dist);
    envelope = amp + decay;
    if (envelope < 0)
        envelope = 0;
    idx = (unsigned short)phase >> 4;
    sine = FX_SinCosTable_[idx * 2];
    return FX_MUL(sine, envelope);
}

int VsEntryMesh::ripple_amplitude(int age)
{
    return ENTRY_RIPPLE_AMPLITUDE - age * ENTRY_RIPPLE_DECAY;
}

short VsEntryMesh::ripple_phase(int dist)
{
    int t = FX_Div(DEG(360) - 1, FX32_CONST(ENTRY_RIPPLE_WAVELENGTH));
    int v = FX_MUL(dist, t);
    return (v - m_ripple_phase);
}

void VsEntryMesh::calc_distances()
{
    int i;
    for (i = 0; i < m_num_vertices; i++) {
        VsEntryMeshVertex* v = &m_vertices[i];
        VecFx32 flat = v->pos;
        flat.z = 0;
        v->dist = vec3_dist(&m_ripple_center, &flat);
    }
}

void VsEntryMesh::start_ripple(int x, int y)
{
    m_ripple_center.x = x;
    m_ripple_center.y = y;
    m_ripple_center.z = 0;
    calc_distances();
    m_ripple_timer = ENTRY_RIPPLE_FRAMES;
}

void VsEntryMesh::draw_grid()
{
    Mat4x3 mtx;
    int i, j;

    G3_PushMtx();
    MTX_Concat43(&m_mtx, &g_view_mtx, &mtx);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&mtx);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(&mtx);
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    send_material();

    G3_Scale(FX32_CONST(16), FX32_CONST(16), FX32_CONST(16));

    for (i = 0; i < m_grid_dim[0] - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (j = 0; j < m_grid_dim[1]; j++) {
            VsEntryMeshVertex* p0 = &m_vertices[i + j * m_grid_dim[1]];
            VsEntryMeshVertex* p1 = &m_vertices[i + 1 + j * m_grid_dim[1]];

            REG_TEXCOORD = p0->tex_coord;
            REG_NORMAL = p0->normal;
            G3_Vtx(p0->pos.x >> 7, p0->pos.y >> 7, p0->pos.z >> 7);
            REG_TEXCOORD = p1->tex_coord;
            REG_NORMAL = p1->normal;
            G3_Vtx(p1->pos.x >> 7, p1->pos.y >> 7, p1->pos.z >> 7);
        }
        G3_End();
    }
    G3_PopMtx(1);
}

void VsEntryMesh::update_ripple()
{
    int i;
    if (dec_if_above0_short(&m_ripple_timer) == 0)
        return;
    for (i = 0; i < m_num_vertices; i++) {
        VsEntryMeshVertex* v = &m_vertices[i];
        v->pos.z = ripple_height(v->dist);
    }
    calc_normals();
    pin_border();
    m_ripple_phase = m_ripple_phase + DEG(24);
}

void VsEntryMesh::init_grid()
{
    int x = 0;
    int y = 0;
    int row, col;

    for (row = 0; row < m_grid_dim[1]; row++) {
        for (col = 0; col < m_grid_dim[0]; col++) {
            VsEntryMeshVertex* v = &m_vertices[row * m_grid_dim[1] + col];
            v->pos.x = x;
            v->pos.y = y;
            v->pos.z = 0;
            v->normal = GX_VECFX10(0, 0, FX32_ONE - 1);
            int du = ENTRY_TEX_EXTENT / (m_grid_dim[0] - 1);
            int dv = ENTRY_TEX_EXTENT / (m_grid_dim[1] - 1);
            int s = du * col;
            int t = ENTRY_TEX_EXTENT - dv * row;
            v->tex_coord = GX_ST(s, t);
            if (col == m_grid_dim[0] - 2)
                x = FX32_CONST(500);
            else
                x += FX32_CONST(500) / (m_grid_dim[0] - 1);
        }
        x = 0;
        if (row == m_grid_dim[1] - 2)
            y = FX32_CONST(500);
        else
            y += FX32_CONST(500) / (m_grid_dim[1] - 1);
    }
}

int VsEntryMesh::destroy()
{
    ::operator delete[](m_vertices);
    return 1;
}

int VsEntryMesh::render()
{
    (this->*m_state[ENTRY_MESH_HANDLER_RENDER])();
    return 1;
}

int VsEntryMesh::behavior()
{
    (this->*m_state[ENTRY_MESH_HANDLER_BEHAVIOR])();
    return 1;
}

int VsEntryMesh::init(const FxVec3* pos, int angle_y)
{
    m_grid_dim[0] = ENTRY_GRID_DIM;
    m_grid_dim[1] = ENTRY_GRID_DIM;
    m_num_vertices = m_grid_dim[0] * m_grid_dim[1];
    m_vertices = (VsEntryMeshVertex*)::operator new[](m_num_vertices * sizeof(VsEntryMeshVertex));
    load_texture((BMDFile*)entry_mesh_texture_file.load_bmd_rebased());
    entry_mesh_texture_file.release();
    m_state = entry_mesh_handlers;
    (this->*(*m_state))();
    m_pos.x = pos->x;
    m_pos.y = pos->y;
    m_pos.z = pos->z;
    m_angle_x = 0;
    m_angle_y = angle_y;
    m_angle_z = 0;
    calc_matrix();
    return 1;
}

ModelFileRefB entry_mesh_texture_file(FILE_RAINBOW_BMD);

extern "C" entry_mesh_handler entry_mesh_handlers[3] = {
    &VsEntryMesh::init_grid,
    &VsEntryMesh::update_ripple,
    &VsEntryMesh::draw_grid,
};

extern "C" {
u32 s_entry_entry_bss_tail[5];
}
