#ifndef OV075_ENTRY_MESH_H
#define OV075_ENTRY_MESH_H

#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/matrix_types.h"

struct BMD_File;

typedef struct EntryMeshVertex {
    VecFx32 pos;
    s32 dist;

    u32 normal;
    u32 texCoord;
} EntryMeshVertex;

typedef struct EntryMeshMaterial {
    u32 texAddr;
    u32 pltAddr;
    u32 difAmb;
    u32 speEmi;
    u32 param;
} EntryMeshMaterial;

struct EntryMesh;
typedef void (EntryMesh::*EntryMeshHandler)();

struct EntryMesh {
    VecFx32 mPos;
    s16 mAngleX;
    s16 mAngleY;
    s16 mAngleZ;
    u8 pad_12[2];

    Matrix4x3 mMtx;

    Matrix4x3 mInvMtx;

    VecFx32 mRippleCenter;
    EntryMeshVertex *mVertices;

    EntryMeshHandler *mState;
    EntryMeshMaterial mMaterial;
    u8 pad_9c[4];

    s16 mRipplePhase;

    u16 mRippleTimer;
    u16 mNumVertices;

    u8 mGridDim[2];

    void SendMaterial();
    void CalcMatrix();
    int LoadTexture(BMD_File *);
    void TouchAt(Vector3 *);
    void CalcNormals();
    void PinBorder();
    int RippleHeight(int);
    int RippleAmplitude(int);
    short RipplePhase(int);
    void CalcDistances();
    void StartRipple(int, int);
    void DrawGrid();
    void UpdateRipple();
    void InitGrid();
    int Destroy();
    int Render();
    int Behavior();
    int Init(const Vector3 *, int);
};

typedef char EntryMeshVertex_size_must_be_0x18[sizeof(EntryMeshVertex) == 0x18 ? 1 : -1];
typedef char EntryMeshMaterial_size_must_be_0x14[sizeof(EntryMeshMaterial) == 0x14 ? 1 : -1];
typedef char EntryMesh_size_must_be_0xa8[sizeof(EntryMesh) == 0xa8 ? 1 : -1];
typedef char EntryMesh_mMtx_must_be_at_0x14[(int)&((EntryMesh *)0)->mMtx == 0x14 ? 1 : -1];
typedef char
    EntryMesh_mVertices_must_be_at_0x80[(int)&((EntryMesh *)0)->mVertices == 0x80 ? 1 : -1];
typedef char
    EntryMesh_mRippleTimer_must_be_at_0xa2[(int)&((EntryMesh *)0)->mRippleTimer == 0xa2 ? 1 : -1];

#endif
