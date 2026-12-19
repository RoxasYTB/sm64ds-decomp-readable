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

struct KCLTri {
    s32 length;
    u16 pos_idx;
    u16 normal_idx;

    u16 edge_normal1_idx;
    u16 edge_normal2_idx;
    u16 edge_normal3_idx;
    u16 attribute;
};

struct KCLFile {
    s32 (*positions)[3];
    s16 (*normals)[3];
    KCLTri *tris;
    char *octree;

    s32 prism_thickness;
    Vector3 origin;     

    u32 x_mask;
    u32 y_mask;
    u32 z_mask;

    u32 coord_shift;
    u32 y_shift;
    u32 z_shift;
};

struct dBgW_Kc : dBgW {
    KCLFile *kcl_file;
    CLPSBlockRef clps;

    Vector3 up_axis;

    bool shallow_only;
    bool depth_by_dir;
    u8 pad_36[2];

    VecFx32 depth_dir;
    fx32 depth_dir_min_dot;

    s32 edge_tolerance_shift;
    bool edge_contacts;
    bool tolerant_wall_edges;
    u8 pad_4e[2];

    virtual ~dBgW_Kc();
    virtual void virtual08();
    virtual void get_surface_info(s16 tri_id, SurfaceInfo &res);
    virtual void get_normal(s16 tri_id, Vector3 &res);
    virtual void get_triangle_origin(s16 tri_id, Vector3 &res);
    virtual int detect_clsn(dBgCh_Gnd &ray);
    virtual int detect_clsn(dBgCh_Lin &ray);
    virtual int detect_clsn(dBgCh_SphCrr &sphere);

    dBgW_Kc();
    void set_edge_tolerance_shift(int);
    void set_depth_dir_min_dot(fx32);

    void set_file(KCLFile *file, CLPSBlock &clps);

    fx32 get_octree_origin_y() const;
    fx32 get_unk_octree_y() const;

    KCLFile *get_file() const;
    void set_shallow_only();
    void clear_shallow_only();
    void set_depth_by_dir();
    void clear_depth_by_dir();
    void set_depth_dir(const Vector3 *);

    static KCLFile *load_file(SharedFilePtr &ptr);
    static void update_file_offsets(KCLFile &file);
    static bool is_near_zero_divisor(int);
    static bool is_wall_normal(fx32);

    static int classify_normal_y(int);
};

typedef char DBgWKcSizeMustBe0x50[sizeof(dBgW_Kc) == 0x50 ? 1 : -1];

#endif

#endif
