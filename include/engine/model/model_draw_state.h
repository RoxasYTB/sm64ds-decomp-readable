#ifndef DST_H
#define DST_H

#include "base_types.h"

struct BmdFileView;
struct LiveMaterial;
struct LiveJoint;

struct LiveModel {
    BmdFileView* model_file;
    LiveMaterial* materials;
    LiveJoint* bones;
    LiveMaterial* transforms;
    int blend_transforms;

    void build_from_bmd(BmdFileView* file, LiveMaterial* buffer);
};

#endif
