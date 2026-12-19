#include "common.h"
#include "math/MtxStack.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmModel_c.h"
#include "dExtBlendAnmModel_c.h"
#include "dExtAnm2Model_c.h"
#include "dExtCommonModel_c.h"
#include "dExtShadowModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "dExtAnmTexPat_c.h"
#include "dExtAnmTexSRT_c.h"
#include "dExtAnmMaterial_c.h"
#include "Memory.h"
#include "Heap.h"
#include "BCA_File.h"
#include "nitro/fx/fx_cp.h"

struct Model;
struct MatAnimData;

extern Matrix4x3 gViewMtx;
extern "C" int BMD_GetTransformBufferSize(void *file);
#include "Dst.h"

#define EXTMODEL_MATFLAG_FOG    0x8000
#define EXTMODEL_MATFLAG_HIDDEN 0x80000000
#define EXTMODEL_POLYID_MASK    0xff

ModelComponents *GetCommonModelComponents(BMD_File *file);
extern "C" {
void *LoadFile(int ov0ID);

int ModelFile_GetKeptSize(void *ptr);
}

extern "C" void Deallocate(void *ptr);

extern int gStageResourcesReady;
u32 TrimModelFile(void *ptr);

extern "C" void ModelComponents_SetBoneAnimation(int obj, int i, BCA_File *a, int b);

extern "C" int BMD_GetBlendBufferSize(void *file);

void Model_SetBlendBuffer(int *data, int buf);

extern u8 sShadowModelsRendered;

extern BMD_File gShadowCubeModel;
extern BMD_File gShadowCylinderModel;
extern "C" {
void MTX_Scale43_Veneer(Matrix4x3 *m, fx32 sx, fx32 sy, fx32 sz);

void BTP_BindToModel(BMD_File *model, BTP_File *file);
void BTP_ApplyFrame(ModelComponents *model, BTP_File *file, unsigned int frame);
void BTA_BindToModel(BMD_File *model, BTA_File *file);
void BTA_ApplyFrame(ModelComponents *model, BTA_File *file, int frame);
void BMA_BindToModel(BMD_File *model, BMA_File *file);
void BMA_ApplyFrame(ModelComponents *model, BMA_File *file, unsigned short frame);
}

struct CommonModelData {
    BMD_File *file;
    ModelComponents *components;
    void *buffer;
};

dExtShadowModel_c *sShadowModelList;
int sNumCommonModelData;
int gLoadTexturesOnRegister = 1;
#pragma cplusplus off
struct CommonModelData sCommonModelDataArr[100];
#pragma cplusplus on

dExtModel_c::dExtModel_c() : modelFile(0) {}

dExtModel_c::~dExtModel_c() {
    if (modelFile != 0) {
        Deallocate(modelFile);
    }
}

u32 TrimModelFile(void *ptr) {
    if (!ptr)
        return 0;
    Heap *heap = Memory::defaultHeapPtr;
    heap->_Sizeof(ptr);
    u32 newSize = ModelFile_GetKeptSize(ptr);
    return heap->Reallocate(ptr, newSize);
}

int dExtModel_c::SetLoadedFile(BMD_File *file, int c, int d) {
    int ret;
    if (!file)
        return 0;
    dExtSimpleModel_c::UpdateFileOffsets(*file);
    ret = DoSetFile((char *)file, c, d);
    if (ret)
        TrimModelFile(file);
    return ret;
}

int dExtModel_c::SetFile(BMD_File *file, int a, int b) {
    return DoSetFile((char *)file, a, b);
}

void dExtSimpleModel_c::LoadAndSetFile(u16 ov0ID, int a, int b) {
    BMD_File *file = (BMD_File *)::LoadFile(ov0ID);
    modelFile = file;
    SetLoadedFile(file, a, b);
}

void *dExtSimpleModel_c::AddToCommonModelDataArr(BMD_File &file) {
    CommonModelData *p = sCommonModelDataArr;
    int i = 0;
    int n = sNumCommonModelData;
    while (i < n) {
        if (&file == p->file)
            return p;
        i++;
        p++;
    }
    p->file = &file;
    p->components = 0;
    p->buffer = 0;
    sNumCommonModelData = sNumCommonModelData + 1;
    if (gLoadTexturesOnRegister == 0)
        return p;
    LoadTexAndPal(file);
    return p;
}

