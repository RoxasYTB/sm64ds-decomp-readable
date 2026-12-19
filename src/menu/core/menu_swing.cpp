#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/calc.h"
#include "menu/core/swing_state.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/progress_fraction.h"
#include "menu/core/menu_memory.h"

#define SWING_NUM_SIDE_POINTS 2
#define SWING_CHAIN_SPRING_MODE 2

#include "menu/util/packed_vector.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

static inline void copy_vec3(VecFx32 *dst, const VecFx32 *src) {
    *(Vector3Bits *)dst = *(const Vector3Bits *)src;
}

struct SwingSideRows {
    u8 pad[0x20];
    Vector3Bits x[2];
    Vector3Bits y[2];
};

Ov007Swing *Ov007SwingParams::create_swing() {
    Ov007Swing *swing;
    int chain_length;
    int i;
    int j;
    Ov007PointList *chain;

    swing = (Ov007Swing *)menu_mem_alloc(0, sizeof(Ov007Swing));
    swing->mesh = 0;
    swing->params = this;
    chain_length = this->chain_length;
    (Vector3Bits &)swing->anchor = Vector3Bits();
    swing->chain_positions = (VecFx32 *)menu_mem_alloc(0, chain_length * sizeof(VecFx32));
    swing->chain = point_list_create(SWING_CHAIN_SPRING_MODE, this->chain_length, this->chain_point_mass, 1);
    chain = swing->chain;
    for (i = 0; i < this->chain_length; i++) {
        VecFx32 v = {0, 0, 0};
        v.z = i << 12;
        copy_vec3(&swing->chain_positions[i], &v);
        chain->items[i]->target = &swing->chain_positions[i];
    }
    point_list_bind_links(chain);
    chain->items[0]->flags |= 1;
    for (j = 0; j < SWING_NUM_SIDE_POINTS; j++) {
        {
            VecFx32 a = {0, 0, 0};
            a.x = j << 12;
            ((SwingSideRows *)swing)->x[j] = (Vector3Bits &)a;
        }
        {
            VecFx32 b = {0, 0, 0};
            b.y = j << 12;
            ((SwingSideRows *)swing)->y[j] = (Vector3Bits &)b;
        }
        swing->x_points[j] = follower_create(&swing->x_point_pos[j], this->side_point_mass);
        swing->y_points[j] = follower_create(&swing->y_point_pos[j], this->side_point_mass);
        swing->x_links[j] = link_create();
        swing->y_links[j] = link_create();
    }
    return swing;
}

void Ov007Swing::free_swing() {
    int i;
    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        follower_free(this->x_points[i]);
        follower_free(this->y_points[i]);
        link_free(this->x_links[i]);
        link_free(this->y_links[i]);
    }
    point_list_destroy(this->chain);
    menu_mem_free(this->chain_positions);
    menu_mem_free(this);
}

void Ov007Swing::place_swing(VecFx32 *pos, int w, int h) {
    copy_vec3(&this->y_point_pos[1], pos);
    copy_vec3(&this->y_point_pos[0], &this->y_point_pos[1]);
    copy_vec3(&this->x_point_pos[1], &this->y_point_pos[0]);
    copy_vec3(&this->x_point_pos[0], &this->x_point_pos[1]);
    copy_vec3(&this->anchor, &this->x_point_pos[0]);
    this->x_point_pos[0].x -= w / 2;
    this->x_point_pos[1].x += w / 2;
    this->y_point_pos[0].y -= h / 2;
    this->y_point_pos[1].y += h / 2;
}

