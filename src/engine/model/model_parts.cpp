#include "engine/animation/bone_anim_file.h"
#include "engine/model/model_base.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "engine/math/matrix_stack.h"
#include "nitro/gx/gx_3d_immediate.h"
#include "nitro/gx/gx_3d_immediate_commands.h"

#include "nitro/os/os_cache_ops.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/gx/gx_3d_util.h"
#include "engine/math/calc.h"

#define MODEL_TEXIMAGE_SIZE_S_SHIFT 20
#define MODEL_TEXIMAGE_SIZE_T_SHIFT 23
#define MODEL_TEXIMAGE_SIZE_MASK    7
#define MODEL_BONE_NONE             0xff
#define MODEL_TEXGEN_MODE_ENV       2
#define MODEL_GX_DMA_CHANNEL        3
#define MODEL_SCALE_SHIFT_BASE      12
#define MODEL_MATERIAL_HIDDEN       0x80000000

struct SkinData {
    unsigned char* bytes;
    unsigned short* halfs;
    unsigned short* ranges;
    Mat4x3* blk;
};

struct BmdBoneNode {
    s16 id;
    s16 id_high;
    s16 name_low;
    s16 name_high;
    s16 parent_offset;
    s16 first_child_offset;
    s16 next_sibling_offset;
    s16 next_sibling_high;
    int scale_x, scale_y, scale_z;
    u16 rot_x, rot_y, rot_z;
    s16 rot_pad;
    int trans_x, trans_y, trans_z;
    u8 pad_30[0x10];
};

struct HalfSizeTable {
    s16 v[8];
};
struct MeshPart {
    int count;
    unsigned char* ids;
    u32 dl_size;
    const void* dl;
};
struct MeshEntry {
    int count;
    struct MeshPart* part;
};
struct Matrix3X3Vecs {
    struct FxVec3 v0, v1, v2;
};

struct MaterialState {
    u32 texture_id;
    u32 palette_id;
    fx32 tex_scale_s;
    fx32 tex_scale_t;
    u16 tex_rotation;
    u16 pad_12;
    fx32 tex_trans_s;
    fx32 tex_trans_t;
    u32 tex_image_param;
    u32 tex_pltt_base;
    u32 polygon_attr;
    u32 dif_amb;
    u32 spe_emi;
};

extern "C" {
void matrix4_x3_from_scale_rotation_translation(
        Mat4x3* output, int sa, int sb, int sc, u16 angle_x, u16 angle_y, u16 angle_z, int tx, int ty, int tz
);
void matrix4_x3_add_scaled_product(const Mat4x3* from, const Mat4x3* to, Mat4x3* dst, fx32 t);
void matrix4_x3_blend(const Mat4x3* from, const Mat4x3* to, Mat4x3* dst, int t);
}

struct BcaHeaderView;
struct BcaTrackView;
struct JointPose;
void bca_sample_bone(BcaHeaderView* a, BcaTrackView* b, int c, JointPose* elem);
extern "C" {
void matrix3_x3_normalize_rows(void* src, void* dst);
void G3_MultMtx33(void* m);
}

#pragma cplusplus off
VecFx32 s_unit_scale = { 0x1000, 0x1000, 0x1000 };
struct HalfSizeTable s_texture_half_sizes = { { 4, 8, 16, 32, 64, 128, 256, 512 } };
#pragma cplusplus on
extern int g_model_render_scale;
extern const int s_identity_matrix4_x3[12] = { 0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000, 0, 0, 0 };
extern void* g_model_render_matrix;
extern u8 g_tex_coord_gen_mode;
extern s16 g_tex_gen_scale_s;
extern s16 g_tex_gen_scale_t;
extern "C" {
void G3_LoadMtx43(void* m);
void G3_MultMtx43(void* m);
void MTX_Concat33(void* a, void* b, void* dst);
void MTX_Copy33To44_(void* src, void* dest);
}

void ModelParts::sample_bone_tree(BMDBone* file_bone, BCAFile* file, int frame)
{
    struct BmdBoneNode* node = (struct BmdBoneNode*)file_bone;
    int idx = node->id;
    ModelJoint* bone = &bones[idx];
    BCAFile* anim = file;
    if (bone->anim != 0) {
        anim = bone->anim;
        frame = bone->anim_frame;
    }
    bca_sample_bone((BcaHeaderView*)anim, (BcaTrackView*)&anim->bone_tracks[idx], frame, (JointPose*)bone);
    bone->scaled |= bone[node->parent_offset].scaled;
    if (node->first_child_offset != 0)
        sample_bone_tree(file_bone + node->first_child_offset, anim, frame);
    if (node->next_sibling_offset != 0)
        sample_bone_tree(file_bone + node->next_sibling_offset, anim, frame);
}