ModelComponents *GetCommonModelComponents(BMD_File *file) {
    CommonModelData *e;
    void *b;

    e = (CommonModelData *)dExtSimpleModel_c::AddToCommonModelDataArr(*file);
    if (e->components == 0) {
        e->components = (ModelComponents *)::operator new(sizeof(ModelComponents));
        if (e->components == 0)
            return 0;
        e->buffer = ::operator new[](BMD_GetTransformBufferSize(file));
        b = e->buffer;
        if (b == 0) {
            ::operator delete(e->components);
            e->components = 0;
            return 0;
        }
        ((RuntimeModel *)e->components)->BuildFromBmd((Desc *)file, (ElemA *)b);
    }
    return e->components;
}

extern "C" void CleanCommonModelDataArr(void) {
    CommonModelData *e = sCommonModelDataArr;
    int i = 0;

    if (sNumCommonModelData > 0) {
        do {
            if (e->buffer)
                ::operator delete[](e->buffer);
            if (e->components)
                ::operator delete(e->components);
            i++;
            e++;
        } while (i < sNumCommonModelData);
    }

    sNumCommonModelData = 0;
    gStageResourcesReady = 0;
}

dExtSimpleModel_c::dExtSimpleModel_c() : transformsBuf(0) {
    mat4x3 = IDENTITY_MATRIX4X3;
}

dExtSimpleModel_c::~dExtSimpleModel_c() {
    if (transformsBuf)
        ::operator delete[](transformsBuf);
}

void dExtSimpleModel_c::UpdateVerts() {
    data.UpdateVertsUsingBones();
}

int dExtSimpleModel_c::DoSetFile(char *file_, int a, int b) {
    BMD_File *file = (BMD_File *)file_;
    void *buffer;
    AddToCommonModelDataArr(*file);
    transformsBuf = ::operator new[](BMD_GetTransformBufferSize(file));
    buffer = transformsBuf;
    if (buffer == 0)
        return 0;
    ((RuntimeModel *)&data)->BuildFromBmd((Desc *)file, (ElemA *)buffer);
    data.UpdateVertsUsingBones();
    if (a != 0)
        SetMaterialFlags(EXTMODEL_MATFLAG_FOG);
    if (b < 0)
        return 1;
    SetPolygonID(b & EXTMODEL_POLYID_MASK);
    return 1;
}

void dExtSimpleModel_c::Virtual10(Matrix4x3 &mat) {
    *data.transforms = mat;
    data.ComposeBoneTree(data.modelFile->bones);
}

void dExtSimpleModel_c::Render(const VecFx32 *scale) {
    Matrix4x3 modelView;
    MTX_Concat43(&mat4x3, &gViewMtx, &modelView);
    data.Render(&modelView, scale);
}

void dExtSimpleModel_c::SetMaterialFlags(u32 mask) {
    u32 count = data.modelFile->numMaterials;
    BMD_Material *p = data.materials;
    u32 i;
    for (i = 0; i < count; i++) {
        p->flags |= mask;
        p++;
    }
}

void dExtSimpleModel_c::ClearMaterialFlags(u32 mask) {
    BMD_File *file = data.modelFile;
    unsigned int n = file->numMaterials;
    BMD_Material *q = data.materials;

    for (unsigned int i = 0; i < n; i++) {
        unsigned int nmask = ~mask;
        q->flags &= nmask;
        q++;
    }
}

void dExtSimpleModel_c::SetPolygonID(int id) {
    data.SetPolygonID(id);
}

void dExtSimpleModel_c::SetMaterialPolygonIdAt(int id, int index) {
    data.SetMaterialPolygonID(id, index);
}

void dExtModel_c::ApplyOpacity(u32 opacity, u32) {
    static_cast<dExtSimpleModel_c *>(this)->data.SetAlpha(opacity);
}

void dExtSimpleModel_c::SetPolygonMode(int mode) {
    data.SetPolygonMode(mode);
}

