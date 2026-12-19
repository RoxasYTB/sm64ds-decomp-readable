#include "base_types.h"
#include "game/camera/camera.h"
#include "game/actor/game_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"

#define CAM_STEP_UNLIMITED 0x7fffffff

extern "C" {
extern void Vec3fGetDistAndAngle(const Vector3 *from, const Vector3 *to, int *outDist,
                                 short *outVertAng, short *outHorzAng);
extern void Vec3fSetDistAndAngle(Vector3 *res, const Vector3 *trans, int mag, short ang,
                                 short angY);
extern void ApproachVec3fAsymptoticUniform(void *a, const Vector3 *b, int c);
extern void ApproachAsymptotic(int *value, int target, int step, int max);
extern int AngleDiff(int a, int b);
}
extern void ApproachVec3fAsymptotic(Vector3 *self, const Vector3 *src, int sx, int sy, int sz);

#pragma defer_codegen off

dCamera_c::~dCamera_c() {}

void Camera_ApproachOrbitAroundTarget(dCamera_c *cam, int distTarget, int distStep, short vertTarget, short vertDiv,
                   short horzTarget, short horzDiv) {
    int dist;
    short vertAng;
    short horzAng;
    Vector3 *trans = &reinterpret_cast<dActor_c *>(cam->mTargetPlayer)->mPos;
    Vec3fGetDistAndAngle(trans, &cam->pos, &dist, &vertAng, &horzAng);
    ApproachAsymptotic(&dist, distTarget, distStep, CAM_STEP_UNLIMITED);
    if (vertDiv != 0)
        ApproachAngle(&vertAng, vertTarget, vertDiv, DEG(90), 0);
    if (horzDiv != 0)
        ApproachAngle(&horzAng, horzTarget, horzDiv, DEG(90), 0);
    Vec3fSetDistAndAngle(&cam->pos, trans, dist, vertAng, horzAng);
}

void StarDanceBoundYaw(dCamera_c *cam, short ang, int threshold) {
    if (AngleDiff(Vec3_HorzAngle(&cam->mTargetPos, &cam->pos), ang) > threshold)
        cam->mOrbitTargetYaw = ang;
}

int CutsceneGrandStarFlyAppCvars(dCamera_c *cam) {
    Vector3 va, vb;
    int dist;
    short ang, angY;
    ApproachLinear(cam->mScriptParam, FX32_CONST(90), FX32_CONST(2.5));
    {
        dActor_c *o = reinterpret_cast<dActor_c *>(cam->mTargetPlayer);
        short a = (o->mAngle.y + DEG(180));
        const Vector3 *trans = &o->mPos;
        Vec3_RotateYAndTranslate(&va, trans, a, &cam->savedLookAt);
        Vec3_RotateYAndTranslate(&vb, trans, a, &cam->savedPos);
    }
    Vec3fGetDistAndAngle(&va, &cam->pos, &dist, &ang, &angY);
    ApproachLinear(dist, 0, cam->mScriptParam);
    Vec3fSetDistAndAngle(&cam->pos, &va, dist, ang, angY);
    ApproachVec3fAsymptoticUniform(&cam->pos, &va, 0x28);
    ApproachVec3fAsymptotic(&cam->lookAt, &vb, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5));
    return 1;
}