void Ov007Swing::bind_to_mesh(Ov007Mesh *mesh) {
    int count;
    int i;
    int nearest_x;
    int nearest_y;
    int column;
    int row;
    Ov007Grid *grid;
    Ov007Follower *point;
    int old_z;

    count = mesh->grid->columns * mesh->grid->rows;
    this->mesh = mesh;
    this->mesh_point = math_find_nearest_point(mesh->verts, count, &this->anchor, -1, 0);

    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        nearest_x = math_find_nearest_point(mesh->verts, count, &this->x_point_pos[i], -1, 0);
        nearest_y = math_find_nearest_point(mesh->verts, count, &this->y_point_pos[i], -1, 0);

        grid = mesh->grid;
        column = FX_ModS32(nearest_x, grid->columns);
        row = FX_DivS32(nearest_x, grid->rows);
        point = grid->row_lists[row]->items[column];
        old_z = point->target->z;
        point->target->z = mesh->params.rest_z;
        link_connect(this->x_links[i], this->x_points[i], point);
        point->target->z = old_z;

        grid = mesh->grid;
        column = FX_ModS32(nearest_y, grid->columns);
        row = FX_DivS32(nearest_y, grid->rows);
        point = grid->row_lists[row]->items[column];
        old_z = point->target->z;
        point->target->z = mesh->params.rest_z;
        link_connect(this->y_links[i], this->y_points[i], point);
        point->target->z = old_z;
    }
}

void Ov007Swing::step_swing(int shift) {
    int i;
    Vector316 *normal;
    s16 nx, ny;

    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        link_spring_z(this->x_links[i], this->params->side_stiffness,
                            this->params->side_damping);
        follower_integrate_z(this->x_points[i], 0, shift);
        link_spring_z(this->y_links[i], this->params->side_stiffness,
                            this->params->side_damping);
        follower_integrate_z(this->y_points[i], 0, shift);
    }

    normal = &this->mesh->vertex_normals[this->mesh_point];
    nx = normal->x;
    ny = normal->y;
    if (nx > this->params->max_normal_x)
        nx = this->params->max_normal_x;
    else if (nx < -this->params->max_normal_x)
        nx = -this->params->max_normal_x;
    if (ny > this->params->max_normal_y)
        ny = this->params->max_normal_y;
    else if (ny < -this->params->max_normal_y)
        ny = -this->params->max_normal_y;

    this->chain->items[0]->target->x = FX_MUL(nx, this->params->normal_scale);
    this->chain->items[0]->target->y = FX_MUL(ny, this->params->normal_scale);

    point_list_step_springs(this->chain, this->params->chain_stiffness, this->params->chain_damping);
    point_list_integrate(this->chain, 0, shift);
}

static inline int mul_fx(int a, int b) {
    return (int)(((s64)a * b) >> 12);
}

static inline int Sign(int v) {
    return (v >= 0) ? 1 : -1;
}

void Ov007Swing::get_sprite_offset(VecFx32 *offset, u16 *rot_x, u16 *rot_y) {
    VecFx32 span;
    int angle_x, angle_y;
    s16 tilt_x, tilt_y;
    int size_x, size_y;
    int frac_x, frac_y;
    int ease_x, ease_y;

    offset->x = this->chain_positions[this->chain->count - 1].x;
    offset->y = this->chain_positions[this->chain->count - 1].y;

    VEC_Subtract(&this->x_point_pos[0], &this->x_point_pos[1], &span);
    angle_x = FX_Atan2(span.x, span.z);
    VEC_Subtract(&this->y_point_pos[0], &this->y_point_pos[1], &span);
    angle_y = FX_Atan2(span.z, span.y);
    tilt_x = (u16)(angle_x + DEG(89.995));
    tilt_y = (u16)(angle_y + DEG(179.995));

    size_x = (tilt_x >= 0) ? tilt_x : -tilt_x;
    frac_x = progress_ratio(size_x, this->params->max_rot_x);
    size_y = (tilt_y >= 0) ? tilt_y : -tilt_y;
    frac_y = progress_ratio(size_y, this->params->max_rot_y);

    ease_x = mul_fx(frac_x, FX32_CONST(2.0) - frac_x);
    ease_y = mul_fx(frac_y, FX32_CONST(2.0) - frac_y);
    *rot_x = (this->params->max_rot_x * (ease_x * Sign(tilt_x))) >> 12;
    *rot_y = (this->params->max_rot_y * (ease_y * Sign(tilt_y))) >> 12;
}
