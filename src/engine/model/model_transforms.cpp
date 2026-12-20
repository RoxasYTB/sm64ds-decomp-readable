#include "engine/model/model_simple.h"
#include "engine/model/model_draw_state.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "msl/msl_string.h"
#include "engine/render/graphics_state.h"
#include "nitro/os/os_tightly_coupled_memory.h"
#include "nitro/os/os_cpu_mode.h"

#define MAT_TEXFMT_PLTT4    2
#define MAT_FLAGS_OFFSET    0x1c
#define MAT_RECORD_SIZE     0x30
#define MAT_TEXGEN_SHIFT    30
#define MAT_TEXGEN_MASK     0xc0000000
#define MAT_PAL_SMALL_MAX   8

#define MAT_POLYMODE_MASK   0x30
#define MAT_POLYMODE_SHADOW 0x30
#define MAT_RENDER_BACK     0x40
#define MAT_RENDER_FRONT    0x80
#define MAT_ALPHA_MASK      0x1f0000
#define MAT_POLYID_MASK     0x3f000000
#define MAT_DIFFUSE_MASK    0x7fff
#define MAT_LOW_HALF_MASK   0xffff
#define MAT_TEXFMT_SHIFT    26
#define MAT_TEXFMT_MASK     7
#define MAT_TEXFMT_COMP4X4  5
#define MAT_PAL_ROUND_16    0xf
#define MAT_PAL_MASK_16     0xfff0
#define MAT_PAL_ROUND_8     7
#define MAT_PAL_MASK_8      0xfff8

extern "C" {
extern u32 s_vram_tex4_x4_texel_data_start;
extern u32 s_vram_pal_start;
extern u32 s_vram_pal_end;
extern u32 s_vram_tex_end;
extern u32 s_vram_tex4_x4_index_data_start;
extern u32 s_vram_tex_size;
extern u32 s_vram_tex4_x4_texel_data_end;
}

#define REBASE(cursor) ((char *)(cursor) + base)
void dExtSimpleModel_c::update_file_offsets(BMDFile& file)
{
    u32 ix;
    int k;
    int base = (int)&file;

    if (file.bones)
        file.bones = (BMDBone*)REBASE(file.bones);
    for (ix = 0; ix < file.num_bones; ix++) {
        BMDBone* b = file.bones + ix;
        if (b->name)
            b->name = REBASE(b->name);
        if (b->material_ids)
            b->material_ids = (u8*)REBASE(b->material_ids);
        if (b->display_list_ids)
            b->display_list_ids = (u8*)REBASE(b->display_list_ids);
    }

    if (file.display_list_groups)
        file.display_list_groups = (BMDDisplayListGroup*)REBASE(file.display_list_groups);
    for (ix = 0; ix < file.num_display_list_groups; ix++) {
        BMDDisplayListGroup* g = file.display_list_groups + ix;
        if (g->lists)
            g->lists = (BMDDisplayList*)((int)g->lists + base);
        for (k = 0; k < (int)g->num_lists; k++) {
            BMDDisplayList* d = g->lists + k;
            if (d->transform_ids)
                d->transform_ids = (void*)((int)d->transform_ids + base);
            if (d->data)
                d->data = (void*)((int)d->data + base);
        }
    }

    if (file.textures)
        file.textures = (BMDTexture*)REBASE(file.textures);
    for (ix = 0; ix < file.num_textures; ix++) {
        BMDTexture* e = file.textures + ix;
        if (e->name)
            e->name = REBASE(e->name);
        if (e->data)
            e->data = REBASE(e->data);
    }

    if (file.palettes)
        file.palettes = (BMDPalette*)REBASE(file.palettes);
    for (ix = 0; ix < file.num_palettes; ix++) {
        BMDPalette* e = file.palettes + ix;
        if (e->name)
            e->name = REBASE(e->name);
        if (e->data)
            e->data = REBASE(e->data);
    }

    if (file.materials)
        file.materials = (BMDMaterial*)REBASE(file.materials);
    for (ix = 0; ix < file.num_materials; ix++) {
        BMDMaterial* e = file.materials + ix;
        if (e->name)
            e->name = REBASE(e->name);
    }

    if (file.transform_bone_map)
        file.transform_bone_map = (u16*)REBASE(file.transform_bone_map);
    if (file.num_weighted_matrices == 0)
        return;
    if (file.skin)
        file.skin = REBASE(file.skin);
    {
        void** e = (void**)file.skin;
        if (e[0])
            e[0] = REBASE(e[0]);
        if (e[1])
            e[1] = REBASE(e[1]);
        if (e[2])
            e[2] = REBASE(e[2]);
        if (e[3])
            e[3] = REBASE(e[3]);
    }
}
#undef REBASE

