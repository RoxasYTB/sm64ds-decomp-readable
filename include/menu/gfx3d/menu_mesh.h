#ifndef OV007_MESH_H
#define OV007_MESH_H

#include "base_types.h"
#include "game/game_common.h"
#include "menu/doodle/spring.h"
#include "menu/core/menu_state.h"

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshParams {
    int pointMass;

    int stiffness;
    int damping;

    int pushMin;
    int pushMax;
    int restZ;
} Ov007MeshParams;

typedef char Ov007MeshParams_size_must_be_0x18[sizeof(Ov007MeshParams) == 0x18 ? 1 : -1];

struct Ov007Camera;

#define NORMALS_PER_CELL 2

typedef struct Ov007Mesh {
    VecFx32 *verts;
    Ov007Grid *grid;

    Ov007Link **cellLinks;
    Ov007MeshParams params;
    s16 cellWidth;
    s16 cellHeight;
    Vector3_16 *faceNormals;
    Vector3_16 *vertexNormals;
    int *texOffsetS;
    int *texOffsetT;
#ifdef __cplusplus
    int PickVertex(struct Ov007Camera *camera, int x, int y, int maxDist);
#endif
} Ov007Mesh;

typedef char Ov007Mesh_size_must_be_0x38[sizeof(Ov007Mesh) == 0x38 ? 1 : -1];

struct Ov007Texture;

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshMaterial {
    struct Ov007Texture *texture;
    s32 texS;
    s32 texT;
    s32 warpS;
    s32 warpT;
    s32 tilesS;
    s32 tilesT;
    s32 texRepeat;
    s32 texColor0;
    s32 alpha;
    u16 diffuse;
    u16 ambient;
    s32 polygonMode;
    s32 polygonId;
} Ov007MeshMaterial;

typedef char Ov007MeshMaterial_size_must_be_0x34[sizeof(Ov007MeshMaterial) == 0x34 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshWaveParams {
    int speed;
    int spread;
    int amplitude;
    u16 minIdle;
    u16 keepChance;
    u16 idleChance;
} Ov007MeshWaveParams;

typedef char Ov007MeshWaveParams_size_must_be_0x14[sizeof(Ov007MeshWaveParams) == 0x14 ? 1 : -1];

#define NORMALS_PER_CELL 2

typedef struct Ov007MeshWave {
    int frame;
    int delay;
    Ov007MenuState *waves[4];
    Ov007MeshWaveParams *params;
#ifdef __cplusplus
    static Ov007MeshWave *Create(Ov007MeshWaveParams *params);
    void Destroy();
    void Step(Ov007Mesh *mesh, int i);
    void Update(Ov007Mesh *mesh);
#endif
} Ov007MeshWave;

typedef char Ov007MeshWave_size_must_be_0x1c[sizeof(Ov007MeshWave) == 0x1c ? 1 : -1];

#endif