void ModelParts::update_bones(BCAFile* file, int frame)
{
    sample_bone_tree(model_file->bones, file, frame);
}

void ModelParts::blend_bones(int arg)
{
    unsigned int i;
    Mat4x3* save = transforms;
    Mat4x3* blend = blend_transforms;

    transforms = blend;
    update_verts_using_bones();
    transforms = save;

    for (i = 0; i < model_file->num_bones; i++)
        matrix4_x3_blend(&transforms[i], &blend[i], &transforms[i], arg);
}

void matrix4_x3_from_rotation_translation(Mat4x3* output, int angle_x, int angle_y, int angle_z, int tx, int ty, int tz)
{
    int sin_x = FX_SinIdx(angle_x >> 4);
    int cos_x = FX_CosIdx(angle_x >> 4);
    int sin_y = FX_SinIdx(angle_y >> 4);
    int cos_y = FX_CosIdx(angle_y >> 4);
    int sin_z = FX_SinIdx(angle_z >> 4);
    int cos_z = FX_CosIdx(angle_z >> 4);
    int p00 = (int)(((s64)sin_x * sin_z) >> 12);
    int p11 = (int)(((s64)cos_x * cos_z) >> 12);
    int p01 = (int)(((s64)sin_x * cos_z) >> 12);
    int p10 = (int)(((s64)cos_x * sin_z) >> 12);

    output->r.m[0][0] = (int)(((s64)cos_y * cos_z) >> 12);
    output->r.m[0][1] = (int)(((s64)cos_y * sin_z) >> 12);
    output->r.m[0][2] = -sin_y;
    output->r.m[1][0] = FX_MUL(sin_y, p01) - p10;
    output->r.m[1][1] = p11 + FX_MUL(sin_y, p00);
    output->r.m[1][2] = (int)(((s64)cos_y * sin_x) >> 12);
    output->r.m[2][0] = p00 + FX_MUL(sin_y, p11);
    output->r.m[2][1] = FX_MUL(sin_y, p10) - p01;
    output->r.m[2][2] = (int)(((s64)cos_y * cos_x) >> 12);
    output->t.x = tx;
    output->t.y = ty;
    output->t.z = tz;
}

void ModelParts::compose_bone_tree(BMDBone* file_bone)
{
    struct BmdBoneNode* n = (struct BmdBoneNode*)file_bone;
    Mat4x3 m;
    int a = n->id;
    ModelJoint* bone = &bones[a];
    if (bone->scaled == 0) {
        matrix4_x3_from_rotation_translation(
                &m, bone->rot_x, bone->rot_y, bone->rot_z, bone->trans_x, bone->trans_y, bone->trans_z
        );
    } else {
        matrix4_x3_from_scale_rotation_translation(
                &m,
                bone->scale_x,
                bone->scale_y,
                bone->scale_z,
                bone->rot_x,
                bone->rot_y,
                bone->rot_z,
                bone->trans_x,
                bone->trans_y,
                bone->trans_z
        );
    }
    MTX_Concat43(&m, &transforms[a + n->parent_offset], &transforms[a]);
    if (n->first_child_offset != 0)
        compose_bone_tree((BMDBone*)(n + n->first_child_offset));
    if (n->next_sibling_offset != 0)
        compose_bone_tree((BMDBone*)(n + n->next_sibling_offset));
}

void ModelParts::update_verts_using_bones()
{
    MTX_Identity43_(transforms);
    compose_bone_tree(model_file->bones);
}

void bmd_compose_bind_pose_tree(void* g, struct BmdBoneNode* n)
{
    Mat4x3 m;
    s16 a = n->id;
    matrix4_x3_from_scale_rotation_translation(
            &m,
            n->scale_x,
            n->scale_y,
            n->scale_z,
            (u16)((unsigned)n->rot_x << 4),
            (u16)((unsigned)n->rot_y << 4),
            (u16)((unsigned)n->rot_z << 4),
            n->trans_x,
            n->trans_y,
            n->trans_z
    );
    {
        Mat4x3* t = ((struct SkinData*)((BMDFile*)g)->skin)->blk;
        MTX_Concat43(&m, &t[a + n->parent_offset], &t[a]);
    }
    if (n->first_child_offset != 0)
        bmd_compose_bind_pose_tree(g, n + n->first_child_offset);
    if (n->next_sibling_offset != 0)
        bmd_compose_bind_pose_tree(g, n + n->next_sibling_offset);
}

