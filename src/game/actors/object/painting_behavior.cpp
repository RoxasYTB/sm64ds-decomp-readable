enum DaPicGateCAssetId {
    ASSET_FOR_BH_BMD = 0x04ab,
    ASSET_FOR_BK_BMD = 0x04ac,
    ASSET_FOR_CT_BMD = 0x04ad,
    ASSET_FOR_CV_EX5_BMD = 0x04ae,
    ASSET_FOR_DL_BMD = 0x04af,
    ASSET_FOR_EX_LUIGI_BMD = 0x04b0,
    ASSET_FOR_EX_MARIO_BMD = 0x04b1,
    ASSET_FOR_EX_WARIO_BMD = 0x04b2,
    ASSET_FOR_FL_BMD = 0x04b3,
    ASSET_FOR_HM_BMD = 0x04b4,
    ASSET_FOR_HS_BMD = 0x04b5,
    ASSET_FOR_KI_BMD = 0x04b6,
    ASSET_FOR_SL_BMD = 0x04b7,
    ASSET_FOR_SM_BMD = 0x04b8,
    ASSET_FOR_TD_TT_BMD = 0x04b9,
    ASSET_FOR_VS_CROSS_BMD = 0x04ba,
    ASSET_FOR_VS_ISLAND_BMD = 0x04bb,
    ASSET_FOR_WC_BMD = 0x04bc,
    ASSET_FOR_WL_BMD = 0x04bd
};

#pragma defer_codegen off

#include "game/actors/object/painting.h"
#include "engine/file/shared_file_ref.h"
#include "game/game_common.h"
#include "engine/math/approach.h"
#include "engine/math/matrix_stack.h"
#include "engine/save/save_section.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "engine/math/calc.h"

enum {
    CELL = 0x64000,
    SLIDE = 0x802000,
    SLIDE_STEP = 0x13e72,
    OPENED = 0x40000,
    FLAT_NORMAL = GX_VECFX10(0, 0, 0xfff),
    TEX_SPAN = 0x80000,
    RANGE_PAD = 0xc8000,
    FAR = 0x1964000,
    PIC_SLIDE = 7,
    PIC_UNCLIPPED = 4,
    GATE_LEVEL = 0x12,
    GATE_STAR = 1,
    CLIP_ENABLE = 3
};

extern "C" {
extern Mat4x3 g_view_mtx;
extern const u8 s_grid_rows[8] = { 13, 14, 16, 20, 20, 25, 30, 0 };
extern void G3_LoadMtx43(void* mtx);
extern const daPicGate_c::RippleParams s_default_wave = { 0x3a000, 0x1111, 0x16c000, 0x384000, 0x64 };
}
extern int is_star_collected_in_level(signed char level_id, int star_id);

#define load_mtx43 G3_LoadMtx43

extern daPicGate_c::MachineState s_states[];

