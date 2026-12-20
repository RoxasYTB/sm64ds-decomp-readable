#include "game/game_common.h"
#include "engine/math/matrix_stack.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_dual_anim.h"
#include "engine/model/model_common.h"
#include "engine/model/model_shadow.h"
#include "engine/animation/frame_control.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_texture_srt.h"
#include "engine/model/model_material_anim.h"
#include "engine/heap/memory_api.h"
#include "engine/heap/heap_core.h"
#include "engine/animation/bone_anim_file.h"
#include "nitro/fx/fx_coprocessor.h"

struct Model;
struct MatAnimData;

extern Mat4x3 g_view_mtx;
extern "C" int bmd_get_transform_buffer_size(void* file);
#include "engine/model/model_draw_state.h"

#define EXTMODEL_MATFLAG_FOG    0x8000
#define EXTMODEL_MATFLAG_HIDDEN 0x80000000
#define EXTMODEL_POLYID_MASK    0xff

ModelParts* get_common_model_components(BMDFile* file);
extern "C" {
void* load_file(int ov0_id);
}

extern "C" void deallocate(void* ptr);

extern int g_stage_resources_ready;
u32 trim_model_file(void* ptr);

extern "C" void model_components_set_bone_animation(int obj, int ix, BCAFile* a, int b);

extern "C" int bmd_get_blend_buffer_size(void* file);

void model_set_blend_buffer(int* data, int buf);

extern u8 s_shadow_models_rendered;

extern BMDFile g_shadow_cube_model;
extern BMDFile g_shadow_cylinder_model;
struct CommonModelData {
    BMDFile* file;
    ModelParts* components;
    void* buffer;
};

dExtShadowModel_c* s_shadow_model_list;
int s_num_common_model_data;
int g_load_textures_on_register = 1;
#pragma cplusplus off
struct CommonModelData s_common_model_data_arr[100];
#pragma cplusplus on

dExtModel_c::dExtModel_c()
    : model_file(0)
{ }

dExtModel_c::~dExtModel_c()
{
    if (model_file != 0) {
        deallocate(model_file);
    }
}

u32 trim_model_file(void* ptr)
{
    if (!ptr)
        return 0;
    HeapBase* heap = Memory::default_heap_ptr;
    heap->do_size_of(ptr);
    u32 new_size = model_file_get_kept_size(static_cast<const BMDFile*>(ptr));
    return heap->reallocate(ptr, new_size);
}

int dExtModel_c::set_loaded_file(BMDFile* file, int c, int d)
{
    int ret;
    if (!file)
        return 0;
    dExtSimpleModel_c::update_file_offsets(*file);
    ret = do_set_file((char*)file, c, d);
    if (ret)
        trim_model_file(file);
    return ret;
}

int dExtModel_c::set_file(BMDFile* file, int a, int b)
{
    return do_set_file((char*)file, a, b);
}

void dExtSimpleModel_c::load_and_set_file(u16 ov0_id, int a, int b)
{
    BMDFile* file = (BMDFile*)::load_file(ov0_id);
    model_file = file;
    set_loaded_file(file, a, b);
}

void* dExtSimpleModel_c::add_to_common_model_data_arr(BMDFile& file)
{
    CommonModelData* cursor = s_common_model_data_arr;
    int ix = 0;
    int num_items = s_num_common_model_data;
    while (ix < num_items) {
        if (&file == cursor->file)
            return cursor;
        ix++;
        cursor++;
    }
    cursor->file = &file;
    cursor->components = 0;
    cursor->buffer = 0;
    s_num_common_model_data = s_num_common_model_data + 1;
    if (g_load_textures_on_register == 0)
        return cursor;
    load_tex_and_pal(file);
    return cursor;
}

