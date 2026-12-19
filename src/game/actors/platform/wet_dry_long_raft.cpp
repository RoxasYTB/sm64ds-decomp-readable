enum d_a_obj_wc_obj06_AssetId { ASSET_WC_OBJ06_BMD = 0x06d5, ASSET_WC_OBJ06_KCL = 0x06d6 };

#include "game/actors/platform/wet_dry_long_raft.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"

extern ModelFile gWcObj06ModelFile;
extern ClsnFile gWcObj06CollisionFile;

extern CLPS_Block sObjWcObj06Clps;

daObjFloatBoard_c_Resources sWcObj06Resources = {
    &gWcObj06ModelFile,
    &gWcObj06CollisionFile,
    &sObjWcObj06Clps,
};

enum {
    kRayStartAbove = 0x14000
};

daObjWcObj06_c *daObjWcObj06_c_classInit() {
    return new daObjWcObj06_c();
}

int daObjWcObj06_c::InitResources() {
    Vector3 start, end;
    int waterY;
    int x, y, z;

    if (InitResourcesFrom(&sWcObj06Resources) != 0) {
        waterY = GetWaterHeightWDW();
        if (mPos.y > waterY) {
            dBgCh_Lin line;
            x = mPos.x;
            end.x = x;
            y = mPos.y;
            end.y = y;
            z = mPos.z;
            start.y = y;
            end.z = z;
            start.x = x;
            start.z = z;
            start.y = y + kRayStartAbove;
            end.y = waterY;
            line.SetObjAndLine(start, end, this);
            if (line.DetectClsn() == 0) {
                mPos.y = waterY;
            } else {
                Vector3 hit = line.GetClsnPos();
                mPos.y = hit.y;
            }
        }
        mRestPosX = mPos.x;
        mWaterY = mPos.y;
        mRestPosZ = mPos.z;
        return 1;
    }
    return 0;
}

ModelFile gWcObj06ModelFile(ASSET_WC_OBJ06_BMD);
ClsnFile gWcObj06CollisionFile(ASSET_WC_OBJ06_KCL);