void daPicGate_c::update_continuous_ripple()
{
    if ((u8)((this->create_param >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK) == PIC_SLIDE
        && !(g_save_block.file.event_flags & OPENED) && is_star_collected_in_level(GATE_LEVEL, GATE_STAR)) {
        if (approach_linear(this->m_pos.x, this->m_closed_pos_x + SLIDE, SLIDE_STEP))
            g_save_block.file.event_flags |= OPENED;
        this->build_gate_matrix();
    }
    this->hit_test();
    int i;
    for (i = 0; i < this->m_num_cells; i++) {
        daPicGate_c::PaintingVertex* v = &this->m_cells[i];
        v->pos.z = this->ripple_height(v->dist);
    }
    this->build_normals();
    this->flatten_frame();
    this->m_wave_phase = this->m_wave_phase + this->m_wave_params->phase_step;
}

void daPicGate_c::init_continuous_ripple()
{
    int x = 0;
    int y = 0;
    int row;
    int col;
    for (row = 0; row < this->m_rows; row++) {
        for (col = 0; col < this->m_cols; col++) {
            daPicGate_c::PaintingVertex* v = &this->m_cells[row * this->m_rows + col];
            v->pos.x = x;
            v->pos.y = y;
            v->pos.z = 0;
            v->normal = FLAT_NORMAL;
            if (col == this->m_cols - 2)
                x = ((u8)(this->create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * CELL;
            else
                x += ((u8)(this->create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * CELL / (this->m_cols - 1);
        }
        x = 0;
        if (row == this->m_rows - 2)
            y = ((u8)((this->create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) + 1)
                    * CELL;
        else
            y += ((u8)((this->create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) + 1)
                    * CELL / (this->m_rows - 1);
    }
    this->place_corners();
    {
        int width = ((u8)(this->create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * CELL;
        int height
                = ((u8)((this->create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) + 1)
                * CELL;
        this->begin_wave(width / 2, height / 2, 0);
    }
}

void daPicGate_c::draw_ripple_image()
{
    Mat4x3 model_view;
    int i, j;

    if (this->m_wave_timer == 0) {
        this->draw_flat();
        return;
    }

    G3_PushMtx();
    MTX_Concat43(&this->m_mtx, &g_view_mtx, &model_view);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    load_mtx43(&model_view);
    G3_MtxMode(GX_MTXMODE_POSITION);
    load_mtx43(&model_view);

    G3_LightVector(GX_LIGHTID_3, 0, 0, -FX16_CONST(1.0));
    G3_LightColor(GX_LIGHTID_3, GX_RGB(31, 31, 31));
    this->load_material();

    G3_Scale(FX32_CONST(32), FX32_CONST(32), FX32_CONST(32));

    for (i = 0; i < this->m_cols - 1; i++) {
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (j = 0; j < this->m_rows; j++) {
            daPicGate_c::PaintingVertex* v1 = &this->m_cells[i + j * this->m_rows];
            daPicGate_c::PaintingVertex* v2 = &this->m_cells[(i + 1) + j * this->m_rows];

            REG_TEXCOORD = v1->tex_coord;
            REG_NORMAL = v1->normal;
            G3_Vtx(v1->pos.x >> 8, v1->pos.y >> 8, v1->pos.z >> 8);
            REG_TEXCOORD = v2->tex_coord;
            REG_NORMAL = v2->normal;
            G3_Vtx(v2->pos.x >> 8, v2->pos.y >> 8, v2->pos.z >> 8);
        }
        G3_End();
    }
    G3_PopMtx(1);
}

void daPicGate_c::update_proximity_ripple()
{
    int i;
    daPicGate_c::PaintingVertex* v;

    this->hit_test();
    if (dec_if_above0_short(&this->m_wave_timer) == 0)
        return;

    for (i = 0; i < this->m_num_cells; i++) {
        v = &this->m_cells[i];
        v->pos.z = this->ripple_height(v->dist);
    }

    this->build_normals();
    this->flatten_frame();

    this->m_wave_phase = this->m_wave_phase + this->m_wave_params->phase_step;
}

void daPicGate_c::init_proximity_ripple()
{
    int x = 0;
    int y = 0;
    int row;
    int col;
    for (row = 0; row < this->m_rows; row++) {
        for (col = 0; col < this->m_cols; col++) {
            daPicGate_c::PaintingVertex* v = &this->m_cells[row * this->m_rows + col];
            v->pos.x = x;
            v->pos.y = y;
            v->pos.z = 0;
            v->normal = FLAT_NORMAL;
            int du = TEX_SPAN / (this->m_cols - 1);
            int dv = TEX_SPAN / (this->m_rows - 1);
            int s = du * col;
            int t = TEX_SPAN - dv * row;
            v->tex_coord = GX_ST(s, t);
            if (col == this->m_cols - 2)
                x = (u8)(this->create_param & PIC_GATE_PARAM_WIDTH_MASK) * CELL + CELL;
            else
                x += ((u8)(this->create_param & PIC_GATE_PARAM_WIDTH_MASK) * CELL + CELL)
                        / (this->m_cols - 1);
        }
        x = 0;
        if (row == this->m_rows - 2)
            y = (u8)((this->create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK) * CELL
                    + CELL;
        else
            y += ((u8)((this->create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                          * CELL
                  + CELL)
                    / (this->m_rows - 1);
    }
    this->place_corners();
}

s32 daPicGate_c::cleanup_resources()
{
    ::operator delete[](m_cells);
    return 1;
}

void daPicGate_c::on_pending_destroy()
{ }

s32 daPicGate_c::render()
{
    (this->*m_state->m_render_slot)();
    return 1;
}

s32 daPicGate_c::behavior()
{
    (this->*m_state->m_behavior_slot)();
    return 1;
}

s32 daPicGate_c::init_resources()
{
    unsigned int state
            = (unsigned char)((create_param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK);

    if (state >= PIC_GATE_STATE_FIRST_FLAT) {
        m_rows = PIC_GATE_FLAT_GRID_DIM;
        m_cols = m_rows;
        m_num_cells = (u16)(m_cols * m_rows);
    } else {
        unsigned int size = (unsigned char)(create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1;
        switch (size) {
            case 0:
            case 1:
            case 2:
                break;
            case 3:
                m_rows = s_grid_rows[0];
                m_cols = m_rows;
                break;
            case 4:
                m_rows = s_grid_rows[1];
                m_cols = m_rows;
                break;
            case 5:
                m_rows = s_grid_rows[2];
                m_cols = m_rows;
                break;
            case 6:
                m_rows = s_grid_rows[3];
                m_cols = m_rows;
                break;
            case 7:
                m_rows = s_grid_rows[4];
                m_cols = m_rows;
                break;
            case 8:
                m_rows = s_grid_rows[5];
                m_cols = m_rows;
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
                break;
            case 16:
                m_rows = s_grid_rows[6];
                m_cols = m_rows;
                break;
        }
        m_num_cells = (u16)(m_cols * m_rows);
    }

    m_cells = (PaintingVertex*)::operator new[]((unsigned)m_num_cells * sizeof(PaintingVertex));
    m_tex_record = (s32)this->load_texture((unsigned char)((create_param >> PIC_GATE_PARAM_KIND_SHIFT)
                                                           & PIC_GATE_PARAM_KIND_MASK));
    m_wave_params = &s_default_wave;
    m_state = &s_states[(unsigned char)((create_param >> PIC_GATE_PARAM_STATE_SHIFT)
                                        & PIC_GATE_PARAM_STATE_MASK)];
    (this->*m_state->m_init_slot)();

    {
        int width = ((unsigned char)(create_param & PIC_GATE_PARAM_WIDTH_MASK) + 1) * CELL;
        int height
                = ((unsigned char)((create_param >> PIC_GATE_PARAM_HEIGHT_SHIFT) & PIC_GATE_PARAM_HEIGHT_MASK)
                   + 1)
                * CELL;
        set_ranges(height / 2, width / 2 + RANGE_PAD, FAR, FAR);
    }
    if ((unsigned char)((create_param >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK)
        == PIC_UNCLIPPED) {
        if ((unsigned char)((create_param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK) == 1)
            m_flags &= ~CLIP_ENABLE;
    }
    if ((unsigned char)((create_param >> PIC_GATE_PARAM_KIND_SHIFT) & PIC_GATE_PARAM_KIND_MASK)
        == PIC_SLIDE) {
        if ((unsigned char)((create_param >> PIC_GATE_PARAM_STATE_SHIFT) & PIC_GATE_PARAM_STATE_MASK) == 1) {
            m_closed_pos_x = m_pos.x;
            if (g_save_block.file.event_flags & OPENED)
                m_pos.x += SLIDE;
        }
    }
    this->build_gate_matrix();
    return 1;
}

daPicGate_c* da_pic_gate_c_class_init()
{
    return new daPicGate_c;
}

ModelFileRefB g_for_bh_model_file(ASSET_FOR_BH_BMD);
ModelFileRefB g_for_bk_model_file(ASSET_FOR_BK_BMD);
ModelFileRefB g_for_ki_model_file(ASSET_FOR_KI_BMD);
ModelFileRefB g_for_sm_model_file(ASSET_FOR_SM_BMD);
ModelFileRefB g_for_cv_ex5_model_file(ASSET_FOR_CV_EX5_BMD);
ModelFileRefB g_for_fl_model_file(ASSET_FOR_FL_BMD);
ModelFileRefB g_for_dl_model_file(ASSET_FOR_DL_BMD);
ModelFileRefB g_for_wl_model_file(ASSET_FOR_WL_BMD);
ModelFileRefB g_for_sl_model_file(ASSET_FOR_SL_BMD);
ModelFileRefB g_for_wc_model_file(ASSET_FOR_WC_BMD);
ModelFileRefB g_for_hm_model_file(ASSET_FOR_HM_BMD);
ModelFileRefB g_for_hs_model_file(ASSET_FOR_HS_BMD);
ModelFileRefB g_for_td_tt_model_file(ASSET_FOR_TD_TT_BMD);
ModelFileRefB g_for_ct_model_file(ASSET_FOR_CT_BMD);
ModelFileRefB g_for_ex_mario_model_file(ASSET_FOR_EX_MARIO_BMD);
ModelFileRefB g_for_ex_luigi_model_file(ASSET_FOR_EX_LUIGI_BMD);
ModelFileRefB g_for_ex_wario_model_file(ASSET_FOR_EX_WARIO_BMD);
ModelFileRefB g_for_vs_cross_model_file(ASSET_FOR_VS_CROSS_BMD);
ModelFileRefB g_for_vs_island_model_file(ASSET_FOR_VS_ISLAND_BMD);

extern SharedFileRef* const s_picture_model_files[19] = {
    &g_for_bh_model_file,        &g_for_bk_model_file,       &g_for_ki_model_file,
    &g_for_sm_model_file,        &g_for_cv_ex5_model_file,   &g_for_fl_model_file,
    &g_for_dl_model_file,        &g_for_wl_model_file,       &g_for_sl_model_file,
    &g_for_wc_model_file,        &g_for_hm_model_file,       &g_for_hs_model_file,
    &g_for_td_tt_model_file,     &g_for_ct_model_file,       &g_for_ex_mario_model_file,
    &g_for_ex_luigi_model_file,  &g_for_ex_wario_model_file, &g_for_vs_cross_model_file,
    &g_for_vs_island_model_file,
};

extern const int s_gate_tex_coord_matrix[16] = {
    0x00040000, 0, 0, 0, 0, 0xfffc0000, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0, 0x1000,
};

extern const daPicGate_c::RippleParams s_wave_params_by_shape[7] = {
    { 0x3a000, 0x3333, 0x16c000, 0x1f4000, 60 },  { 0x3a000, 0x3333, 0x16c000, 0x384000, 60 },
    { 0x3a000, 0x3333, 0x16c000, 0x384000, 60 },  { 0x3a000, 0x3333, 0x16c000, 0x384000, 60 },
    { 0x3a000, 0x3333, 0x16c000, 0x384000, 60 },  { 0x3a000, 0x3333, 0x16c000, 0x5dc000, 60 },
    { 0x3a000, 0x1111, 0x16c000, 0x1f4000, 100 },
};

extern const daPicGate_c::RippleParams s_wave_params_by_shape_rest[6] = {
    { 0x3a000, 0x1111, 0x16c000, 0x384000, 100 }, { 0x3a000, 0x1111, 0x16c000, 0x384000, 100 },
    { 0x3a000, 0x1111, 0x16c000, 0x384000, 100 }, { 0x3a000, 0x1111, 0x16c000, 0x5dc000, 100 },
    { 0x10000, 0xe38, 0x12c000, 0x384000, 100 },  { 0x20000, 0xd79, 0x12c000, 0x384000, 100 },
};

unsigned char s_picture_texture_records[0x14];
unsigned char s_picture_texture_loaded[0x1bc];
u32 s_pic_gate_bss_tail[2];

daPicGate_c::MachineState s_states[4] = {
    { &daPicGate_c::init_proximity_ripple,
      &daPicGate_c::update_proximity_ripple,
      &daPicGate_c::draw_ripple_image },
    { &daPicGate_c::init_continuous_ripple,
      &daPicGate_c::update_continuous_ripple,
      &daPicGate_c::draw_ripple_env_mapped },
    { &daPicGate_c::place_corners, &daPicGate_c::update_flat, &daPicGate_c::draw_flat },
    { &daPicGate_c::place_corners_mirrored, &daPicGate_c::update_flat, &daPicGate_c::draw_flat },
};
