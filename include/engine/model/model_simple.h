#ifndef DEXTSIMPLEMODEL_C_H
#define DEXTSIMPLEMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/model/model_base.h"
#include "engine/math/matrix_types.h"

struct SharedFileRef;

struct dExtSimpleModel_c : dExtModel_c {
    ModelParts data;
    Mat4x3 mat4x3;
    void* transforms_buf;

    dExtSimpleModel_c();

    virtual ~dExtSimpleModel_c();
    virtual int do_set_file(char* file, int a, int b);
    virtual void update_verts();
    virtual void pose_from_root(Mat4x3& mat);
    virtual void render(const VecFx32* scale);

    void hide_material(int bone_id, int list_idx);
    void show_material(int bone_id, int list_idx);
    void set_polygon_id(int id);

    void clear_material_flags(u32);
    void set_material_flags(u32);
    void set_polygon_mode(int mode);
    void load_and_set_file(u16 ov0_id, int a, int b);
    void set_material_polygon_id_at(int, int);
    void set_diffuse_color(int);
    void set_ambient_color(int);
    void set_emission_color(int);
    void set_material_emission_color(int, unsigned int);

    static BMDFile* load_file(SharedFileRef& ptr);
    static void* add_to_common_model_data_arr(BMDFile& file);
    static void load_tex_and_pal(BMDFile& file);
    static void update_file_offsets(BMDFile& file);
    static u32 get_vram_offset(u32 size);
    static u32 load_texture_to_vram(char* tex_data, u32 size);
    static u32 load_compressed_texture_to_vram(char* src, u32 size, char* dst);
};

typedef char DExtSimpleModelCSizeMustBe0x50[sizeof(dExtSimpleModel_c) == 0x50 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

int bmd_get_blend_buffer_size(void* cursor);
int bmd_get_transform_buffer_size(void* cursor);
void initialise_vram_globals(void);
int vram_get_palette_start(void);
int vram_get_palette_end(void);
int vram_get_tex4_x4_texel_data_start(void);

#ifdef __cplusplus
}
#endif

void initialise_render_state(void);
void model_set_blend_buffer(int* p, int v);
int vram_get_tex_end(void);

#endif