void dExtSimpleModel_c::HideMaterial(int boneID, int listIdx) {
    BMD_File *file = data.modelFile;
    BMD_Material *mats = data.materials;
    u8 *ids = file->bones[boneID].materialIds;
    mats[ids[listIdx]].flags |= EXTMODEL_MATFLAG_HIDDEN;
}

void dExtSimpleModel_c::ShowMaterial(int boneID, int listIdx) {
    BMD_File *file = data.modelFile;
    BMD_Material *mats = data.materials;
    u8 *ids = file->bones[boneID].materialIds;
    mats[ids[listIdx]].flags &= ~EXTMODEL_MATFLAG_HIDDEN;
}

void dExtSimpleModel_c::SetDiffuseColor(int color) {
    data.SetDiffuse(color);
}

void dExtSimpleModel_c::SetAmbientColor(int color) {
    data.SetAmbient(color);
}

void dExtSimpleModel_c::SetEmissionColor(int color) {
    data.SetEmission(color);
}

void dExtSimpleModel_c::SetMaterialEmissionColor(int index, unsigned int value) {
    data.SetMaterialEmission(value, index);
}

dExtAnmModel_c::dExtAnmModel_c() {
    file = 0;
}

dExtAnmModel_c::~dExtAnmModel_c() {}

void dExtAnmModel_c::UpdateVerts() {
    s32 frame = currFrame;
    data.UpdateBones(file, (u32)(frame << 4) >> 16);
    data.UpdateVertsUsingBones();
}

void dExtAnmModel_c::Virtual10(Matrix4x3 &mat) {
    s32 frame = currFrame;
    data.UpdateBones(file, (u32)(frame << 4) >> 16);
    dExtSimpleModel_c::Virtual10(mat);
}

void dExtAnmModel_c::Render(const VecFx32 *scale) {
    UpdateVerts();
    dExtSimpleModel_c::Render(scale);
}

void dExtAnmModel_c::Virtual18(u32 mat, const Vector3 *scale) {
    Virtual10(*(Matrix4x3 *)mat);
    dExtSimpleModel_c::Render(scale);
}

void dExtAnmModel_c::UpdateBonesOnly() {
    s32 frame = currFrame;
    data.UpdateBones(file, (u32)(frame << 4) >> 16);
}

void dExtAnmModel_c::SetAnim(BCA_File *animFile, int flags, fx32 speed, u16 startFrame) {
    if (animFile == file) {
        SetFlags(flags);
        this->speed = speed;
    } else {
        file = animFile;
        static_cast<dExtFrameCtrl_c &>(*this).SetAnimation(animFile->numFrames, flags, speed,
                                                           startFrame);
    }
}

void dExtAnmModel_c::Copy(const dExtAnmModel_c &src, char *newFile) {
    dExtFrameCtrl_c::Copy(src);
    if (newFile != 0)
        file = (BCA_File *)newFile;
    else
        file = src.file;
}

dExtBlendAnmModel_c::dExtBlendAnmModel_c() : blendWeight(0x1000), mBlendBuffer(0) {}

dExtBlendAnmModel_c::~dExtBlendAnmModel_c() {
    if (mBlendBuffer)
        ::operator delete[](mBlendBuffer);
}

int dExtBlendAnmModel_c::DoSetFile(char *file, int a, int b) {
    char *f = file;
    int r = dExtSimpleModel_c::DoSetFile(file, a, b);
    if (r == 0)
        return 0;
    return InitBlendBuffer(f);
}

int dExtBlendAnmModel_c::InitBlendBuffer(char *file) {
    mBlendBuffer = ::operator new[](BMD_GetBlendBufferSize(file));
    void *p = mBlendBuffer;
    if (p == 0)
        return 0;
    Model_SetBlendBuffer((int *)&data, (int)p);
    return 1;
}

void dExtBlendAnmModel_c::UpdateVerts() {
    s32 frame = currFrame;
    data.UpdateBones(file, (u32)(frame << 4) >> 16);
    if (blendWeight < FX32_ONE) {
        data.BlendBones(blendWeight);
    } else {
        data.UpdateVertsUsingBones();
    }
}

