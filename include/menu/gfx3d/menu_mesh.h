#ifndef OV007_MESH_H
#define OV007_MESH_H

#include "base_types.h"
#include "game/game_common.h"
#include "menu/doodle/spring.h"
#include "menu/core/menu_state.h"

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshParams {
    int point_mass;

    int stiffness;
    int damping;

    int push_min;
    int push_max;
    int rest_z;
} Ov007MeshParams;

typedef char Ov007MeshParamsSizeMustBe0x18[sizeof(Ov007MeshParams) == 0x18 ? 1 : -1];

struct Ov007Camera;

#define NORMALS_PER_CELL 2

typedef struct Ov007Mesh {
    VecFx32 *verts;
    Ov007Grid *grid;

    Ov007Link **cell_links;
    Ov007MeshParams params;
    s16 cell_width;
    s16 cell_height;
    Vector316 *face_normals;
    Vector316 *vertex_normals;
    int *tex_offset_s;
    int *tex_offset_t;
#ifdef __cplusplus
    int pick_vertex(struct Ov007Camera *camera, int x, int y, int max_dist);
#endif
} Ov007Mesh;

typedef char Ov007MeshSizeMustBe0x38[sizeof(Ov007Mesh) == 0x38 ? 1 : -1];

struct Ov007Texture;

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshMaterial {
    struct Ov007Texture *texture;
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
} Ov007MeshMaterial;

typedef char Ov007MeshMaterialSizeMustBe0x34[sizeof(Ov007MeshMaterial) == 0x34 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshWaveParams {
    int speed;
    int spread;
    int amplitude;
    u16 min_idle;
    u16 keep_chance;
    u16 idle_chance;
} Ov007MeshWaveParams;

typedef char Ov007MeshWaveParamsSizeMustBe0x14[sizeof(Ov007MeshWaveParams) == 0x14 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshWave {
    int frame;
    int delay;
    Ov007MenuState *waves[4];
    Ov007MeshWaveParams *params;
#ifdef __cplusplus
    static Ov007MeshWave *create(Ov007MeshWaveParams *params);
    void destroy();
    void Step(Ov007Mesh *mesh, int i);
    void Update(Ov007Mesh *mesh);
#endif
} Ov007MeshWave;

typedef char Ov007MeshWaveSizeMustBe0x1c[sizeof(Ov007MeshWave) == 0x1c ? 1 : -1];

#endif
