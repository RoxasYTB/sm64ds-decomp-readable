#include "engine/collision/terrain_mesh.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/surface_common.h"

#define DBGW_KC_EDGE_TOLERANCE_SHIFT 2

dBgPc g_kc_scratch_pc;

dBgW_Kc::dBgW_Kc()
{
    kcl_file = 0;
}

dBgW_Kc::~dBgW_Kc()
{ }

bool dBgW_Kc::is_near_zero_divisor(int value)
{
    return value <= NEAR_ZERO_DIVISOR && value >= -NEAR_ZERO_DIVISOR;
}

bool dBgW_Kc::is_wall_normal(fx32 normal_y)
{
    return normal_y < FX32_CONST(0.375) && normal_y > -DBGW_KC_WALL_NORMAL_Y;
}

int dBgW_Kc::classify_normal_y(int normal_y)
{
    if (normal_y > FX32_CONST(0.375))
        return 0;
    if (normal_y > -DBGW_KC_WALL_NORMAL_Y)
        return 1;
    return DBGW_KC_BAND_UNDER;
}

void dBgW_Kc::update_file_offsets(KCLFile& file)
{
    unsigned int base = (unsigned int)&file;
    file.positions = (s32(*)[3])(base + (int)file.positions);
    file.normals = (s16(*)[3])(base + (int)file.normals);
    file.tris = (KCLTri*)(base + (int)file.tris);
    file.octree = (char*)(base + (int)file.octree);
}

void dBgW_Kc::set_file(KCLFile* file, CLPSBlock& clps_block)
{
    reset();
    kcl_file = file;
    clps = clps_block;
    up_axis.x = 0;
    up_axis.y = FX32_ONE;
    up_axis.z = 0;
    shallow_only = false;
    depth_by_dir = false;
    depth_dir.x = FX32_ONE;
    depth_dir.y = 0;
    depth_dir.z = 0;
    depth_dir_min_dot = -FX32_ONE;
    edge_tolerance_shift = DBGW_KC_EDGE_TOLERANCE_SHIFT;
    edge_contacts = true;
    tolerant_wall_edges = false;
}

unsigned d_bg_w_kc_get_tri_index(dBgW_Kc* self, KCLTri* tri)
{
    return ((unsigned)tri - (unsigned)self->kcl_file->tris) >> 4;
}

void dBgW_Kc::unused_hook()
{ }
