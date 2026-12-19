#include "engine/collision/terrain_mesh.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/surface_common.h"

#define DBGW_KC_EDGE_TOLERANCE_SHIFT 2

dBgPc gKcScratchPc;

dBgW_Kc::dBgW_Kc() {
    kclFile = 0;
}

dBgW_Kc::~dBgW_Kc() {}

bool dBgW_Kc::IsNearZeroDivisor(int value) {
    return value <= NEAR_ZERO_DIVISOR && value >= -NEAR_ZERO_DIVISOR;
}

bool dBgW_Kc::IsWallNormal(fx32 normalY) {
    return normalY < FX32_CONST(0.375) && normalY > -DBGW_KC_WALL_NORMAL_Y;
}

int dBgW_Kc::ClassifyNormalY(int normalY) {
    if (normalY > FX32_CONST(0.375))
        return 0;
    if (normalY > -DBGW_KC_WALL_NORMAL_Y)
        return 1;
    return DBGW_KC_BAND_UNDER;
}

void dBgW_Kc::UpdateFileOffsets(KCL_File &file) {
    unsigned int base = (unsigned int)&file;
    file.positions = (s32(*)[3])(base + (int)file.positions);
    file.normals = (s16(*)[3])(base + (int)file.normals);
    file.tris = (KCL_Tri *)(base + (int)file.tris);
    file.octree = (char *)(base + (int)file.octree);
}

void dBgW_Kc::SetFile(KCL_File *file, CLPS_Block &clpsBlock) {
    Reset();
    kclFile = file;
    clps = clpsBlock;
    upAxis.x = 0;
    upAxis.y = FX32_ONE;
    upAxis.z = 0;
    shallowOnly = false;
    depthByDir = false;
    depthDir.x = FX32_ONE;
    depthDir.y = 0;
    depthDir.z = 0;
    depthDirMinDot = -FX32_ONE;
    edgeToleranceShift = DBGW_KC_EDGE_TOLERANCE_SHIFT;
    edgeContacts = true;
    tolerantWallEdges = false;
}

unsigned dBgW_Kc_GetTriIndex(dBgW_Kc *self, KCL_Tri *tri) {
    return ((unsigned)tri - (unsigned)self->kclFile->tris) >> 4;
}

void dBgW_Kc::Virtual08() {}