void dExtBlendAnmModel_c::Virtual10(Matrix4x3 &mat) {
    s32 frame = currFrame;
    data.UpdateBones(file, (u32)(frame << 4) >> 16);
    if (blendWeight < FX32_ONE) {
        data.BlendBones(blendWeight);
    } else {
        dExtSimpleModel_c::Virtual10(mat);
    }
}

void dExtBlendAnmModel_c::Render(const VecFx32 *scale) {
    UpdateVerts();
    dExtSimpleModel_c::Render(scale);
}

void dExtBlendAnmModel_c::Virtual18(u32 mat, const Vector3 *scale) {
    Virtual10(*(Matrix4x3 *)mat);
    dExtSimpleModel_c::Render(scale);
}

void dExtBlendAnmModel_c::Advance() {
    dExtFrameCtrl_c::Advance();
    if (blendWeight < FX32_ONE) {
        blendWeight += blendStep;
    }
}

void dExtBlendAnmModel_c::SetAnim(BCA_File &animFile, int numBlendFrames, int flags, fx32 speed,
                                  u16 startFrame) {
    if (&animFile == file) {
        SetFlags(flags);
        this->speed = speed;
    } else {
        file = &animFile;
        static_cast<dExtFrameCtrl_c &>(*this).SetAnimation(animFile.numFrames, flags, speed,
                                                           startFrame);
        if (numBlendFrames <= 0) {
            blendWeight = FX32_ONE;
        } else {
            blendWeight = 0;
            blendStep = FX_Div(FX32_ONE, (numBlendFrames + 1) << 12);
        }
    }
}

dExtAnm2Model_c::dExtAnm2Model_c() : otherFile(0) {}

dExtAnm2Model_c::~dExtAnm2Model_c() {}

void dExtAnm2Model_c::SetOtherAnim(BCA_File *animFile, int flags, fx32 speed, u16 startFrame) {
    if (animFile == otherFile) {
        otherAnim.SetFlags(flags);
        otherAnim.speed = speed;
    } else {
        otherFile = animFile;
        otherAnim.SetAnimation(animFile->numFrames, flags, speed, startFrame);
    }
}

void dExtAnm2Model_c::PoseBoneFromOtherAnim(int bone) {
    s32 frame = otherAnim.currFrame;
    ModelComponents_SetBoneAnimation((int)&data, bone, otherFile, (u32)(frame << 4) >> 16);
}

void dExtAnm2Model_c::ReleaseBoneToMainAnim(int bone) {
    ModelComponents_SetBoneAnimation((int)&data, bone, 0, 0);
}

void dExtAnm2Model_c::Copy(const dExtAnm2Model_c &src, char *newFile, BCA_File *newOtherFile) {
    dExtAnmModel_c::Copy(src, newFile);
    otherAnim.Copy(src);
    if (newOtherFile)
        otherFile = newOtherFile;
    else
        otherFile = src.otherFile;
}

dExtCommonModel_c::dExtCommonModel_c() : data(0) {
    mat4x3 = IDENTITY_MATRIX4X3;
}

dExtCommonModel_c::~dExtCommonModel_c() {}

int dExtCommonModel_c::DoSetFile(char *file, int a, int b) {
    data = GetCommonModelComponents((BMD_File *)file);
    if (data == 0)
        return 0;
    data->UpdateVertsUsingBones();
    if (a != 0)
        SetMaterialFlags(EXTMODEL_MATFLAG_FOG);
    if (b < 0)
        return 1;
    SetPolygonID(b & EXTMODEL_POLYID_MASK);
    return 1;
}

void dExtCommonModel_c::Render(const VecFx32 *scale) {
    Matrix4x3 modelView;
    MTX_Concat43(&mat4x3, &gViewMtx, &modelView);
    data->Render(&modelView, scale);
}

void dExtCommonModel_c::SetMaterialFlags(u32 flags) {
    BMD_File *file = data->modelFile;
    u32 n = file->numMaterials;
    BMD_Material *p = data->materials;
    u32 i;

    for (i = 0; i < n; i++) {
        p->flags |= flags;
        p++;
    }
}