void BMDFile::build_inverse_bind_matrices()
{
    if (!num_weighted_matrices)
        return;
    Mat4x3* matrices = ((struct SkinData*)skin)->blk;
    MTX_Identity43_(matrices);
    bmd_compose_bind_pose_tree(this, (struct BmdBoneNode*)bones);
    for (u32 i = 0; i < num_bones; i++) {
        Mat4x3* mat = &((struct SkinData*)skin)->blk[i];
        MTX_Inverse43(mat, mat);
    }
    DC_StoreAll();
}

void model_components_blend_weighted_matrix(ModelParts* self, int count, int base, Mat4x3* output)
{
    int i;
    BMDFile* in = self->model_file;
    output->r.m[0][0] = 0;
    output->r.m[0][1] = 0;
    output->r.m[0][2] = 0;
    output->r.m[1][0] = 0;
    output->r.m[1][1] = 0;
    output->r.m[1][2] = 0;
    output->r.m[2][0] = 0;
    output->r.m[2][1] = 0;
    output->r.m[2][2] = 0;
    output->t.x = 0;
    output->t.y = 0;
    output->t.z = 0;
    for (i = 0; i < count; i++) {
        struct SkinData* sub = (struct SkinData*)in->skin;
        int idx = base + i;
        unsigned short lh = sub->halfs[idx];
        unsigned char b = sub->bytes[idx];
        matrix4_x3_add_scaled_product(&self->transforms[lh], &sub->blk[lh], output, b << 4);
    }
}

void model_components_update_weighted_matrices(ModelParts* self)
{
    unsigned int i;
    Mat4x3* dst;
    BMDFile* tbl;
    tbl = self->model_file;
    dst = &self->transforms[tbl->num_bones];
    for (i = 0; i < tbl->num_weighted_matrices; i++) {
        unsigned short* arr = ((struct SkinData*)tbl->skin)->ranges;
        model_components_blend_weighted_matrix(self, arr[2 * i], arr[2 * i + 1], dst);
        dst++;
    }
}

void ModelParts::bind_material(int idx)
{
    const MaterialState& mat = ((const MaterialState*)materials)[idx];

    REG_POLYGON_ATTR = mat.polygon_attr;
    REG_DIF_AMB = mat.dif_amb;
    REG_SPE_EMI = mat.spe_emi;
    reg_G3_TEXPLTT_BASE = mat.tex_pltt_base;
    u32 tex_image_param = mat.tex_image_param;
    reg_G3_TEXIMAGE_PARAM = tex_image_param;

    g_tex_coord_gen_mode = tex_image_param >> 30;
    switch (g_tex_coord_gen_mode) {
        case GX_TEXGEN_TEXCOORD: {
            G3_MtxMode(GX_MTXMODE_TEXTURE);

            u32 texture_id = *(volatile const u32*)&mat.texture_id;
            const BMDTexture& tex = model_file->textures[texture_id];
            s16 sin = FX_SinIdx((u16)(mat.tex_rotation << 4) >> 4);
            s16 cos = FX_CosIdx((u16)(mat.tex_rotation << 4) >> 4);
            int s_sin = (int)(((s64)mat.tex_scale_s * sin) >> 12);
            int s_cos = (int)(((s64)mat.tex_scale_s * cos) >> 12);
            int t_sin = (int)(((s64)mat.tex_scale_t * sin) >> 12);
            int t_cos = (int)(((s64)mat.tex_scale_t * cos) >> 12);
            int width = tex.width;
            int height = tex.height;

            MtxFx43Raw matrix;
            matrix.r[0].x = s_cos;
            matrix.r[0].y = t_sin * -height / width;
            matrix.r[0].z = 0;
            matrix.r[1].x = s_sin * width / height;
            matrix.r[1].y = t_cos;
            matrix.r[1].z = 0;
            matrix.r[2].x = 0;
            matrix.r[2].y = 0;
            matrix.r[2].z = 0;
            matrix.r[3].x = width * (mat.tex_scale_s - (s_sin + s_cos)) * 8
                    - width * (int)(((s64)mat.tex_scale_s * mat.tex_trans_s) >> 8);
            matrix.r[3].y = height * (t_sin - t_cos - mat.tex_scale_t + FX32_CONST(2)) * 8
                    + height * (int)(((s64)mat.tex_scale_t * mat.tex_trans_t) >> 8);
            matrix.r[3].z = 0;
            G3_LoadMtx43(&matrix);
            break;
        }

        case GX_TEXGEN_NORMAL: {
            struct HalfSizeTable half_sizes;
            half_sizes = s_texture_half_sizes;
            int tex_size_s = (tex_image_param >> MODEL_TEXIMAGE_SIZE_S_SHIFT) & MODEL_TEXIMAGE_SIZE_MASK;
            int tex_size_t = (tex_image_param >> MODEL_TEXIMAGE_SIZE_T_SHIFT) & MODEL_TEXIMAGE_SIZE_MASK;
            g_tex_gen_scale_s = half_sizes.v[tex_size_s];
            g_tex_gen_scale_t = -half_sizes.v[tex_size_t];
            G3_TexCoord(mat.tex_trans_s, mat.tex_trans_t);
            break;
        }
    }
}