int bmd_find_material(const BMDFile* t, const char* name)
{
    u32 count = t->num_materials;
    u32 ix = 0;
    if (ix < count) {
        BMDMaterial* entry = t->materials;
        while (1) {
            if (strcmp(entry->name, name) == 0)
                return ix;
            ix++;
            entry++;
            if (ix >= t->num_materials)
                break;
        }
    }
    OS_Terminate();
    return -1;
}

extern "C" int bmd_get_transform_buffer_size(void* cursor)
{
    BMDFile* bmd_file = (BMDFile*)cursor;
    int a = bmd_file->num_bones;
    int b = bmd_file->num_weighted_matrices;
    int c = bmd_file->num_materials;
    int t = (int)&((Mat4x3*)0)[a + b];
    t += c * 0x30;
    t += a * 0x34;
    return t;
}

typedef struct BmdMaterialView {
    s32 name, texture_id, palette_id, tex_scale_s, tex_scale_t;
    u16 tex_rotation, tex_rotation_pad;
    s32 tex_trans_s, tex_trans_t, tex_image_param, polygon_attr, diffuse_ambient, specular_emission;
} BmdMaterialView;

typedef struct LiveMaterial {
    s32 texture_id, palette_id, tex_scale_s, tex_scale_t;
    u16 tex_rotation, tex_rotation_pad;
    s32 tex_trans_s, tex_trans_t, tex_image_param, pltt_base, polygon_attr, diffuse_ambient,
            specular_emission;
} LiveMaterial;

typedef struct BmdBoneView {
    s32 id, name;
    s16 parent_offset, has_children;
    s32 next_sibling_offset, scale_x, scale_y, scale_z;
    u16 rot_x, rot_y, rot_z, rot_pad;
    s32 trans_x, trans_y, trans_z, num_materials, material_ids, display_list_ids, flags;
} BmdBoneView;

typedef struct LiveJoint {
    s32 pad_00, pad_04, pad_08, scale_x, scale_y, scale_z;
    u16 scaled, rot_x, rot_y, rot_z;
    s32 trans_x, trans_y, trans_z, anim;
    u16 anim_frame, pad_32;
} LiveJoint;

typedef struct BmdTextureView {
    s32 name, data, size, dimensions, tex_image_param;
} BmdTextureView;

typedef struct BmdPaletteView {
    s32 name, data, size, vram_offset;
} BmdPaletteView;

typedef struct BmdFileView {
    int scale_shift;
    u32 num_bones;
    BmdBoneView* bones;
    int num_display_list_groups, display_list_groups, num_textures;
    BmdTextureView* textures;
    int num_palettes;
    BmdPaletteView* palettes;
    u32 num_materials;
    BmdMaterialView* materials;
    int transform_bone_map;
    int num_weighted_matrices;
} BmdFileView;