void dExtCommonModel_c::SetPolygonID(u32 id) {
    data->SetPolygonID(id);
}

dExtShadowModel_c::dExtShadowModel_c() : mat(0), prev(0), next(0) {}

dExtShadowModel_c::~dExtShadowModel_c() {
    if (prev)
        prev->next = next;
    else if (sShadowModelList == this)
        sShadowModelList = next;

    if (next)
        next->prev = prev;

    prev = 0;
    next = 0;
}

int dExtShadowModel_c::DoSetFile(char *file, int a, int b) {
    data = GetCommonModelComponents((BMD_File *)file);
    if (data == 0)
        return 0;
    data->UpdateVertsUsingBones();
    if (a != 0) {
        BMD_File *mf = data->modelFile;
        u32 n = mf->numMaterials;
        BMD_Material *mat = data->materials;
        u32 i;
        for (i = 0; i < n; i++) {
            mat->flags |= EXTMODEL_MATFLAG_FOG;
            mat++;
        }
    }
    return 1;
}

int dExtShadowModel_c::InitCuboid() {
    return SetFile(&gShadowCubeModel, 1, -1);
}

int dExtShadowModel_c::InitCylinder() {
    return SetFile(&gShadowCylinderModel, 1, -1);
}

void dExtShadowModel_c::InitModel(Matrix4x3 *m, fx32 sx, fx32 sy, fx32 sz, u8 opacity) {
    mat = m;
    scale.x = sx;
    scale.y = sy;
    scale.z = sz;
    this->opacity = opacity;
    if (sShadowModelsRendered)
        return;
    next = sShadowModelList;
    if (sShadowModelList)
        sShadowModelList->prev = this;
    sShadowModelList = this;
}

void dExtShadowModel_c::CleanAll() {
    if (sShadowModelList) {
        do {
            dExtShadowModel_c *nx = sShadowModelList->next;
            if (nx)
                nx->prev = 0;

            sShadowModelList->next = 0;
            sShadowModelList = nx;
        } while (sShadowModelList);
    }
    sShadowModelsRendered = 0;
}

void dExtShadowModel_c::RenderAll() {
    dExtShadowModel_c *node = sShadowModelList;
    if (node) {
        do {
            ModelComponents *model = node->data;
            MTX_Scale43_Veneer(&gScratchMtx, node->scale.x, node->scale.y, node->scale.z);
            MTX_Concat43(&gScratchMtx, node->mat, &gScratchMtx);
            gScratchMtx.t.y += FX32_CONST(2);
            MTX_Concat43(&gScratchMtx, &gViewMtx, &gScratchMtx);
            model->SetShadowMask(node->opacity);
            model->Render(&gScratchMtx, 0);
            model->SetShadowDraw(node->opacity, 1);
            model->Render(&gScratchMtx, 0);
            node = node->next;
        } while (node);
    }
    sShadowModelsRendered = 1;
}

dExtFrameCtrl_c::dExtFrameCtrl_c() {
    currFrame = 0;
    speed = FX32_ONE;
}

dExtFrameCtrl_c::~dExtFrameCtrl_c() {}

void dExtFrameCtrl_c::Advance() {
    u32 f = numFramesAndFlags;
    s32 len = f & ~ANIM_FLAG_MASK;
    if ((f & ANIM_FLAG_MASK) == 0) {
        currFrame = (currFrame + speed + len) % len;
    } else {
        currFrame += speed;
        if (currFrame < 0) {
            currFrame = 0;
        } else if (currFrame >= len) {
            currFrame = len - 1;
        }
    }
}

void dExtFrameCtrl_c::SetAnimation(u16 numFrames, int flags, fx32 speed, u16 startFrame) {
    numFramesAndFlags = flags | (numFrames << 12);
    currFrame = startFrame << 12;
    this->speed = speed;
}

u32 dExtFrameCtrl_c::GetFrameCount() const {
    u32 v = numFramesAndFlags;
    return ((v & ANIM_FRAME_COUNT_MASK) << 4) >> 16;
}

void dExtFrameCtrl_c::SetFlags(int flags) {
    numFramesAndFlags = (numFramesAndFlags & ANIM_FRAME_COUNT_MASK) | flags;
}