struct Part {
    int count;
    unsigned char* cmd;
    u32 dl_size;
    const void* dl;
};
struct Entry {
    int count;
    struct Part* parts;
};

void ModelParts::draw_display_list(int index, const VecFx32* scale)
{
    Mat3x3 M;
    MtxFx44 N;
    int i;
    struct Part* part;
    struct Entry* e;
    int inner;
    int fp_index;
    unsigned char* cmd;
    void* part_mtx;
    void* last_mat;

    e = &((struct Entry*)model_file->display_list_groups)[index];
    part = e->parts;

    for (i = 0; i < e->count; i++, part++) {
        cmd = part->cmd;
        for (inner = 0; inner < part->count; inner++, cmd++) {
            unsigned char b = *cmd;
            int check;
            if (b == MODEL_BONE_NONE)
                continue;

            fp_index = model_file->transform_bone_map[b];
            part_mtx = &transforms[fp_index];

            G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
            G3_Identity();
            G3_MultMtx33(g_model_render_matrix);

            check = bones[fp_index].scaled;
            if (check) {
                matrix3_x3_normalize_rows(part_mtx, (struct Matrix3X3Vecs*)&M);
                G3_MultMtx33(&M);
                last_mat = &M;
            } else {
                G3_MultMtx33(part_mtx);
                last_mat = part_mtx;
            }

            G3_MtxMode(GX_MTXMODE_POSITION);
            G3_LoadMtx43(g_model_render_matrix);
            if (scale)
                G3_Scale(scale->x, scale->y, scale->z);
            G3_MultMtx43(part_mtx);
            G3_Scale(g_model_render_scale, g_model_render_scale, g_model_render_scale);
            G3_StoreMtx(inner);
        }

        if (g_tex_coord_gen_mode == MODEL_TEXGEN_MODE_ENV) {
            int sx;
            int sy;
            MTX_Concat33(last_mat, g_model_render_matrix, &M);
            MTX_Copy33To44_(&M, &N);
            sx = g_tex_gen_scale_s;
            N.m[0][0] = M.m[0][0] * sx;
            N.m[1][0] = M.m[1][0] * sx;
            N.m[2][0] = M.m[2][0] * sx;
            sy = g_tex_gen_scale_t;
            N.m[0][1] = M.m[0][1] * sy;
            N.m[1][1] = M.m[1][1] * sy;
            N.m[2][1] = M.m[2][1] * sy;
            G3_LoadTexMtxEnv(&N.m[0][0]);
            G3_StoreMtx(0);
        }

        MI_SendGXCommand(MODEL_GX_DMA_CHANNEL, part->dl, part->dl_size);
    }
}