ModelParts* get_common_model_components(BMDFile* file)
{
    CommonModelData* e;
    void* b;

    e = (CommonModelData*)dExtSimpleModel_c::add_to_common_model_data_arr(*file);
    if (e->components == 0) {
        e->components = (ModelParts*)::operator new(sizeof(ModelParts));
        if (e->components == 0)
            return 0;
        e->buffer = ::operator new[](bmd_get_transform_buffer_size(file));
        b = e->buffer;
        if (b == 0) {
            ::operator delete(e->components);
            e->components = 0;
            return 0;
        }
        ((LiveModel*)e->components)->build_from_bmd((BmdFileView*)file, (LiveMaterial*)b);
    }
    return e->components;
}

extern "C" void clean_common_model_data_arr(void)
{
    CommonModelData* e = s_common_model_data_arr;
    int ix = 0;

    if (s_num_common_model_data > 0) {
        do {
            if (e->buffer)
                ::operator delete[](e->buffer);
            if (e->components)
                ::operator delete(e->components);
            ix++;
            e++;
        } while (ix < s_num_common_model_data);
    }

    s_num_common_model_data = 0;
    g_stage_resources_ready = 0;
}

dExtSimpleModel_c::dExtSimpleModel_c()
    : transforms_buf(0)
{
    mat4x3 = g_identity_matrix4x3;
}

dExtSimpleModel_c::~dExtSimpleModel_c()
{
    if (transforms_buf)
        ::operator delete[](transforms_buf);
}

void dExtSimpleModel_c::update_verts()
{
    data.update_verts_using_bones();
}

int dExtSimpleModel_c::do_set_file(char* file_, int a, int b)
{
    BMDFile* file = (BMDFile*)file_;
    void* buffer;
    add_to_common_model_data_arr(*file);
    transforms_buf = ::operator new[](bmd_get_transform_buffer_size(file));
    buffer = transforms_buf;
    if (buffer == 0)
        return 0;
    ((LiveModel*)&data)->build_from_bmd((BmdFileView*)file, (LiveMaterial*)buffer);
    data.update_verts_using_bones();
    if (a != 0)
        set_material_flags(EXTMODEL_MATFLAG_FOG);
    if (b < 0)
        return 1;
    set_polygon_id(b & EXTMODEL_POLYID_MASK);
    return 1;
}

void dExtSimpleModel_c::pose_from_root(Mat4x3& mat)
{
    *data.transforms = mat;
    data.compose_bone_tree(data.model_file->bones);
}

void dExtSimpleModel_c::render(const VecFx32* scale)
{
    Mat4x3 model_view;
    MTX_Concat43(&mat4x3, &g_view_mtx, &model_view);
    data.render(&model_view, scale);
}

void dExtSimpleModel_c::set_material_flags(u32 mask)
{
    u32 count = data.model_file->num_materials;
    BMDMaterial* cursor = data.materials;
    u32 ix;
    for (ix = 0; ix < count; ix++) {
        cursor->flags |= mask;
        cursor++;
    }
}

void dExtSimpleModel_c::clear_material_flags(u32 mask)
{
    BMDFile* file = data.model_file;
    unsigned int num_items = file->num_materials;
    BMDMaterial* q = data.materials;

    for (unsigned int ix = 0; ix < num_items; ix++) {
        unsigned int nmask = ~mask;
        q->flags &= nmask;
        q++;
    }
}

void dExtSimpleModel_c::set_polygon_id(int id)
{
    data.set_polygon_id(id);
}

void dExtSimpleModel_c::set_material_polygon_id_at(int id, int index)
{
    data.set_material_polygon_id(id, index);
}

void dExtModel_c::apply_opacity(u32 opacity, u32)
{
    static_cast<dExtSimpleModel_c*>(this)->data.set_alpha(opacity);
}

void dExtSimpleModel_c::set_polygon_mode(int mode)
{
    data.set_polygon_mode(mode);
}

void dExtSimpleModel_c::hide_material(int bone_id, int list_idx)
{
    BMDFile* file = data.model_file;
    BMDMaterial* mats = data.materials;
    u8* ids = file->bones[bone_id].material_ids;
    mats[ids[list_idx]].flags |= EXTMODEL_MATFLAG_HIDDEN;
}

