#include "game/actors/object/painting.h"
#include "game/game_common.h"
#include "game/player/player_actor.h"
#include "engine/model/model_simple.h"
#include "engine/file/shared_file_ref.h"
#include "game/actors/enemy/monty_mole_matrix.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"

#define PIC_GATE_LOAD_MATERIAL_WAVE_TIMER_FRAMES_LIMIT 0

#define PIC_GATE_POS_SHIFT 3
#define PIC_GATE_POLYGON_ATTR_FLAT 0x11f0088
#define PIC_GATE_POLYGON_ATTR_RIPPLE 0x01000088
#define PIC_GATE_ALPHA_OPAQUE 0x1f
#define PIC_GATE_ALPHA_TRANSLUCENT 0x14
#define PIC_GATE_KIND_TRANSLUCENT 7
#define PIC_GATE_KIND_OWN_WAVE 4
#define PIC_GATE_WAVE_ROW_KIND_A 12
#define PIC_GATE_WAVE_ROW_KIND_B 13
#define PIC_GATE_NUM_FRONT_WAVE_ROWS 6
#define PIC_GATE_TEXTURE_RECORD_SIZE 0x18
#define PIC_GATE_SMALL_PALETTE_SIZE 8
#define PIC_GATE_NORMAL_COMPONENT_MASK 0x3ff
#define PIC_GATE_NORMAL_FLAT_PACKED 0x1ff00000
#define PIC_GATE_PHASE_CYCLE 0xffff
#define PIC_GATE_NUM_CORNERS 4

#pragma defer_codegen off

extern "C" void G3_LoadMtx43(void* m);
void play_bank3_sound_at_position(u32 id, const FxVec3* pos);
u32 vram_alloc_palette(const void* src, u32 size);
unsigned int vram_alloc_palette_from_end(const void* src, unsigned int size);

extern Mat4x3 g_view_mtx;
extern const daPicGate_c::RippleParams s_wave_params_by_shape[7];
extern SharedFileRef* const s_picture_model_files[19];
extern unsigned char s_picture_texture_records[];
extern unsigned char s_picture_texture_loaded[];

daPicGate_c::~daPicGate_c()
{ }

