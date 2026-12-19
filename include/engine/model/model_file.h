#ifndef BMD_FILE_H
#define BMD_FILE_H

#include "base_types.h"

struct BMD_Bone {
    u32 id;
    void *name;
    u8 pad_08[0x1c];

    s32 transX;
    s32 transY;
    s32 transZ;

    u16 numMaterials;
    u8 pad_32[0x2];
    u8 *materialIds;

    u8 *displayListIds;

    u16 flags;
    u8 pad_3e[0x2];
};

struct BMD_DisplayList {
    u32 numTransforms;
    void *transformIds;
    u32 size;
    void *data;
};

struct BMD_DisplayListGroup {
    u32 numLists;
    struct BMD_DisplayList *lists;
};

struct BMD_Material {
    char *name;
    u32 textureId;
    u32 paletteId;
    u8 pad_0c[0x14];
    u32 texImageParam;
    u32 flags;

    u32 diffuseAmbient;
    u32 specularEmission;
};

struct BMD_Texture {
    char *name;
    char *data;
    u32 size;

    u16 width;
    u16 height;
    u32 flags;             
};

struct BMD_Palette {
    char *name;
    char *data;
    u32 size;
    u32 vramOffset;
};

struct BMD_File {
    u8 scaleShift;
    u8 pad_01[0x3];
    u32 numBones;
    struct BMD_Bone *bones;
    u32 numDisplayListGroups;
    struct BMD_DisplayListGroup *displayListGroups;
    u32 numTextures;
    struct BMD_Texture *textures;
    u32 numPalettes;
    struct BMD_Palette *palettes;
    u32 numMaterials;
    struct BMD_Material *materials;

    u16 *transformBoneMap;

    u32 numWeightedMatrices;

    void *skin;
    u32 keptSize;
#ifdef __cplusplus
    void BuildInverseBindMatrices();
#endif
};

#ifdef __cplusplus
extern "C" {
#endif

int BMD_FindMaterial(const struct BMD_File *, const char *);
int BMD_FindTexture(const struct BMD_File *, const char *);
int BMD_FindPalette(const struct BMD_File *, const char *);
int ModelFile_GetKeptSize(const struct BMD_File *);

#ifdef __cplusplus
}
#endif
typedef char BMD_DisplayList_size_must_be_0x10[sizeof(struct BMD_DisplayList) == 0x10 ? 1 : -1];
typedef char BMD_DisplayListGroup_size_must_be_0x8[sizeof(struct BMD_DisplayListGroup) == 0x8 ? 1 : -1];
typedef char BMD_Bone_size_must_be_0x40[sizeof(struct BMD_Bone) == 0x40 ? 1 : -1];
typedef char BMD_Material_size_must_be_0x30[sizeof(struct BMD_Material) == 0x30 ? 1 : -1];
typedef char BMD_Texture_size_must_be_0x14[sizeof(struct BMD_Texture) == 0x14 ? 1 : -1];
typedef char BMD_Palette_size_must_be_0x10[sizeof(struct BMD_Palette) == 0x10 ? 1 : -1];

#endif