void dExtSimpleModel_c::show_material(int bone_id, int list_idx)
{
    BMDFile* file = data.model_file;
    BMDMaterial* mats = data.materials;
    u8* ids = file->bones[bone_id].material_ids;
    mats[ids[list_idx]].flags &= ~EXTMODEL_MATFLAG_HIDDEN;
}

void dExtSimpleModel_c::set_diffuse_color(int color)
{
    data.set_diffuse(color);
}

void dExtSimpleModel_c::set_ambient_color(int color)
{
    data.set_ambient(color);
}

void dExtSimpleModel_c::set_emission_color(int color)
{
    data.set_emission(color);
}

void dExtSimpleModel_c::set_material_emission_color(int index, unsigned int value)
{
    data.set_material_emission(value, index);
}

dExtAnmModel_c::dExtAnmModel_c()
{
    file = 0;
}

dExtAnmModel_c::~dExtAnmModel_c()
{ }

void dExtAnmModel_c::update_verts()
{
    s32 frame = curr_frame;
    data.update_bones(file, (u32)(frame << 4) >> 16);
    data.update_verts_using_bones();
}

void dExtAnmModel_c::pose_from_root(Mat4x3& mat)
{
    s32 frame = curr_frame;
    data.update_bones(file, (u32)(frame << 4) >> 16);
    dExtSimpleModel_c::pose_from_root(mat);
}

void dExtAnmModel_c::render(const VecFx32* scale)
{
    update_verts();
    dExtSimpleModel_c::render(scale);
}

void dExtAnmModel_c::render_from_root(u32 mat, const FxVec3* scale)
{
    pose_from_root(*(Mat4x3*)mat);
    dExtSimpleModel_c::render(scale);
}

void dExtAnmModel_c::update_bones_only()
{
    s32 frame = curr_frame;
    data.update_bones(file, (u32)(frame << 4) >> 16);
}

void dExtAnmModel_c::set_anim(BCAFile* anim_file, int flags, fx32 speed, u16 start_frame)
{
    if (anim_file == file) {
        set_flags(flags);
        this->speed = speed;
    } else {
        file = anim_file;
        static_cast<dExtFrameCtrl_c&>(*this).set_animation(anim_file->num_frames, flags, speed, start_frame);
    }
}

void dExtAnmModel_c::copy_state_from(const dExtAnmModel_c& src, char* new_file)
{
    dExtFrameCtrl_c::copy_state_from(src);
    if (new_file != 0)
        file = (BCAFile*)new_file;
    else
        file = src.file;
}

dExtBlendAnmModel_c::dExtBlendAnmModel_c()
    : blend_weight(0x1000)
    , m_blend_buffer(0)
{ }

dExtBlendAnmModel_c::~dExtBlendAnmModel_c()
{
    if (m_blend_buffer)
        ::operator delete[](m_blend_buffer);
}

int dExtBlendAnmModel_c::do_set_file(char* file, int a, int b)
{
    char* f = file;
    int r = dExtSimpleModel_c::do_set_file(file, a, b);
    if (r == 0)
        return 0;
    return init_blend_buffer(f);
}

int dExtBlendAnmModel_c::init_blend_buffer(char* file)
{
    m_blend_buffer = ::operator new[](bmd_get_blend_buffer_size(file));
    void* cursor = m_blend_buffer;
    if (cursor == 0)
        return 0;
    model_set_blend_buffer((int*)&data, (int)cursor);
    return 1;
}

void dExtBlendAnmModel_c::update_verts()
{
    s32 frame = curr_frame;
    data.update_bones(file, (u32)(frame << 4) >> 16);
    if (blend_weight < FX32_ONE) {
        data.blend_bones(blend_weight);
    } else {
        data.update_verts_using_bones();
    }
}

void dExtBlendAnmModel_c::pose_from_root(Mat4x3& mat)
{
    s32 frame = curr_frame;
    data.update_bones(file, (u32)(frame << 4) >> 16);
    if (blend_weight < FX32_ONE) {
        data.blend_bones(blend_weight);
    } else {
        dExtSimpleModel_c::pose_from_root(mat);
    }
}

