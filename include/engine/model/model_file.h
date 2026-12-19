#ifndef BMD_FILE_H
#define BMD_FILE_H

#include "base_types.h"

struct BMDBone {
    u32 id;
    void *name;
    u8 pad_08[0x1c];

    s32 trans_x;
    s32 trans_y;
    s32 trans_z;

    u16 num_materials;
    u8 pad_32[0x2];
    u8 *material_ids;

    u8 *display_list_ids;

    u16 flags;
    u8 pad_3e[0x2];
};

struct BMDDisplayList {
    u32 num_transforms;
    void *transform_ids;
    u32 size;
    void *data;
};

struct BMDDisplayListGroup {
    u32 num_lists;
    struct BMDDisplayList *lists;
};

struct BMDMaterial {
    char *name;
    u32 texture_id;
    u32 palette_id;
    u8 pad_0c[0x14];
    u32 tex_image_param;
    u32 flags;

    u32 diffuse_ambient;
    u32 specular_emission;
};

struct BMDTexture {
    char *name;
    char *data;
    u32 size;

    u16 width;
    u16 height;
    u32 flags;             
};

struct BMDPalette {
    char *name;
    char *data;
    u32 size;
    u32 vram_offset;
};

struct BMDFile {
    u8 scale_shift;
    u8 pad_01[0x3];
    u32 num_bones;
    struct BMDBone *bones;
    u32 num_display_list_groups;
    struct BMDDisplayListGroup *display_list_groups;
    u32 num_textures;
    struct BMDTexture *textures;
    u32 num_palettes;
    struct BMDPalette *palettes;
    u32 num_materials;
    struct BMDMaterial *materials;

    u16 *transform_bone_map;

    u32 num_weighted_matrices;

    void *skin;
    u32 kept_size;
#ifdef __cplusplus
    void build_inverse_bind_matrices();
#endif
};

#ifdef __cplusplus
extern "C" {
#endif

int bmd_find_material(const struct BMDFile *, const char *);
int bmd_find_texture(const struct BMDFile *, const char *);
int bmd_find_palette(const struct BMDFile *, const char *);
int model_file_get_kept_size(const struct BMDFile *);

#ifdef __cplusplus
}
#endif
typedef char BMDDisplayListSizeMustBe0x10[sizeof(struct BMDDisplayList) == 0x10 ? 1 : -1];
typedef char BMDDisplayListGroupSizeMustBe0x8[sizeof(struct BMDDisplayListGroup) == 0x8 ? 1 : -1];
typedef char BMDBoneSizeMustBe0x40[sizeof(struct BMDBone) == 0x40 ? 1 : -1];
typedef char BMDMaterialSizeMustBe0x30[sizeof(struct BMDMaterial) == 0x30 ? 1 : -1];
typedef char BMDTextureSizeMustBe0x14[sizeof(struct BMDTexture) == 0x14 ? 1 : -1];
typedef char BMDPaletteSizeMustBe0x10[sizeof(struct BMDPalette) == 0x10 ? 1 : -1];

#endif
