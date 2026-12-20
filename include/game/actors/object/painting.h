#ifndef DAPICGATE_C_H
#define DAPICGATE_C_H

#include "base_types.h"
#include "game/game_common.h"
#include "game/actor/game_actor.h"
#include "nitro/fx/fx_types.h"

struct daPicGate_c : dActor_c {
    struct PaintingVertex {
        VecFx32 pos;
        s32 dist;
        u32 normal;

        u32 tex_coord;
    };

    struct RippleParams {
        s32 amplitude;
        s32 phase_step;
        s32 wavelength;
        s32 radius;
        s32 duration;
    };

    typedef void (daPicGate_c::*state_func)();
    struct MachineState {
        state_func m_init_slot;
        state_func m_behavior_slot;
        state_func m_render_slot;
    };

    Mat4x3 m_mtx;
    Mat4x3 m_inv_mtx;
    FxVec3 m_wave_origin;
    PaintingVertex m_corners[4];
    PaintingVertex* m_cells;
    MachineState* m_state;
    s32 m_tex_record;
    const RippleParams* m_wave_params;
    s32 m_closed_pos_x;
    s16 m_wave_phase;
    u16 m_wave_timer;
    u16 m_num_cells;
    u8 m_cols;
    u8 m_rows;

    virtual ~daPicGate_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void load_material();
    void build_gate_matrix();
    u8* load_texture(s32 picture);
    void hit_test();
    void build_normals();
    void flatten_frame();
    s32 ripple_height(s32 dist);
    s32 wave_amplitude(s32 frame);
    s32 advance_wave(s32 dist);
    void update_cell_distances();
    void begin_wave(s32 x, s32 y, s32 front);
    void place_corners_mirrored();
    void draw_flat();
    void update_flat();
    void place_corners();
    void draw_ripple_env_mapped();

    void update_continuous_ripple();
    void init_continuous_ripple();
    void draw_ripple_image();
    void update_proximity_ripple();
    void init_proximity_ripple();
};

typedef char DaPicGateVertexSizeMustBe0x18[sizeof(daPicGate_c::PaintingVertex) == 0x18 ? 1 : -1];
typedef char DaPicGateCSizeMustBe0x1bc[sizeof(daPicGate_c) == 0x1bc ? 1 : -1];

#define PIC_GATE_CELL_SIZE FX32_CONST(100)
#define PIC_GATE_PARAM_WIDTH_MASK 15
#define PIC_GATE_PARAM_HEIGHT_SHIFT 4
#define PIC_GATE_PARAM_HEIGHT_MASK 15
#define PIC_GATE_TEXCOORD_EDGE 0x80000
#define PIC_GATE_NORMAL_FACING -0x1000
#define PIC_GATE_AMBIENT_WHITE (GX_RGB(31, 31, 31) << 16)
#define PIC_GATE_TEX_FORMAT(param) (((param) >> 26) & 7)
#define PIC_GATE_TEX_SIZE_S(param) (((param) >> 20) & 7)
#define PIC_GATE_TEX_SIZE_T(param) (((param) >> 23) & 7)
#define PIC_GATE_PARAM_KIND_SHIFT 8
#define PIC_GATE_PARAM_KIND_MASK 0x1f
#define PIC_GATE_PARAM_STATE_SHIFT 13
#define PIC_GATE_PARAM_STATE_MASK 3
#define PIC_GATE_STATE_CONTINUOUS_RIPPLE 1
#define PIC_GATE_STATE_FIRST_FLAT 2
#define PIC_GATE_FLAT_GRID_DIM 2

#endif