void ModelParts::draw_billboard_display_list(int index, Mat4x3* matrix, const VecFx32* scale)
{
    int i;
    struct MeshEntry* e;
    const VecFx32* dir_entry;
    struct MeshPart* part;
    int inner;
    MtxFx43Raw* matrix_in;
    struct MeshEntry* base;
    int cnt;

    VecFx32 dirv = s_unit_scale;
    dir_entry = &dirv;
    if (scale)
        dir_entry = scale;
    i = 0;
    base = (struct MeshEntry*)model_file->display_list_groups;
    cnt = base[index].count;
    e = base + index;
    if (cnt <= 0)
        return;

    do {
        part = e->part;
        inner = 0;
        if (part->count > 0) {
            do {
                MtxFx43Raw mw;
                MtxFx43Raw m;
                int output[9];
                int t;
                int ix;
                ix = part->ids[inner];
                ix = model_file->transform_bone_map[ix];
                matrix_in = (MtxFx43Raw*)&transforms[ix];
                if (matrix) {
                    MTX_Scale43_((Mat4x3*)&mw, dir_entry->x, dir_entry->y, dir_entry->z);
                    MTX_Concat43((const Mat4x3*)&mw, matrix, (Mat4x3*)&mw);
                    MTX_Concat43((const Mat4x3*)matrix_in, (const Mat4x3*)&mw, (Mat4x3*)&mw);
                    matrix_in = &mw;
                }
                m.r[2].y = m.r[2].x = 0;
                m.r[2].z = dir_entry->z;
                m.r[3].x = matrix_in->r[3].x;
                m.r[3].y = matrix_in->r[3].y;
                m.r[3].z = matrix_in->r[3].z;
                if (matrix) {
                    MTX_Concat43(&transforms[ix], matrix, (Mat4x3*)&mw);
                    matrix_in = &mw;
                }
                if (matrix_in->r[1].x * matrix_in->r[1].x + matrix_in->r[1].y * matrix_in->r[1].y > FX32_CONST(4)) {
                    m.r[1].x = matrix_in->r[1].x;
                    m.r[1].y = matrix_in->r[1].y;
                    m.r[1].z = 0;
                    VEC_Normalize(&m.r[1], &m.r[1]);
                    t = FX_MUL(m.r[1].x, dir_entry->x);
                    m.r[1].x = t;
                    {
                        int delta_y = dir_entry->y;
                        int ry = m.r[1].y;
                        m.r[0].y = -t;
                        t = FX_MUL(ry, delta_y);
                    }
                    m.r[1].y = t;
                    m.r[0].x = t;
                    m.r[0].z = 0;
                } else {
                    m.r[0].x = matrix_in->r[0].x;
                    m.r[0].y = matrix_in->r[0].y;
                    m.r[0].z = 0;
                    VEC_Normalize(&m.r[0], &m.r[0]);
                    m.r[0].x = FX_MUL(m.r[0].x, dir_entry->x);
                    t = FX_MUL(m.r[0].y, dir_entry->y);
                    m.r[1].y = m.r[0].x;
                    m.r[1].x = -t;
                    m.r[0].y = t;
                    m.r[1].z = 0;
                }
                matrix3_x3_normalize_rows(&m, output);
                G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
                G3_Identity();
                G3_MultMtx33(output);
                G3_MtxMode(GX_MTXMODE_POSITION);
                G3_LoadMtx43(&m);
                {
                    fx32 v = 1 << (model_file->scale_shift + MODEL_SCALE_SHIFT_BASE);
                    G3_Scale(v, v, v);
                }
                G3_StoreMtx(inner);
                inner++;
            } while (inner < part->count);
        }
        MI_SendGXCommandAsync(MODEL_GX_DMA_CHANNEL, part->dl, part->dl_size, 0, 0);
        MI_WaitDma(MODEL_GX_DMA_CHANNEL);
        i = i + 1;
        cnt = e->count;
    } while (i < cnt);
}

void ModelParts::render(Mat4x3* mat, const VecFx32* vec)
{
    g_model_render_scale = 1u << (model_file->scale_shift + MODEL_SCALE_SHIFT_BASE);
    if (!mat) {
        g_model_render_matrix = (void*)s_identity_matrix4_x3;
    } else {
        g_model_render_matrix = mat;
    }

    u32 i = 0;
    BMDBone* node = model_file->bones;
    if (i < model_file->num_bones) {
        do {
            if (node->flags & 1) {
                for (int inner = 0; inner < node->num_materials; inner++) {
                    u8 idx = node->material_ids[inner];
                    u32 hidden = ((materials[idx].flags >> 31)) & 1;
                    if (!hidden) {
                        bind_material(idx);
                        draw_billboard_display_list(node->display_list_ids[inner], mat, vec);
                    }
                }
            } else {
                for (int inner = 0; inner < node->num_materials; inner++) {
                    u8 idx = node->material_ids[inner];
                    if (!(materials[idx].flags & MODEL_MATERIAL_HIDDEN)) {
                        bind_material(idx);
                        draw_display_list(node->display_list_ids[inner], vec);
                    }
                }
            }
            i++;
            node++;
        } while (i < model_file->num_bones);
    }
}

u8 g_actor_info_table[0x90];