void dExtBlendAnmModel_c::render(const VecFx32* scale)
{
    update_verts();
    dExtSimpleModel_c::render(scale);
}

void dExtBlendAnmModel_c::render_from_root(u32 mat, const FxVec3* scale)
{
    pose_from_root(*(Mat4x3*)mat);
    dExtSimpleModel_c::render(scale);
}

void dExtBlendAnmModel_c::advance()
{
    dExtFrameCtrl_c::advance();
    if (blend_weight < FX32_ONE) {
        blend_weight += blend_step;
    }
}

void dExtBlendAnmModel_c::set_anim(
        BCAFile& anim_file, int num_blend_frames, int flags, fx32 speed, u16 start_frame
)
{
    if (&anim_file == file) {
        set_flags(flags);
        this->speed = speed;
    } else {
        file = &anim_file;
        static_cast<dExtFrameCtrl_c&>(*this).set_animation(anim_file.num_frames, flags, speed, start_frame);
        if (num_blend_frames <= 0) {
            blend_weight = FX32_ONE;
        } else {
            blend_weight = 0;
            blend_step = FX_Div(FX32_ONE, (num_blend_frames + 1) << 12);
        }
    }
}

dExtAnm2Model_c::dExtAnm2Model_c()
    : other_file(0)
{ }

dExtAnm2Model_c::~dExtAnm2Model_c()
{ }

void dExtAnm2Model_c::set_other_anim(BCAFile* anim_file, int flags, fx32 speed, u16 start_frame)
{
    if (anim_file == other_file) {
        other_anim.set_flags(flags);
        other_anim.speed = speed;
    } else {
        other_file = anim_file;
        other_anim.set_animation(anim_file->num_frames, flags, speed, start_frame);
    }
}

void dExtAnm2Model_c::pose_bone_from_other_anim(int bone)
{
    s32 frame = other_anim.curr_frame;
    model_components_set_bone_animation((int)&data, bone, other_file, (u32)(frame << 4) >> 16);
}

void dExtAnm2Model_c::release_bone_to_main_anim(int bone)
{
    model_components_set_bone_animation((int)&data, bone, 0, 0);
}

void dExtAnm2Model_c::copy_state_from(const dExtAnm2Model_c& src, char* new_file, BCAFile* new_other_file)
{
    dExtAnmModel_c::copy_state_from(src, new_file);
    other_anim.copy_state_from(src);
    if (new_other_file)
        other_file = new_other_file;
    else
        other_file = src.other_file;
}

dExtCommonModel_c::dExtCommonModel_c()
    : data(0)
{
    mat4x3 = g_identity_matrix4x3;
}

dExtCommonModel_c::~dExtCommonModel_c()
{ }

int dExtCommonModel_c::do_set_file(char* file, int a, int b)
{
    data = get_common_model_components((BMDFile*)file);
    if (data == 0)
        return 0;
    data->update_verts_using_bones();
    if (a != 0)
        set_material_flags(EXTMODEL_MATFLAG_FOG);
    if (b < 0)
        return 1;
    set_polygon_id(b & EXTMODEL_POLYID_MASK);
    return 1;
}

void dExtCommonModel_c::render(const VecFx32* scale)
{
    Mat4x3 model_view;
    MTX_Concat43(&mat4x3, &g_view_mtx, &model_view);
    data->render(&model_view, scale);
}

void dExtCommonModel_c::set_material_flags(u32 flags)
{
    BMDFile* file = data->model_file;
    u32 num_items = file->num_materials;
    BMDMaterial* cursor = data->materials;
    u32 ix;

    for (ix = 0; ix < num_items; ix++) {
        cursor->flags |= flags;
        cursor++;
    }
}

void dExtCommonModel_c::set_polygon_id(u32 id)
{
    data->set_polygon_id(id);
}

dExtShadowModel_c::dExtShadowModel_c()
    : mat(0)
    , prev(0)
    , next(0)
{ }

dExtShadowModel_c::~dExtShadowModel_c()
{
    if (prev)
        prev->next = next;
    else if (s_shadow_model_list == this)
        s_shadow_model_list = next;

    if (next)
        next->prev = prev;

    prev = 0;
    next = 0;
}