int dExtFrameCtrl_c::GetFlags() {
    return numFramesAndFlags & ANIM_FLAG_MASK;
}

int dExtFrameCtrl_c::Finished() {
    u32 f = numFramesAndFlags;
    int cur = currFrame;
    return cur >= (int)((f & ANIM_FRAME_COUNT_MASK) - 1);
}

bool dExtFrameCtrl_c::WillHitFrame(int frame) const {
    s32 f = frame << 12;
    s32 next = currFrame + speed;
    s32 num = numFramesAndFlags & ~ANIM_FLAG_MASK;

    if ((numFramesAndFlags & ANIM_FLAG_MASK) == 0) {
        if (next < 0) {
            next = (next + num) % num;
            if ((f >= 0 && f < currFrame) || (next <= f && f < num))
                return true;
        } else if (next >= num) {
            next %= num;
            if ((currFrame <= f && f < num) || f < next)
                return true;
        } else if (currFrame <= next) {
            if (currFrame <= f && f < next)
                return true;
        } else {
            if (next <= f && f < currFrame)
                return true;
        }
    } else {
        if (next < 0)
            next = 0;
        if (next >= num)
            next = num - 1;

        if (currFrame <= next) {
            if (f >= currFrame && f < next)
                return true;
        } else if (f >= next && f < currFrame)
            return true;
    }

    return false;
}

void dExtFrameCtrl_c::Copy(const dExtFrameCtrl_c &anim) {
    numFramesAndFlags = anim.numFramesAndFlags;
    currFrame = anim.currFrame;
    speed = anim.speed;
}

dExtAnmTexPat_c::dExtAnmTexPat_c() {
    file = 0;
}

dExtAnmTexPat_c::~dExtAnmTexPat_c() {}

void dExtAnmTexPat_c::SetFile(BTP_File &animFile, int flags, fx32 speed, u16 startFrame) {
    if (&animFile == file) {
        SetFlags(flags);
        this->speed = speed;
    } else {
        file = &animFile;
        SetAnimation(animFile.numFrames, flags, speed, startFrame);
    }
}

void dExtAnmTexPat_c::Update(ModelComponents &model) {
    BTP_ApplyFrame(&model, file, (u16)((u32)currFrame >> 12));
}

void dExtAnmTexPat_c::Prepare(BMD_File &model, BTP_File &animFile) {
    BTP_BindToModel(&model, &animFile);
}

dExtAnmTexSRT_c::dExtAnmTexSRT_c() {
    file = 0;
}

dExtAnmTexSRT_c::~dExtAnmTexSRT_c() {}

void dExtAnmTexSRT_c::SetFile(BTA_File &animFile, int flags, fx32 speed, u16 startFrame) {
    if (&animFile == file) {
        SetFlags(flags);
        this->speed = speed;
    } else {
        file = &animFile;
        SetAnimation(animFile.numFrames, flags, speed, startFrame);
    }
}

void dExtAnmTexSRT_c::Update(ModelComponents &model) {
    BTA_ApplyFrame(&model, file, (u16)((u32)currFrame >> 12));
}

void dExtAnmTexSRT_c::Prepare(BMD_File &model, BTA_File &animFile) {
    BTA_BindToModel(&model, &animFile);
}

dExtAnmMaterial_c::dExtAnmMaterial_c() {
    file = 0;
}

dExtAnmMaterial_c::~dExtAnmMaterial_c() {}

void dExtAnmMaterial_c::SetFile(BMA_File &animFile, int flags, fx32 speed, u16 startFrame) {
    if (&animFile == file) {
        SetFlags(flags);
        this->speed = speed;
    } else {
        file = &animFile;
        SetAnimation(animFile.numFrames, flags, speed, startFrame);
    }
}

void dExtAnmMaterial_c::Update(ModelComponents &model) {
    BMA_ApplyFrame(&model, file, (u16)((u32)currFrame >> 12));
}

void dExtAnmMaterial_c::Prepare(BMD_File &model, BMA_File &animFile) {
    BMA_BindToModel(&model, &animFile);
}
