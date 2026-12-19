enum d_a_obj_wc_obj01_AssetId { ASSET_WC_OBJ01_BMD = 0x06cc, ASSET_WC_OBJ01_KCL = 0x06cd };

#include "game/actors/platform/wet_dry_square_raft.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"

extern CLPS_Block sObjWcObj01Clps;

extern ModelFile gWcObj01ModelFile;
extern ClsnFile gWcObj01CollisionFile;

daObjFloatBoard_c_Resources sWcObj01Resources = {
    &gWcObj01ModelFile,
    &gWcObj01CollisionFile,
    &sObjWcObj01Clps,
};

daObjWcObj01_c *daObjWcObj01_c_classInit();

extern "C" SpawnInfo<daObjWcObj01_c> g_profile_WC_OBJ01 = {
    daObjWcObj01_c_classInit, 95, 271, 0x00000002, 0x00060000, 0x00300000, 0x02000000, 0x00000000};

enum {
    kRayStartAbove = 0x14000
};

daObjWcObj01_c *daObjWcObj01_c_classInit() {
    return new daObjWcObj01_c();
}

int daObjWcObj01_c::InitResources() {
    Vector3 start, end;
    int waterY;
    int x, y, z;

    if (InitResourcesFrom(&sWcObj01Resources) != 0) {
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

ModelFile gWcObj01ModelFile(ASSET_WC_OBJ01_BMD);
ClsnFile gWcObj01CollisionFile(ASSET_WC_OBJ01_KCL);