void LiveModel::build_from_bmd(BmdFileView* file, LiveMaterial* buffer)
{
    u32 i;
    LiveMaterial* cursor;
    BmdBoneView* bone;
    LiveJoint* joint;

    cursor = buffer;
    this->model_file = file;
    this->blend_transforms = 0;
    this->transforms = cursor;
    cursor += file->num_bones + file->num_weighted_matrices;
    this->materials = cursor;
    cursor += file->num_materials;
    for (i = 0; i < file->num_materials; i++) {
        BmdMaterialView* material;
        LiveMaterial* live;
        u32 shift;
        int palette_index;
        int texture_index;
        material = &file->materials[i];
        live = &this->materials[i];
        live->texture_id = material->texture_id;
        live->palette_id = material->palette_id;
        texture_index = file->materials[i].texture_id;
        live->tex_image_param = material->tex_image_param;
        if (texture_index != -1) {
            u32 v = file->textures[texture_index].tex_image_param;
            shift = (v >> 26) & MAT_TEXFMT_MASK;
            live->tex_image_param |= v;
        }
        palette_index = file->materials[i].palette_id;
        if (palette_index != -1) {
            u32 vram_offset;
            if (file->palettes == 0)
                OS_Terminate();
            vram_offset = file->palettes[palette_index].vram_offset;
            if (shift == MAT_TEXFMT_PLTT4)
                live->pltt_base = vram_offset >> 3;
            else
                live->pltt_base = vram_offset >> 4;
        }
        live->polygon_attr = material->polygon_attr;
        live->diffuse_ambient = material->diffuse_ambient;
        live->specular_emission = material->specular_emission;
        live->tex_scale_s = material->tex_scale_s;
        live->tex_scale_t = material->tex_scale_t;
        live->tex_rotation = material->tex_rotation;
        live->tex_trans_s = material->tex_trans_s;
        live->tex_trans_t = material->tex_trans_t;
    }
    this->bones = (LiveJoint*)cursor;
    for (i = 0; i < file->num_bones; i++) {
        bone = &file->bones[i];
        joint = &this->bones[i];
        joint->scaled = 0;
        if (bone->scale_x != FX32_ONE)
            joint->scaled |= 1;
        if (bone->scale_y != FX32_ONE)
            joint->scaled |= 1;
        if (bone->scale_z != FX32_ONE)
            joint->scaled |= 1;
        joint->scaled |= joint[bone->parent_offset].scaled;
        joint->scale_x = bone->scale_x;
        joint->scale_y = bone->scale_y;
        joint->scale_z = bone->scale_z;
        joint->rot_x = bone->rot_x << 4;
        joint->rot_y = bone->rot_y << 4;
        joint->rot_z = bone->rot_z << 4;
        joint->trans_x = bone->trans_x;
        joint->trans_y = bone->trans_y;
        joint->trans_z = bone->trans_z;
        joint->anim = 0;
        joint->anim_frame = 0;
    }
}

extern "C" int bmd_get_blend_buffer_size(void* cursor)
{
    BMDFile* bmd_file = (BMDFile*)cursor;
    return (int)&((Mat4x3*)0)[bmd_file->num_bones];
}

void model_set_blend_buffer(int* cursor, int v)
{
    cursor[4] = v;
}

void ModelParts::set_material_polygon_mode(int mode, int index)
{
    BMDMaterial* e = &materials[index];
    e->flags &= ~MAT_POLYMODE_MASK;
    e->flags |= mode << 4;
}

void ModelParts::set_polygon_mode(int mode)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_polygon_mode(mode, ix);
}

void ModelParts::set_material_alpha(unsigned int value, int index)
{
    BMDMaterial* e = &materials[index];
    e->flags &= ~MAT_ALPHA_MASK;
    e->flags |= value << 16;
}

void ModelParts::set_alpha(unsigned int alpha)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_alpha(alpha, ix);
}

void ModelParts::set_shadow_mask(int alpha)
{
    int ix;
    int n = model_file->num_materials;
    for (ix = 0; ix < n; ix++) {
        BMDMaterial* e = &materials[ix];
        e->flags &= ~(MAT_POLYMODE_MASK | MAT_RENDER_BACK | MAT_RENDER_FRONT | MAT_POLYID_MASK);
        e->flags |= MAT_RENDER_BACK;
        e->flags |= MAT_POLYMODE_SHADOW;
        e->flags &= ~MAT_ALPHA_MASK;
        e->flags |= alpha << 16;
    }
}

void ModelParts::set_shadow_draw(int alpha, int polygonID)
{
    int ix;
    int n = model_file->num_materials;
    for (ix = 0; ix < n; ix++) {
        BMDMaterial* e = &materials[ix];
        e->flags &= ~(MAT_POLYMODE_MASK | MAT_RENDER_BACK | MAT_RENDER_FRONT | MAT_POLYID_MASK);
        e->flags |= polygonID << 24;
        e->flags |= MAT_RENDER_FRONT;
        e->flags |= MAT_POLYMODE_SHADOW;
        e->flags &= ~MAT_ALPHA_MASK;
        e->flags |= alpha << 16;
    }
}

