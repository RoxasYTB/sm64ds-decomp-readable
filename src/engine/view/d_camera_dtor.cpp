//cpp
/* dCamera_c's destructors and the first three camera helpers.
 *
 *   ~dCamera_c     D1 then D0
 *   Camera_ApproachOrbitAroundTarget  orbit pos around the target player: ease the distance and
 *                  the two angles from the player to pos, then rebuild pos
 *   StarDanceBoundYaw  set mOrbitTargetYaw to ang once the yaw from mTargetPos
 *                  to pos is more than threshold past it
 *   CutsceneGrandStarFlyAppCvars  scripted state: rotate savedLookAt / savedPos by the target
 *                  player's facing and ease pos and lookAt onto them
 *   Vector3::~Vector3
 *                  the cartridge's copy, emitted at the end of
 *                  the object for CutsceneGrandStarFlyAppCvars's Vector3 locals
 *
 * The emitted Vector3 destructor ends the object, so CutsceneGrandStarFlyMarioOffscreen starts
 * the next one, src/engine/view/d_camera.cpp.
 * This object is built with defer_codegen off and that one is not.
 *
 * defer_codegen off emits the functions in source order: D1, D0, a homeless
 * D2, then the helpers. Retail _ZTV9dCamera_c stays; this TU's
 * copy is discarded. The helpers keep their ROM names under C linkage;
 * the other camera states call them by those names.
 */
#include "types.h"
#include "dCamera_c.h"
#include "dActor_c.h"
#include "math/Approach.h"
#include "math/CalcLib.h"

#define CAM_STEP_UNLIMITED 0x7fffffff /* the largest step: no limit on the approach */

extern "C" {
/* local extern: these camera vector helpers have no header outside the
   decl_common.h catch-all, which is C. */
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

/* Super Mario 64's star_dance_bound_yaw, called for the same stars. Where
   the N64 clamps the camera's yaw to within yawMax of absYaw, this aims
   the orbit at absYaw once the camera strays further than that. */
void StarDanceBoundYaw(dCamera_c *cam, short ang, int threshold) {
    if (AngleDiff(Vec3_HorzAngle(&cam->mTargetPos, &cam->pos), ang) > threshold)
        cam->mOrbitTargetYaw = ang;
}

/* Script op, Super Mario 64's cutscene_grand_star_fly_app_cvars: turn
   savedLookAt and savedPos by the target player's yaw, close pos in on the
   first at a rising speed, and ease lookAt toward the second. */
int CutsceneGrandStarFlyAppCvars(dCamera_c *cam) {
    Vector3 va, vb;
    int dist;
    short ang, angY;
    /* mScriptParam is a speed here; SetLookAtAboveDemoActor reads it as a height. */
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
    ApproachVec3fAsymptoticUniform(&cam->pos, &va, 0x28); // rate 0x28 in 20.12 fixed point
    ApproachVec3fAsymptotic(&cam->lookAt, &vb, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5)); // 0xccc is just under 0.8 in 20.12
    return 1;
}

/* The Vector3 destructor's body is the inline one in include/types.h. */
