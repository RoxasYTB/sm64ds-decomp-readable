//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Camera.h"
#include "Ov007Settings.h"
#include "Ov007Light.h"
#include "Ov007Texture.h"
#include "BMD_File.h"
#include "nitro/gx/g3x.h"
#include "nitro/fx/fx.h"
#include "Vector3Bits.h"
/* Kept (#821 r72): no C++ spelling of three named ints (VecFx32, Vector3, a
   plain or tagged struct, a temporary) copies memory to memory with ldm/stm;
   the same copy compiled as C does (measured on Picker_ResetPoints). */
/* Kept (#821 r75): byte-identical as C too, but its 11 Ov007Texture member calls need C++. */

/* The lights' source points: lights[0] per menu, lights[1] in menu 0. */
extern "C" VecFx32 gSceneLight0Sources[];
extern "C" VecFx32 gTitleLight1Source;

extern "C" void Menu_FadeToonPalette(short n, int m);
extern "C" void *FileCache_Get(int idx);
extern "C" void Texture_BindBmdRecord(void *tex, void *file, int i);
extern "C" void Camera_ApplyPreset(int self);
extern "C" void Menu_InitVramAllocators(int r0);
extern "C" void FigureScene_Create(void);

extern "C" void MenuEffect_UploadVram(void);
extern "C" void PickerScene_Create(int a, int b);
extern "C" void MeshScene_Create(void);
extern "C" void FileCache_Release(int r0);

/* Sets up 3D scene n: 0 the title face (toon shading), 1 the sketch picker,
 * 2 the mesh backdrop (highlight shading). Resets the palette, places
 * lights[0], binds the 11 menu textures from file 0x16 (2 and 6 from the
 * language's file), then per scene the camera preset, VRAM regions
 * (MenuGfx_InitTextureVram), the scene's textures and its builder. */
extern "C" void Menu_SetupScene3D(int n) {
    int res = 0;
    int i;
    void *h;

    Menu_FadeToonPalette(0, 0);

    /* Kept (#821 r76): the Ov007Texture member calls keep this file C++ (r75: a C probe is
       identical), and C++ copies a VecFx32 memberwise (here and below). */
    *(Vector3Bits *)&gMenuWork->lights[0]->source = *(Vector3Bits *)&gSceneLight0Sources[n];

    h = FileCache_Get(0x16);
    for (i = 0; i < 11; i++) {
        Texture_BindBmdRecord(gMenuWork->textures[i], h, i);
    }

    {
        int t = gMenuWork->settings->language - 2;
        if (t >= 0) {
            void *h2;
            res = t + 0x20;
            h2 = FileCache_Get(res);
            Texture_BindBmdRecord(gMenuWork->textures[2], h2, 0);
            Texture_BindBmdRecord(gMenuWork->textures[6], h2, 1);
        }
    }

    switch (n) {
    case 0: {
        Camera_ApplyPreset(1);
        G3X_SetShading(GX_SHADING_TOON);
        *(Vector3Bits *)&gMenuWork->lights[1]->source = *(Vector3Bits *)&gTitleLight1Source;
        gMenuWork->lights[1]->color = 0x18c6;
        Menu_InitVramAllocators(0);
        FigureScene_Create();
        gMenuWork->modelGrowth = 0;
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[8])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[7])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[6])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[9])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[10])->UploadToVram();
        MenuEffect_UploadVram();
    } break;
    case 1:
        Camera_ApplyPreset(2);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[1])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[3])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[4])->UploadToVram();
        PickerScene_Create(gMenuWork->transitionMode, gMenuWork->figureIndex);
        break;
    case 2: {
        Camera_ApplyPreset(3);
        G3X_SetShading(GX_SHADING_HIGHLIGHT);
        Menu_FadeToonPalette(4, 0);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[2])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[0])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[10])->UploadToVram();
        MeshScene_Create();
    } break;
    }

    FileCache_Release(0x16);
    if (res != 0) {
        FileCache_Release(res);
    }
}