int dExtShadowModel_c::do_set_file(char* file, int a, int b)
{
    data = get_common_model_components((BMDFile*)file);
    if (data == 0)
        return 0;
    data->update_verts_using_bones();
    if (a != 0) {
        BMDFile* mf = data->model_file;
        u32 num_items = mf->num_materials;
        BMDMaterial* mat = data->materials;
        u32 ix;
        for (ix = 0; ix < num_items; ix++) {
            mat->flags |= EXTMODEL_MATFLAG_FOG;
            mat++;
        }
    }
    return 1;
}

int dExtShadowModel_c::init_cuboid()
{
    return set_file(&g_shadow_cube_model, 1, -1);
}

int dExtShadowModel_c::init_cylinder()
{
    return set_file(&g_shadow_cylinder_model, 1, -1);
}

void dExtShadowModel_c::init_model(Mat4x3* m, fx32 sx, fx32 sy, fx32 sz, u8 opacity)
{
    mat = m;
    scale.x = sx;
    scale.y = sy;
    scale.z = sz;
    this->opacity = opacity;
    if (s_shadow_models_rendered)
        return;
    next = s_shadow_model_list;
    if (s_shadow_model_list)
        s_shadow_model_list->prev = this;
    s_shadow_model_list = this;
}

void dExtShadowModel_c::clean_all()
{
    if (s_shadow_model_list) {
        do {
            dExtShadowModel_c* nx = s_shadow_model_list->next;
            if (nx)
                nx->prev = 0;

            s_shadow_model_list->next = 0;
            s_shadow_model_list = nx;
        } while (s_shadow_model_list);
    }
    s_shadow_models_rendered = 0;
}

void dExtShadowModel_c::render_all()
{
    dExtShadowModel_c* node = s_shadow_model_list;
    if (node) {
        do {
            ModelParts* model = node->data;
            MTX_Scale43_Veneer(&g_scratch_mtx, node->scale.x, node->scale.y, node->scale.z);
            MTX_Concat43(&g_scratch_mtx, node->mat, &g_scratch_mtx);
            g_scratch_mtx.t.y += FX32_CONST(2);
            MTX_Concat43(&g_scratch_mtx, &g_view_mtx, &g_scratch_mtx);
            model->set_shadow_mask(node->opacity);
            model->render(&g_scratch_mtx, 0);
            model->set_shadow_draw(node->opacity, 1);
            model->render(&g_scratch_mtx, 0);
            node = node->next;
        } while (node);
    }
    s_shadow_models_rendered = 1;
}

dExtFrameCtrl_c::dExtFrameCtrl_c()
{
    curr_frame = 0;
    speed = FX32_ONE;
}

dExtFrameCtrl_c::~dExtFrameCtrl_c()
{ }

void dExtFrameCtrl_c::advance()
{
    u32 f = num_frames_and_flags;
    s32 len = f & ~ANIM_FLAG_MASK;
    if ((f & ANIM_FLAG_MASK) == 0) {
        curr_frame = (curr_frame + speed + len) % len;
    } else {
        curr_frame += speed;
        if (curr_frame < 0) {
            curr_frame = 0;
        } else if (curr_frame >= len) {
            curr_frame = len - 1;
        }
    }
}

void dExtFrameCtrl_c::set_animation(u16 num_frames, int flags, fx32 speed, u16 start_frame)
{
    num_frames_and_flags = flags | (num_frames << 12);
    curr_frame = start_frame << 12;
    this->speed = speed;
}

u32 dExtFrameCtrl_c::get_frame_count() const
{
    u32 v = num_frames_and_flags;
    return ((v & ANIM_FRAME_COUNT_MASK) << 4) >> 16;
}

void dExtFrameCtrl_c::set_flags(int flags)
{
    num_frames_and_flags = (num_frames_and_flags & ANIM_FRAME_COUNT_MASK) | flags;
}

int dExtFrameCtrl_c::get_flags()
{
    return num_frames_and_flags & ANIM_FLAG_MASK;
}

