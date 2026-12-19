#ifndef DEXTSIMPLEMODEL_C_H
#define DEXTSIMPLEMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/model/model_base.h"
#include "engine/math/matrix_types.h"

struct SharedFilePtr;

struct dExtSimpleModel_c : dExtModel_c {
    ModelComponents data;
    Matrix4x3 mat4x3;
    void *transformsBuf;

    dExtSimpleModel_c();

    virtual ~dExtSimpleModel_c();
    virtual int DoSetFile(char *file, int a, int b);
    virtual void UpdateVerts();
    virtual void Virtual10(Matrix4x3 &mat);
    virtual void Render(const VecFx32 *scale);

    void HideMaterial(int boneID, int listIdx);
    void ShowMaterial(int boneID, int listIdx);
    void SetPolygonID(int id);

    void ClearMaterialFlags(u32);
    void SetMaterialFlags(u32);
    void SetPolygonMode(int mode);
    void LoadAndSetFile(u16 ov0ID, int a, int b);
    void SetMaterialPolygonIdAt(int, int);
    void SetDiffuseColor(int);
    void SetAmbientColor(int);
    void SetEmissionColor(int);
    void SetMaterialEmissionColor(int, unsigned int);

    static BMD_File *LoadFile(SharedFilePtr &ptr);
    static void *AddToCommonModelDataArr(BMD_File &file);
    static void LoadTexAndPal(BMD_File &file);
    static void UpdateFileOffsets(BMD_File &file);
    static u32 GetVramOffset(u32 size);
    static u32 LoadTextureToVram(char *texData, u32 size);
    static u32 LoadCompressedTextureToVram(char *src, u32 size, char *dst);
};

typedef char dExtSimpleModel_c_size_must_be_0x50[sizeof(dExtSimpleModel_c) == 0x50 ? 1 : -1];

#ifdef __cplusplus
extern "C" {
#endif

int BMD_GetBlendBufferSize(void *p);
int BMD_GetTransformBufferSize(void *p);
void InitialiseVramGlobals(void);
int Vram_GetPaletteStart(void);
int Vram_GetPaletteEnd(void);
int Vram_GetTex4x4TexelDataStart(void);

#ifdef __cplusplus
}
#endif

void InitialiseRenderState(void);
void Model_SetBlendBuffer(int *p, int v);
int Vram_GetTexEnd(void);

#endif
