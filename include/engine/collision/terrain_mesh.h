#ifndef DBGW_KC_H
#define DBGW_KC_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/surface_params_ref.h"

#define DBGW_KC_WALL_NORMAL_Y 0xccc
#define NEAR_ZERO_DIVISOR 8
#define DBGW_KC_BAND_FLOOR 0
#define DBGW_KC_BAND_WALL  1
#define DBGW_KC_BAND_UNDER 2

#ifdef __cplusplus

struct SharedFilePtr;

struct KCL_Tri {
    s32 length;
    u16 posIdx;
    u16 normalIdx;

    u16 edgeNormal1Idx;
    u16 edgeNormal2Idx;
    u16 edgeNormal3Idx;
    u16 attribute;
};

struct KCL_File {
    s32 (*positions)[3];
    s16 (*normals)[3];
    KCL_Tri *tris;
    char *octree;

    s32 prismThickness;
    Vector3 origin;     

    u32 xMask;
    u32 yMask;
    u32 zMask;

    u32 coordShift;
    u32 yShift;
    u32 zShift;
};

struct dBgW_Kc : dBgW {
    KCL_File *kclFile;
    CLPS_BlockRef clps;

    Vector3 upAxis;

    bool shallowOnly;
    bool depthByDir;
    u8 pad_36[2];

    VecFx32 depthDir;
    fx32 depthDirMinDot;

    s32 edgeToleranceShift;
    bool edgeContacts;
    bool tolerantWallEdges;
    u8 pad_4e[2];

    virtual ~dBgW_Kc();
    virtual void Virtual08();
    virtual void GetSurfaceInfo(s16 triID, SurfaceInfo &res);
    virtual void GetNormal(s16 triID, Vector3 &res);
    virtual void GetTriangleOrigin(s16 triID, Vector3 &res);
    virtual int DetectClsn(dBgCh_Gnd &ray);
    virtual int DetectClsn(dBgCh_Lin &ray);
    virtual int DetectClsn(dBgCh_SphCrr &sphere);

    dBgW_Kc();
    void SetEdgeToleranceShift(int);
    void SetDepthDirMinDot(fx32);

    void SetFile(KCL_File *file, CLPS_Block &clps);

    fx32 GetOctreeOriginY() const;
    fx32 GetUnkOctreeY() const;

    KCL_File *GetFile() const;
    void SetShallowOnly();
    void ClearShallowOnly();
    void SetDepthByDir();
    void ClearDepthByDir();
    void SetDepthDir(const Vector3 *);

    static KCL_File *LoadFile(SharedFilePtr &ptr);
    static void UpdateFileOffsets(KCL_File &file);
    static bool IsNearZeroDivisor(int);
    static bool IsWallNormal(fx32);

    static int ClassifyNormalY(int);
};

typedef char dBgW_Kc_size_must_be_0x50[sizeof(dBgW_Kc) == 0x50 ? 1 : -1];

#endif

#endif