void ModelParts::set_material_polygon_id(int id, int index)
{
    BMDMaterial* e = &materials[index];
    e->flags &= ~MAT_POLYID_MASK;
    e->flags |= id << 24;
}

void ModelParts::set_polygon_id(int id)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_polygon_id(id, ix);
}

void ModelParts::set_material_diffuse(unsigned int color, int index)
{
    BMDMaterial* e = &materials[index];
    e->diffuse_ambient &= ~MAT_DIFFUSE_MASK;
    e->diffuse_ambient |= color;
}

void ModelParts::set_diffuse(unsigned int color)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_diffuse(color, ix);
}

void ModelParts::set_material_ambient(unsigned int color, int index)
{
    BMDMaterial* e = &materials[index];
    e->diffuse_ambient &= MAT_LOW_HALF_MASK;
    e->diffuse_ambient |= color << 16;
}

void ModelParts::set_ambient(unsigned int color)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_ambient(color, ix);
}

void ModelParts::set_material_emission(unsigned int color, int index)
{
    BMDMaterial* e = &materials[index];
    e->specular_emission &= MAT_LOW_HALF_MASK;
    e->specular_emission |= color << 16;
}

void ModelParts::set_emission(unsigned int color)
{
    int ix;
    int count = model_file->num_materials;
    for (ix = 0; ix < count; ix++)
        set_material_emission(color, ix);
}

void ModelParts::set_material_tex_coord_gen(unsigned int value, int index)
{
    struct MaterialFlagsView {
        char pad[MAT_FLAGS_OFFSET];
        unsigned int flags;
        char pad2[MAT_RECORD_SIZE - MAT_FLAGS_OFFSET - sizeof(unsigned int)];
    };
    struct MaterialListView {
        void* model_file;
        struct MaterialFlagsView* materials;
    };
    struct MaterialListView* view = (struct MaterialListView*)this;
    struct MaterialFlagsView* material = &view->materials[index];
    unsigned int* flags = &material->flags;
    *flags &= ~MAT_TEXGEN_MASK;
    *flags |= value << MAT_TEXGEN_SHIFT;
}

extern "C" void model_components_set_bone_animation(int obj, int ix, BCAFile* a, short b)
{
    ModelJoint* e = &((ModelParts*)obj)->bones[ix];
    e->anim = a;
    e->anim_frame = b;
}

void initialise_render_state(void)
{
    OS_EnableDTCM();
    G3X_AlphaTest(true, 0);
    G3X_AlphaBlend(true);
    G3X_SetClearColor(0, 0, GX_RGB(31, 31, 31), 0, false);
    if (GX_GetBankForTex() == 0) {
        OS_Terminate();
    }
    if (GX_GetBankForTexPltt() != 0) {
        return;
    }
    OS_Terminate();
}

extern "C" void initialise_vram_globals(void)
{
    int r = GX_GetSizeOfTex();
    s_vram_tex_size = 0;
    s_vram_tex4_x4_texel_data_start = 0;
    s_vram_tex4_x4_index_data_start = 0x20000;
    s_vram_tex4_x4_texel_data_end = 0x20000;
    s_vram_tex_end = r;
    s_vram_pal_end = GX_GetSizeOfTexPltt();
    s_vram_pal_start = 0;
}

extern "C" int vram_get_tex4_x4_texel_data_start(void)
{
    return s_vram_tex4_x4_texel_data_start;
}

int vram_get_tex_end(void)
{
    return s_vram_tex_end;
}

extern "C" int vram_get_palette_start(void)
{
    return s_vram_pal_start;
}

extern "C" int vram_get_palette_end(void)
{
    return s_vram_pal_end;
}

