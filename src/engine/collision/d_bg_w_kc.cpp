//cpp
/* The ITCM query code uses the static divisor and wall-normal predicates.
 * The prism-index and slope-classification helpers retain their existing
 * free-function interfaces. The constructor precedes the destructor to
 * preserve lifecycle emission order. DetectClsn and the geometry slots live
 * in d_bg_w_kc_itcm.cpp.
 */
/* dBgW_Kc: static-mesh collider, the base KcMbg and KcMbgSclY share.
 * RTTI _ZTS7dBgW_Kc and _ZTI7dBgW_Kc, vtable _ZTV7dBgW_Kc.
 */
#include "dBgW_Kc.h"
#include "dBgW.h"
#include "dBgPc.h"

#define DBGW_KC_WALL_NORMAL_Y 0xccc /* a face whose normal y is between -this and 0.375 is a wall; below -this it is an underside */
#define NEAR_ZERO_DIVISOR 8 /* IsNearZeroDivisor: |value| at most this */
#define DBGW_KC_BAND_FLOOR 0
#define DBGW_KC_BAND_WALL  1
#define DBGW_KC_BAND_UNDER 2
#define DBGW_KC_EDGE_TOLERANCE_SHIFT 2 /* the default edgeToleranceShift of SetFile */


/* The surface record the ITCM DetectClsn overrides (d_bg_w_kc_itcm.cpp)
   fill per triangle. A namespace-scope dBgPc, so mwcc emits
   __sinit_d_bg_w_kc.cpp to construct it and register ~dBgPc() (was the
   handwritten __sinit_02074fe4). The ITCM half reaches it by this
   address name. */
dBgPc gKcScratchPc;

dBgW_Kc::dBgW_Kc() {
    kclFile = 0;
}

dBgW_Kc::~dBgW_Kc() {}

/* True when a divisor is too close to zero to divide by (|value| <= 8). */
bool dBgW_Kc::IsNearZeroDivisor(int value) {
    return value <= NEAR_ZERO_DIVISOR && value >= -NEAR_ZERO_DIVISOR;
}

/* True when a face normal's y lies strictly inside the wall band. */
bool dBgW_Kc::IsWallNormal(fx32 normalY) {
    return normalY < FX32_CONST(0.375) && normalY > -DBGW_KC_WALL_NORMAL_Y;
}

/* Slope band of a face normal's y: 0 floor, 1 wall, 2 underside. */
int dBgW_Kc::ClassifyNormalY(int normalY) {
    if (normalY > FX32_CONST(0.375))
        return 0;
    if (normalY > -DBGW_KC_WALL_NORMAL_Y)
        return 1;
    return DBGW_KC_BAND_UNDER;
}

/* The four header words of a fresh KCL file are file-relative offsets;
   rebase them into pointers. */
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

/* A prism record's index in the file's triangle table (records are 0x10). */
unsigned dBgW_Kc_GetTriIndex(dBgW_Kc *self, KCL_Tri *tri) {
    return ((unsigned)tri - (unsigned)self->kclFile->tris) >> 4;
}

void dBgW_Kc::Virtual08() {}
