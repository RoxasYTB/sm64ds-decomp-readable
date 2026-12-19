#ifndef OV007_MESH_H
#define OV007_MESH_H

#include "base_types.h"
#include "game/game_common.h"
#include "menu/doodle/spring.h"
#include "menu/core/menu_state.h"

#define NORMALS_PER_CELL 2

typedef struct MenuMeshParams {
    int point_mass;

    int stiffness;
    int damping;

    int push_min;
    int push_max;
    int rest_z;
} MenuMeshParams;

typedef char Ov007MeshParamsSizeMustBe0x18[sizeof(MenuMeshParams) == 0x18 ? 1 : -1];

struct MenuCamera;

#define NORMALS_PER_CELL 2

typedef struct MenuMesh {
    VecFx32* verts;
    MenuGrid* grid;

    MenuLink** cell_links;
    MenuMeshParams params;
    s16 cell_width;
    s16 cell_height;
    Vector316* face_normals;
    Vector316* vertex_normals;
    int* tex_offset_s;
    int* tex_offset_t;
#ifdef __cplusplus
    int pick_vertex(struct MenuCamera* camera, int x, int y, int max_dist);
#endif
} MenuMesh;

typedef char Ov007MeshSizeMustBe0x38[sizeof(MenuMesh) == 0x38 ? 1 : -1];

struct MenuTexture;

#define NORMALS_PER_CELL 2

typedef struct MenuMeshMaterial {
    struct MenuTexture* texture;
    s32 tex_s;
    s32 tex_t;
    s32 warp_s;
    s32 warp_t;
    s32 tiles_s;
    s32 tiles_t;
    s32 tex_repeat;
    s32 tex_color0;
    s32 alpha;
    u16 diffuse;
    u16 ambient;
    s32 polygon_mode;
    s32 polygon_id;
} MenuMeshMaterial;

typedef char Ov007MeshMaterialSizeMustBe0x34[sizeof(MenuMeshMaterial) == 0x34 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct MenuMeshWaveParams {
    int speed;
    int spread;
    int amplitude;
    u16 min_idle;
    u16 keep_chance;
    u16 idle_chance;
} MenuMeshWaveParams;

typedef char Ov007MeshWaveParamsSizeMustBe0x14[sizeof(MenuMeshWaveParams) == 0x14 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct MenuMeshWave {
    int frame;
    int delay;
    MenuMenuState* waves[4];
    MenuMeshWaveParams* params;
#ifdef __cplusplus
    static MenuMeshWave* create(MenuMeshWaveParams* params);
    void destroy();
    void StepProc(MenuMesh* mesh, int i);
    void refresh_frame(MenuMesh* mesh);
#endif
} MenuMeshWave;

typedef char Ov007MeshWaveSizeMustBe0x1c[sizeof(MenuMeshWave) == 0x1c ? 1 : -1];

#endif