int dExtFrameCtrl_c::finished()
{
    u32 f = num_frames_and_flags;
    int cur = curr_frame;
    return cur >= (int)((f & ANIM_FRAME_COUNT_MASK) - 1);
}

bool dExtFrameCtrl_c::will_hit_frame(int frame) const
{
    s32 f = frame << 12;
    s32 next = curr_frame + speed;
    s32 number = num_frames_and_flags & ~ANIM_FLAG_MASK;

    if ((num_frames_and_flags & ANIM_FLAG_MASK) == 0) {
        if (next < 0) {
            next = (next + number) % number;
            if ((f >= 0 && f < curr_frame) || (next <= f && f < number))
                return true;
        } else if (next >= number) {
            next %= number;
            if ((curr_frame <= f && f < number) || f < next)
                return true;
        } else if (curr_frame <= next) {
            if (curr_frame <= f && f < next)
                return true;
        } else {
            if (next <= f && f < curr_frame)
                return true;
        }
    } else {
        if (next < 0)
            next = 0;
        if (next >= number)
            next = number - 1;

        if (curr_frame <= next) {
            if (f >= curr_frame && f < next)
                return true;
        } else if (f >= next && f < curr_frame)
            return true;
    }

    return false;
}

void dExtFrameCtrl_c::copy_state_from(const dExtFrameCtrl_c& anim)
{
    num_frames_and_flags = anim.num_frames_and_flags;
    curr_frame = anim.curr_frame;
    speed = anim.speed;
}

dExtAnmTexPat_c::dExtAnmTexPat_c()
{
    file = 0;
}

dExtAnmTexPat_c::~dExtAnmTexPat_c()
{ }

void dExtAnmTexPat_c::set_file(BTPFile& anim_file, int flags, fx32 speed, u16 start_frame)
{
    if (&anim_file == file) {
        set_flags(flags);
        this->speed = speed;
    } else {
        file = &anim_file;
        set_animation(anim_file.num_frames, flags, speed, start_frame);
    }
}

void dExtAnmTexPat_c::refresh_frame(ModelParts& model)
{
    btp_apply_frame(&model, file, (u16)((u32)curr_frame >> 12));
}

void dExtAnmTexPat_c::prepare(BMDFile& model, BTPFile& anim_file)
{
    btp_bind_to_model(&model, &anim_file);
}

dExtAnmTexSRT_c::dExtAnmTexSRT_c()
{
    file = 0;
}

dExtAnmTexSRT_c::~dExtAnmTexSRT_c()
{ }

void dExtAnmTexSRT_c::set_file(BTAFile& anim_file, int flags, fx32 speed, u16 start_frame)
{
    if (&anim_file == file) {
        set_flags(flags);
        this->speed = speed;
    } else {
        file = &anim_file;
        set_animation(anim_file.num_frames, flags, speed, start_frame);
    }
}

void dExtAnmTexSRT_c::refresh_frame(ModelParts& model)
{
    bta_apply_frame(&model, file, (u16)((u32)curr_frame >> 12));
}

void dExtAnmTexSRT_c::prepare(BMDFile& model, BTAFile& anim_file)
{
    bta_bind_to_model(&model, &anim_file);
}

dExtAnmMaterial_c::dExtAnmMaterial_c()
{
    file = 0;
}

dExtAnmMaterial_c::~dExtAnmMaterial_c()
{ }

void dExtAnmMaterial_c::set_file(BMAFile& anim_file, int flags, fx32 speed, u16 start_frame)
{
    if (&anim_file == file) {
        set_flags(flags);
        this->speed = speed;
    } else {
        file = &anim_file;
        set_animation(anim_file.num_frames, flags, speed, start_frame);
    }
}

void dExtAnmMaterial_c::refresh_frame(ModelParts& model)
{
    bma_apply_frame(&model, file, (u16)((u32)curr_frame >> 12));
}

void dExtAnmMaterial_c::prepare(BMDFile& model, BMAFile& anim_file)
{
    bma_bind_to_model(&model, &anim_file);
}
