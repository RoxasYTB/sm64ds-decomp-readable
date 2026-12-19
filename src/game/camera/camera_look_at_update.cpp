#include "base_types.h"
#include "game/camera/camera.h"
#include "game/player/player_actor.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define LOOKTARGET_VERT_LIMIT 0x2800

extern "C" {
}

int dCamera_c::LookTargetState_Main() {
    Vector3 eye;
    Vector3 aim;
    Vector3 *target;
    s32 horzAngle;
    s32 eyeDist;
    {
        Vector3 *p = &this->mTargetPlayer->mPos;
        eye.x = p->x;
        eye.y = p->y;
        eye.z = p->z;
        eye.y += FX32_CONST(100);
    }
    eyeDist = FX32_CONST(72);
    target = this->mLookTarget;
    if (target == 0) {
        aim.x = eye.x;
        aim.y = eye.y;
        aim.z = eye.z;
        if (((daPly_c *)this->mTargetPlayer)->mOwlFarCamera != 0) {
            eyeDist = FX32_CONST(208);
        }
        horzAngle = this->mTargetPlayer->mAngle.y;
    } else {
        Vector3 diff;
        Vector3 sum;
        Vector3 newAim;
        s32 dist;
        s32 scale;
        s16 fall;
        Vec3_Add(&sum, target, &eye);
        aim.x = sum.x;
        aim.y = sum.y;
        aim.z = sum.z;
        Vec3_AsrInPlace(&aim, 1);
        dist = Vec3_Dist(&eye, &aim);
        if (dist > FX32_CONST(48)) {
            Vec3_Sub(&diff, &aim, &eye);
            scale = FX_Div(FX32_CONST(48), dist);
            Vec3_MulScalarInPlace(&diff, scale);
            Vec3_Add(&newAim, &eye, &diff);
            aim.x = newAim.x;
            aim.y = newAim.y;
            aim.z = newAim.z;
        }
        fall = DEG(45);
        {
            Vector3 *playerPos = &this->mTargetPlayer->mPos;
            s32 fallDist = Vec3_Dist(this->mLookTarget, playerPos);
            s32 t = fallDist - FX32_CONST(512);
            if (t > 0) {
                s16 scaled = (((((s64)t) << 2) + FX32_CONST(0.5)) >> FX32_SHIFT);
                if (scaled > fall) {
                    scaled = fall;
                }
                fall -= scaled;
            }
        }
        s16 diffAngle = Vec3_HorzAngle(this->mLookTarget, &eye) - this->mAngleY;
        fall = (diffAngle >= 0) ? (-fall) : (fall);
        if ((!newAim.x) && (!newAim.x)) {
        }
        horzAngle = (s16)(Vec3_HorzAngle(this->mLookTarget, &eye) + fall);
    }
    {
        s32 vert = Vec3_VertAngle(&aim, &eye);
        if (vert < (-LOOKTARGET_VERT_LIMIT)) {
            vert = -LOOKTARGET_VERT_LIMIT;
        } else if (vert > LOOKTARGET_VERT_LIMIT) {
            vert = LOOKTARGET_VERT_LIMIT;
        }
        this->ApproachLookAtAndAngles(&aim, horzAngle, vert);
    }
    {
        u32 r = this->ScaleDistByFov(eyeDist);
        if (this->ApproachDist(r) == 0) {
            this->ClampPosAboveTarget();
        }
    }
    return 1;
}