u32 dExtSimpleModel_c::get_vram_offset(u32 size)
{
    u32* cursor;
    u32 b = s_vram_tex4_x4_texel_data_end - s_vram_tex4_x4_texel_data_start;
    u32 a = s_vram_tex_end - s_vram_tex4_x4_index_data_start;
    if ((a << 1) > b && a > size) {
        cursor = &s_vram_tex_end;
    } else if (b > size) {
        cursor = &s_vram_tex4_x4_texel_data_end;
    } else {
        OS_Terminate();
    }
    *cursor -= size;
    return *cursor;
}

u32 dExtSimpleModel_c::load_texture_to_vram(char* tex_data, u32 size)
{
    u32 vram_offset = get_vram_offset(size);
    GX_BeginLoadTex();
    GX_LoadTex(tex_data, vram_offset, size);
    s_vram_tex_size += size;
    GX_EndLoadTex();
    return vram_offset;
}

u32 dExtSimpleModel_c::load_compressed_texture_to_vram(char* src, u32 size, char* dst)
{
    u32 vram_offset;

    if ((s_vram_tex4_x4_texel_data_end - s_vram_tex4_x4_texel_data_start) < size)
        OS_Terminate();
    GX_BeginLoadTex();
    GX_LoadTex(src, s_vram_tex4_x4_texel_data_start, size);
    s_vram_tex_size += size;
    GX_LoadTex(dst, s_vram_tex4_x4_index_data_start, size / 2);
    s_vram_tex_size += size >> 1;
    GX_EndLoadTex();
    vram_offset = s_vram_tex4_x4_texel_data_start;
    s_vram_tex4_x4_texel_data_start += size;
    s_vram_tex4_x4_index_data_start += size >> 1;
    return vram_offset;
}

u32 vram_alloc_palette(const void* src, u32 size)
{
    u32 slot;
    u32 end;

    slot = s_vram_pal_start;
    end = s_vram_pal_end;

    if (slot + size > end)
        OS_Terminate();

    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, s_vram_pal_start, size);
    GX_EndLoadTexPltt();

    slot = s_vram_pal_start;
    s_vram_pal_start = slot + ((size + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16);

    return slot;
}

u32 vram_alloc_palette_from_end(const void* src, u32 size)
{
    u32 slot;
    u32 end;

    slot = s_vram_pal_start;
    end = s_vram_pal_end;

    if (slot + size > end)
        OS_Terminate();

    s_vram_pal_end -= (size + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16;

    GX_BeginLoadTexPltt();
    GX_LoadTexPltt(src, s_vram_pal_end, size);
    GX_EndLoadTexPltt();

    return s_vram_pal_end;
}

void dExtSimpleModel_c::load_tex_and_pal(BMDFile& file)
{
    u32 ix;
    u32 ret;
    u32 sz;
    BMDPalette* cursor;
    BMDTexture* t;

    for (ix = 0; ix < file.num_textures; ix++) {
        t = &file.textures[ix];
        sz = t->size;
        if (((t->flags >> MAT_TEXFMT_SHIFT) & MAT_TEXFMT_MASK) == MAT_TEXFMT_COMP4X4) {
            ret = load_compressed_texture_to_vram(t->data, sz, t->data + sz);
        } else {
            ret = load_texture_to_vram(t->data, sz);
        }
        t->flags = (t->flags & ~MAT_LOW_HALF_MASK) | ((ret >> 3) & MAT_LOW_HALF_MASK);
    }

    GX_BeginLoadTexPltt();

    for (ix = 0; ix < file.num_palettes; ix++) {
        cursor = &file.palettes[ix];
        sz = cursor->size;
        if (s_vram_pal_start + sz > s_vram_pal_end)
            OS_Terminate();
        if (sz <= MAT_PAL_SMALL_MAX) {
            GX_LoadTexPltt(cursor->data, s_vram_pal_start, sz);
            cursor->vram_offset = s_vram_pal_start;
            s_vram_pal_start = s_vram_pal_start + ((sz + MAT_PAL_ROUND_8) & MAT_PAL_MASK_8);
        } else {
            s_vram_pal_end = s_vram_pal_end - ((sz + MAT_PAL_ROUND_16) & MAT_PAL_MASK_16);
            GX_LoadTexPltt(cursor->data, s_vram_pal_end, sz);
            cursor->vram_offset = s_vram_pal_end;
        }
    }

    GX_EndLoadTexPltt();
}
