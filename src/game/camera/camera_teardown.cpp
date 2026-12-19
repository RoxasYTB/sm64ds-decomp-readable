#include "base_types.h"
#include "game/camera/camera.h"
#include "game/actor/game_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"

#define CAM_STEP_UNLIMITED 0x7fffffff

extern "C" {
extern void vec3_f_get_dist_and_angle(const Vector3 *from, const Vector3 *to, int *out_dist,
                                 short *out_vert_ang, short *out_horz_ang);
extern void vec3_f_set_dist_and_angle(Vector3 *res, const Vector3 *trans, int mag, short ang,
                                 short ang_y);
extern void approach_vec3_f_asymptotic_uniform(void *a, const Vector3 *b, int c);
extern void approach_asymptotic(int *value, int target, int step, int max);
extern int AngleDiff(int a, int b);
}
extern void approach_vec3_f_asymptotic(Vector3 *self, const Vector3 *src, int sx, int sy, int sz);

#pragma defer_codegen off

dCamera_c::~dCamera_c() {}

void camera_approach_orbit_around_target(dCamera_c *cam, int dist_target, int dist_step, short vert_target, short vert_div,
                   short horz_target, short horz_div) {
    int dist;
    short vert_ang;
    short horz_ang;
    Vector3 *trans = &reinterpret_cast<dActor_c *>(cam->m_target_player)->m_pos;
    vec3_f_get_dist_and_angle(trans, &cam->pos, &dist, &vert_ang, &horz_ang);
    approach_asymptotic(&dist, dist_target, dist_step, CAM_STEP_UNLIMITED);
    if (vert_div != 0)
        approach_angle(&vert_ang, vert_target, vert_div, DEG(90), 0);
    if (horz_div != 0)
        approach_angle(&horz_ang, horz_target, horz_div, DEG(90), 0);
    vec3_f_set_dist_and_angle(&cam->pos, trans, dist, vert_ang, horz_ang);
}

void star_dance_bound_yaw(dCamera_c *cam, short ang, int threshold) {
    if (AngleDiff(vec3_horz_angle(&cam->m_target_pos, &cam->pos), ang) > threshold)
        cam->m_orbit_target_yaw = ang;
}

int cutscene_grand_star_fly_app_cvars(dCamera_c *cam) {
    Vector3 va, vb;
    int dist;
    short ang, ang_y;
    approach_linear(cam->m_script_param, FX32_CONST(90), FX32_CONST(2.5));
    {
        dActor_c *o = reinterpret_cast<dActor_c *>(cam->m_target_player);
        short a = (o->m_angle.y + DEG(180));
        const Vector3 *trans = &o->m_pos;
        vec3_rotate_y_and_translate(&va, trans, a, &cam->saved_look_at);
        vec3_rotate_y_and_translate(&vb, trans, a, &cam->saved_pos);
    }
    vec3_f_get_dist_and_angle(&va, &cam->pos, &dist, &ang, &ang_y);
    approach_linear(dist, 0, cam->m_script_param);
    vec3_f_set_dist_and_angle(&cam->pos, &va, dist, ang, ang_y);
    approach_vec3_f_asymptotic_uniform(&cam->pos, &va, 0x28);
    approach_vec3_f_asymptotic(&cam->lookAt, &vb, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5));
    return 1;
}