void daPicGate_c::load_material()
{
    MontyMoleMatrix* mat = (MontyMoleMatrix*)m_tex_record;
    unsigned char mode = (create_param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK;
    u32 dif_amb = mat->dif_amb;
    if (mode >= PIC_GATE_STATE_FIRST_FLAT || m_wave_timer == PIC_GATE_LOAD_MATERIAL_WAVE_TIMER_FRAMES_LIMIT)
        dif_amb |= PIC_GATE_AMBIENT_WHITE;
    REG_DIF_AMB = dif_amb;
    REG_SPE_EMI = ((MontyMoleMatrix*)m_tex_record)->spe_emi;
    {
        MontyMoleMatrix* m2 = (MontyMoleMatrix*)m_tex_record;
        G3_TexImageParam(
                (GXTexFmt)PIC_GATE_TEX_FORMAT(m2->param),
                GX_TEXGEN_NONE,
                (GXTexSizeS)PIC_GATE_TEX_SIZE_S(m2->param),
                (GXTexSizeT)PIC_GATE_TEX_SIZE_T(m2->param),
                GX_TEXREPEAT_NONE,
                GX_TEXFLIP_NONE,
                (GXTexPlttColor0)((m2->param >> 29) & 1),
                m2->texAddr
        );
    }
    {
        MontyMoleMatrix* m3 = (MontyMoleMatrix*)m_tex_record;
        G3_TexPlttBase(m3->pltAddr, (GXTexFmt)PIC_GATE_TEX_FORMAT(m3->param));
    }
    REG_POLYGON_ATTR = PIC_GATE_POLYGON_ATTR_FLAT;
}

void daPicGate_c::build_gate_matrix()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, PIC_GATE_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    matrix4_x3_apply_in_place_to_translation(
            &g_scratch_mtx,
            -(((unsigned char)(create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * PIC_GATE_CELL_SIZE) / 2 >> 3,
            0,
            0
    );
    m_mtx = g_scratch_mtx;
    MTX_Inverse43(&g_scratch_mtx, &g_scratch_mtx);
    m_inv_mtx = g_scratch_mtx;
}

u8* daPicGate_c::load_texture(s32 i)
{
    int off = PIC_GATE_TEXTURE_RECORD_SIZE * i;
    MontyMoleMatrix* e = (MontyMoleMatrix*)&s_picture_texture_records[off];
    unsigned char* fl = &s_picture_texture_loaded[off];
    if (s_picture_texture_loaded[off] == 0) {
        BMDTexture* a;
        BMDMaterial* b;
        BMDPalette* c;
        SharedFileRef* sfp = s_picture_model_files[i];
        BMDFile* o = (BMDFile*)sfp->load_bmd_rebased();
        a = o->textures;
        b = o->materials;
        c = o->palettes;
        int sz;
        e->texAddr = dExtSimpleModel_c::load_compressed_texture_to_vram(a->data, a->size, a->data + a->size);
        sz = c->size;
        if (sz <= PIC_GATE_SMALL_PALETTE_SIZE)
            e->pltAddr = vram_alloc_palette(c->data, sz);
        else
            e->pltAddr = vram_alloc_palette_from_end(c->data, sz);
        e->dif_amb = b->diffuse_ambient;
        e->spe_emi = b->specular_emission;
        e->param = a->flags;
        *fl = 1;
        sfp->release();
    }
    return (u8*)e;
}

void daPicGate_c::hit_test()
{
    FxVec3 a;
    FxVec3 b;
    FxVec3 end_b;
    FxVec3 oa;
    daPly_c* player;
    int x, y;
    int lim;
    u32 raw;
    u8 nib;

    player = closest_player();
    if (player == 0)
        return;

    vec3_asr(&a, &player->m_prev_pos, PIC_GATE_POS_SHIFT);
    vec3_asr(&b, &player->m_pos, PIC_GATE_POS_SHIFT);
    g_scratch_mtx = m_inv_mtx;
    MTX_MultVec43(&a, &g_scratch_mtx, &oa);
    MTX_MultVec43(&b, &g_scratch_mtx, &end_b);

    if ((oa.z > 0 && end_b.z <= 0) || (oa.z < 0 && end_b.z >= 0)) {
        x = end_b.x << 3;
        y = end_b.y << 3;
        end_b.x = x;
        end_b.y = y;
        if (x < 0)
            return;
        raw = create_param;
        nib = raw & PIC_GATE_PARAM_WIDTH_MASK;
        lim = (nib + 1) * FX32_CONST(100);
        if (x > lim)
            return;
        if (y < 0)
            return;
        nib = (raw >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK;
        lim = (nib + 1) * FX32_CONST(100);
        if (y > lim)
            return;
        begin_wave(x, y, 1);
        return;
    }

    if (oa.z <= FX32_CONST(10))
        return;
    if (end_b.z > FX32_CONST(10))
        return;
    if (m_wave_timer != 0)
        return;
    x = end_b.x << 3;
    y = end_b.y << 3;
    end_b.x = x;
    end_b.y = y;
    if (x < -FX32_CONST(70))
        return;
    raw = create_param;
    nib = raw & PIC_GATE_PARAM_WIDTH_MASK;
    lim = (nib + 1) * FX32_CONST(100) + FX32_CONST(70);
    if (x > lim)
        return;
    if (y < -FX32_CONST(200))
        return;
    nib = (raw >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK;
    lim = (nib + 1) * FX32_CONST(100) + FX32_CONST(200);
    if (y > lim)
        return;
    begin_wave(x, y, 0);
    play_bank3_sound_at_position(NCS_SE_PICT_TREMBLE, &m_cam_space_pos);
}

void daPicGate_c::build_normals()
{
    VecFx32 ej;
    VecFx32 ei;
    VecFx32 n;
    PaintingVertex* p;
    int i;
    int j;

    p = m_cells;

    for (i = 0; i < m_rows; i++) {
        for (j = 0; j < m_cols; j++) {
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
                VEC_Subtract(&p->pos, &p[1].pos, &ej);
            else if (j == m_cols - 1)
                VEC_Subtract(&p[-1].pos, &p->pos, &ej);
            else
                VEC_Subtract(&p[-1].pos, &p[1].pos, &ej);

            if (i == 0)
                VEC_Subtract(&p->pos, &(p + m_rows)->pos, &ei);
            else if (i == m_rows - 1)
                VEC_Subtract(&(p - m_rows)->pos, &p->pos, &ei);
            else
                VEC_Subtract(&(p - m_rows)->pos, &(p + m_rows)->pos, &ei);

            VEC_CrossProduct(&ej, &ei, &n);
            n.z >>= 1;
            VEC_Normalize(&n, &n);
            p->normal = (n.x >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK)
                    | ((n.y >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK) << 10)
                    | ((n.z >> 3 & PIC_GATE_NORMAL_COMPONENT_MASK) << 20);
            p += 1;
        }
    }
}

void daPicGate_c::flatten_frame()
{
    for (int i = 0; i < m_num_cells; i++) {
        PaintingVertex* e = m_cells + i;
        if (e->pos.x == 0
            || e->pos.x == ((unsigned char)(create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * FX32_CONST(100)
            || e->pos.y == 0
            || e->pos.y
                    == ((unsigned char)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT)
                                        & PIC_GATE_PARAM_HEIGHT_MASK)
                        + 1) * PIC_GATE_CELL_SIZE) {
            e->pos.z = 0;
            m_cells[i].normal = PIC_GATE_NORMAL_FLAT_PACKED;
        }
    }
}

s32 daPicGate_c::ripple_height(s32 dist)
{
    unsigned short wave_timer = m_wave_timer;
    const RippleParams* wave;
    int phase, amplitude, sum;
    fx32 falloff;
    fx16 wave_sin;

    if (wave_timer == 0)
        return 0;

    if (((unsigned char)((create_param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK)) == 0) {
        wave = m_wave_params;
        {
            int a = PIC_GATE_PHASE_CYCLE / wave->phase_step;
            int b = wave->wavelength / a;
            if (dist > b * (wave->duration - wave_timer))
                return 0;
        }
    }

    phase = advance_wave(dist);
    amplitude = wave_amplitude(m_wave_params->duration - m_wave_timer);

    falloff = FX_Div(amplitude, m_wave_params->radius);
    sum = amplitude + FX_MUL(-falloff, dist);
    if (sum < 0)
        sum = 0;

    wave_sin = FX_SinIdx((unsigned short)phase >> 4);
    return FX_MUL(wave_sin, sum);
}

s32 daPicGate_c::wave_amplitude(s32 frame)
{
    const RippleParams* p = m_wave_params;
    int amplitude = p->amplitude;
    int duration = p->duration;
    int step = amplitude / duration;
    return amplitude - step * frame;
}

s32 daPicGate_c::advance_wave(s32 dist)
{
    fx32 speed = FX_Div(PIC_GATE_PHASE_CYCLE, m_wave_params->wavelength);
    int result = FX_MUL(dist, speed);
    s16 cur = m_wave_phase;
    return (s16)(result - cur);
}

void daPicGate_c::update_cell_distances()
{
    int i;

    for (i = 0; i < m_num_cells; i++) {
        PaintingVertex* e = &m_cells[i];
        VecFx32 flat = e->pos;
        flat.z = 0;
        e->dist = vec3_dist(&m_wave_origin, &flat);
    }
}

void daPicGate_c::begin_wave(s32 x, s32 y, s32 front)
{
    u32 param;
    int wave_row;
    unsigned char kind;
    m_wave_origin.x = x;
    m_wave_origin.y = y;
    m_wave_origin.z = 0;
    update_cell_distances();
    param = create_param;
    wave_row = 0;
    if ((unsigned char)((param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK)
        == PIC_GATE_STATE_CONTINUOUS_RIPPLE) {
        kind = ((param >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK);
        if (kind == PIC_GATE_KIND_OWN_WAVE)
            wave_row = PIC_GATE_WAVE_ROW_KIND_A;
        else if (kind == PIC_GATE_KIND_TRANSLUCENT)
            wave_row = PIC_GATE_WAVE_ROW_KIND_B;
    } else {
        switch ((unsigned char)(param & PIC_GATE_PARAM_WIDTH_MASK) + 1) {
            case 3:
                wave_row = 0;
                break;
            case 4:
                wave_row = 1;
                break;
            case 5:
                wave_row = 2;
                break;
            case 6:
                wave_row = 3;
                break;
            case 7:
                wave_row = 4;
                break;
            case 16:
                wave_row = 5;
                break;
        }
        if (front != 0)
            wave_row += PIC_GATE_NUM_FRONT_WAVE_ROWS;
    }
    m_wave_params = &s_wave_params_by_shape[wave_row];
    m_wave_timer = m_wave_params->duration;
}

void daPicGate_c::place_corners_mirrored()
{
    m_corners[0].pos.x = 0;
    m_corners[0].pos.y = 0;
    m_corners[0].pos.z = 0;
    m_corners[0].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[0].tex_coord = GX_ST(PIC_GATE_TEXCOORD_EDGE, PIC_GATE_TEXCOORD_EDGE);
    m_corners[1].pos.x
            = (u8)(create_param & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    m_corners[1].pos.y = 0;
    m_corners[1].pos.z = 0;
    m_corners[1].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[1].tex_coord = GX_ST(0, PIC_GATE_TEXCOORD_EDGE);
    m_corners[2].pos.x
            = (u8)(create_param & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    m_corners[2].pos.y = (u8)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                    * PIC_GATE_CELL_SIZE
            + PIC_GATE_CELL_SIZE;
    m_corners[2].pos.z = 0;
    m_corners[2].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[2].tex_coord = GX_ST(0, 0);
    m_corners[3].pos.x = 0;
    m_corners[3].pos.y = (u8)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                    * PIC_GATE_CELL_SIZE
            + PIC_GATE_CELL_SIZE;
    m_corners[3].pos.z = 0;
    m_corners[3].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[3].tex_coord = GX_ST(PIC_GATE_TEXCOORD_EDGE, 0);
}

void daPicGate_c::draw_flat()
{
    Mat4x3 model_view;
    int i;
    PaintingVertex* p;

    G3_PushMtx();
    MTX_Concat43(&m_mtx, &g_view_mtx, &model_view);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&model_view);
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    load_material();

    G3_Scale(FX32_CONST(32), FX32_CONST(32), FX32_CONST(32));
    G3_Begin(GX_BEGIN_QUADS);

    for (i = 0, p = m_corners; i < PIC_GATE_NUM_CORNERS; i++, p++) {
        REG_TEXCOORD = p->tex_coord;
        REG_NORMAL = p->normal;
        G3_Vtx(p->pos.x >> 8, p->pos.y >> 8, p->pos.z >> 8);
    }

    G3_End();
    G3_PopMtx(1);
}

void daPicGate_c::update_flat()
{ }

void daPicGate_c::place_corners()
{
    m_corners[0].pos.x = 0;
    m_corners[0].pos.y = 0;
    m_corners[0].pos.z = 0;
    m_corners[0].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[0].tex_coord = GX_ST(0, PIC_GATE_TEXCOORD_EDGE);
    m_corners[1].pos.x
            = (u8)(create_param & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    m_corners[1].pos.y = 0;
    m_corners[1].pos.z = 0;
    m_corners[1].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[1].tex_coord = GX_ST(PIC_GATE_TEXCOORD_EDGE, PIC_GATE_TEXCOORD_EDGE);
    m_corners[2].pos.x
            = (u8)(create_param & PIC_GATE_PARAM_WIDTH_MASK) * PIC_GATE_CELL_SIZE + PIC_GATE_CELL_SIZE;
    m_corners[2].pos.y = (u8)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                    * PIC_GATE_CELL_SIZE
            + PIC_GATE_CELL_SIZE;
    m_corners[2].pos.z = 0;
    m_corners[2].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[2].tex_coord = GX_ST(PIC_GATE_TEXCOORD_EDGE, 0);
    m_corners[3].pos.x = 0;
    m_corners[3].pos.y = (u8)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                    * PIC_GATE_CELL_SIZE
            + PIC_GATE_CELL_SIZE;
    m_corners[3].pos.z = 0;
    m_corners[3].normal = GX_VECFX10(0, 0, PIC_GATE_NORMAL_FACING);
    m_corners[3].tex_coord = GX_ST(0, 0);
}

extern "C" void G3_MultMtx43(void* m);
extern int s_gate_tex_coord_matrix[];

void daPicGate_c::draw_ripple_env_mapped()
{
    Mat4x3 model_view;
    int i, j;

    MTX_Concat43(&m_mtx, &g_view_mtx, &model_view);
    G3_PushMtx();
    G3_LoadTexMtxEnv(s_gate_tex_coord_matrix);
    G3_MultMtx43(&model_view);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&model_view);
    G3_TexCoord(FX32_CONST(64), FX32_CONST(64));
    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    {
        struct MontyMoleMatrix* m2 = (struct MontyMoleMatrix*)m_tex_record;
        REG_DIF_AMB = m2->dif_amb | PIC_GATE_AMBIENT_WHITE;
    }
    REG_SPE_EMI = ((struct MontyMoleMatrix*)m_tex_record)->spe_emi;
    {
        MontyMoleMatrix* m2 = (MontyMoleMatrix*)m_tex_record;
        G3_TexImageParam(
                (GXTexFmt)PIC_GATE_TEX_FORMAT(m2->param),
                GX_TEXGEN_NORMAL,
                (GXTexSizeS)PIC_GATE_TEX_SIZE_S(m2->param),
                (GXTexSizeT)PIC_GATE_TEX_SIZE_T(m2->param),
                GX_TEXREPEAT_NONE,
                GX_TEXFLIP_NONE,
                (GXTexPlttColor0)((m2->param >> 29) & 1),
                m2->texAddr
        );
    }
    {
        struct MontyMoleMatrix* m3 = (struct MontyMoleMatrix*)m_tex_record;
        G3_TexPlttBase(m3->pltAddr, (GXTexFmt)PIC_GATE_TEX_FORMAT(m3->param));
    }
    REG_POLYGON_ATTR = PIC_GATE_POLYGON_ATTR_RIPPLE
            | ((((u8)((create_param >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK))
                == PIC_GATE_KIND_TRANSLUCENT)
                       ? PIC_GATE_ALPHA_TRANSLUCENT
                       : PIC_GATE_ALPHA_OPAQUE
              ) << 16;
    G3_Scale(FX32_CONST(16), FX32_CONST(16), FX32_CONST(16));

    for (i = 0; i < m_cols - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (j = 0; j < m_rows; j++) {
            PaintingVertex* vert_1 = &m_cells[i + j * m_rows];
            PaintingVertex* vert_2 = &m_cells[(i + 1) + j * m_rows];

            REG_NORMAL = vert_1->normal;
            G3_Vtx(vert_1->pos.x >> 7, vert_1->pos.y >> 7, vert_1->pos.z >> 7);
            REG_NORMAL = vert_2->normal;
            G3_Vtx(vert_2->pos.x >> 7, vert_2->pos.y >> 7, vert_2->pos.z >> 7);
        }
        G3_End();
    }
    G3_PopMtx(1);
}
