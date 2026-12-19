#ifndef DEXTMODEL_C_H
#define DEXTMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/math/matrix_types.h"

struct BCAFile;

struct ModelBone {
    u8 pad_00[0xc];
    s32 scale_x;
    s32 scale_y;
    s32 scale_z;

    u16 scaled;
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    s32 trans_x;
    s32 trans_y;
    s32 trans_z;

    struct BCAFile *anim;
    u16 anim_frame;
    u8 pad_32[0x2];
};

typedef char ModelBoneSizeMustBe0x34[sizeof(struct ModelBone) == 0x34 ? 1 : -1];

#ifdef __cplusplus

struct ModelComponents {
    BMDFile *model_file;
    BMDMaterial *materials;
    ModelBone *bones;
    Matrix4x3 *transforms;
    Matrix4x3 *blend_transforms;

    void update_verts_using_bones();
    void update_bones(BCAFile *file, int frame);
    void Render(Matrix4x3 *mat, const VecFx32 *scale);

    void draw_billboard_display_list(int, Matrix4x3 *, const VecFx32 *);
    void draw_display_list(int, const VecFx32 *);
    void bind_material(int);
    void compose_bone_tree(BMDBone *);
    void sample_bone_tree(BMDBone *, BCAFile *, int);

    void set_material_polygon_mode(int, int);
    void set_polygon_mode(int);
    void set_alpha(unsigned int);
    void set_shadow_mask(int);
    void set_shadow_draw(int, int);
    void set_material_polygon_id(int, int);
    void set_polygon_id(int);
    void set_material_diffuse(unsigned int, int);
    void set_diffuse(unsigned int);
    void set_material_ambient(unsigned int, int);
    void set_ambient(unsigned int);
    void set_material_emission(unsigned int, int);
    void set_emission(unsigned int);
    void set_material_alpha(unsigned int, int);
    void set_material_tex_coord_gen(unsigned int, int);
    void blend_bones(int);
};

struct dExtModel_c {
    BMDFile *model_file;

    dExtModel_c();

    virtual ~dExtModel_c();
    virtual int do_set_file(char *file, int a, int b) = 0;

    int set_file(BMDFile *file, int a, int b);

    int set_loaded_file(BMDFile *, int, int);

    void apply_opacity(u32 opacity, u32);
};

typedef char ModelComponentsSizeMustBe0x14[sizeof(ModelComponents) == 0x14 ? 1 : -1];
typedef char DExtModelCSizeMustBe0x8[sizeof(dExtModel_c) == 0x8 ? 1 : -1];

void model_components_update_weighted_matrices(ModelComponents *self);

#else

struct ModelComponents {
    struct BMDFile *model_file;
    struct BMDMaterial *materials;
    struct ModelBone *bones;
    union Matrix4x3 *transforms;
    union Matrix4x3 *blend_transforms;
};

struct dExtModel_c {
    void **vtable;
    struct BMDFile *model_file;
};

#endif

#endif
