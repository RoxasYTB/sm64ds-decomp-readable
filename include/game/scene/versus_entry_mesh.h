#ifndef OV075_ENTRY_MESH_H
#define OV075_ENTRY_MESH_H

#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_types.h"

struct BMDFile;

typedef struct VsEntryMeshVertex {
    VecFx32 pos;
    s32 dist;

    u32 normal;
    u32 tex_coord;
} VsEntryMeshVertex;

typedef struct VsEntryMeshMaterial {
    u32 texAddr;
    u32 pltAddr;
    u32 dif_amb;
    u32 spe_emi;
    u32 param;
} VsEntryMeshMaterial;

struct VsEntryMesh;
typedef void (VsEntryMesh::*entry_mesh_handler)();

struct VsEntryMesh {
    VecFx32 m_pos;
    s16 m_angle_x;
    s16 m_angle_y;
    s16 m_angle_z;
    u8 pad_12[2];

    Mat4x3 m_mtx;

    Mat4x3 m_inv_mtx;

    VecFx32 m_ripple_center;
    VsEntryMeshVertex* m_vertices;

    entry_mesh_handler* m_state;
    VsEntryMeshMaterial m_material;
    u8 pad_9c[4];

    s16 m_ripple_phase;

    u16 m_ripple_timer;
    u16 m_num_vertices;

    u8 m_grid_dim[2];

    void send_material();
    void calc_matrix();
    int load_texture(BMDFile*);
    void touch_at(FxVec3*);
    void calc_normals();
    void pin_border();
    int ripple_height(int);
    int ripple_amplitude(int);
    short ripple_phase(int);
    void calc_distances();
    void start_ripple(int, int);
    void draw_grid();
    void update_ripple();
    void init_grid();
    int destroy();
    int render();
    int behavior();
    int init(const FxVec3*, int);
};

typedef char EntryMeshVertexSizeMustBe0x18[sizeof(VsEntryMeshVertex) == 0x18 ? 1 : -1];
typedef char EntryMeshMaterialSizeMustBe0x14[sizeof(VsEntryMeshMaterial) == 0x14 ? 1 : -1];
typedef char EntryMeshSizeMustBe0xa8[sizeof(VsEntryMesh) == 0xa8 ? 1 : -1];
typedef char EntryMeshMMtxMustBeAt0x14[(int)&((VsEntryMesh*)0)->m_mtx == 0x14 ? 1 : -1];
typedef char EntryMeshMVerticesMustBeAt0x80[(int)&((VsEntryMesh*)0)->m_vertices == 0x80 ? 1 : -1];
typedef char EntryMeshMRippleTimerMustBeAt0xa2[(int)&((VsEntryMesh*)0)->m_ripple_timer == 0xa2 ? 1 : -1];

#endif
