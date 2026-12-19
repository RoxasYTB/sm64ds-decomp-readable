//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Camera.h"
#include "Ov007Settings.h"
#include "Ov007Light.h"
#include "Ov007Texture.h"
#include "BMD_File.h"
#include "nitro/gx/g3x.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/fx/fx.h"
#include "Vector3Bits.h"
/* C++ because of the Ov007Texture member calls. C++ copies a VecFx32 field by
   field, so the light sources are copied as Vector3Bits to get the block copy
   the cartridge does. */

/* The lights' source points: lights[0] per menu, lights[1] in menu 0. */
extern "C" VecFx32 gSceneLight0Sources[];
extern "C" VecFx32 gTitleLight1Source;

extern "C" void Menu_FadeToonPalette(short scene, int m);
extern "C" void *FileCache_Get(int slot);
extern "C" void Texture_BindBmdRecord(void *texture, void *file, int index);
extern "C" void Camera_ApplyPreset(int preset);
extern "C" void Menu_InitVramAllocators(int phase);
extern "C" void FigureScene_Create(void);

extern "C" void MenuEffect_UploadVram(void);
extern "C" void PickerScene_Create(int transitionMode, int figureIndex);
extern "C" void MeshScene_Create(void);
extern "C" void FileCache_Release(int slot);


/* Sets up one of the menu's 3D scenes: the title face (toon shading), the
 * sketch picker, or the mesh backdrop (highlight shading). Places the lights,
 * binds the menu textures (two of them from the language's own file), then
 * sets the scene's camera, VRAM regions, textures and objects. */
extern "C" void Menu_SetupScene3D(int scene) {
    int languageFile = 0;
    int i;
    void *menuTextures;

    Menu_FadeToonPalette(0, 0);


    *(Vector3Bits *)&gMenuWork->lights[0]->source = *(Vector3Bits *)&gSceneLight0Sources[scene];

    menuTextures = FileCache_Get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        Texture_BindBmdRecord(gMenuWork->textures[i], menuTextures, i);
    }

    {
        int languageOffset = gMenuWork->settings->language - MENU_LANGUAGE_FRENCH;
        if (languageOffset >= 0) {
            void *languageTextures;
            languageFile = languageOffset + FILE_SLOT_FRENCH_TEXTURES;
            languageTextures = FileCache_Get(languageFile);
            Texture_BindBmdRecord(gMenuWork->textures[MENU_TEXTURE_FILE_SELECT], languageTextures, 0);
            Texture_BindBmdRecord(gMenuWork->textures[MENU_TEXTURE_TITLE_BUTTONS], languageTextures, 1);
        }
    }

    switch (scene) {
    case SCENE3D_TITLE_FACE: {
        Camera_ApplyPreset(CAMERA_PRESET_FIGURE);
        G3X_SetShading(GX_SHADING_TOON);
        *(Vector3Bits *)&gMenuWork->lights[1]->source = *(Vector3Bits *)&gTitleLight1Source;
        gMenuWork->lights[1]->color = GX_RGB(6, 6, 6);
        Menu_InitVramAllocators(0);
        FigureScene_Create();
        gMenuWork->modelGrowth = 0;
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_SETTINGS_BUTTONS])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_OK_LOCALIZED])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_TITLE_BUTTONS])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[9])->UploadToVram(); /* texture 9 of the menu file: no other code names it */
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_MESSAGE_WINDOW])->UploadToVram();
        MenuEffect_UploadVram();
    } break;
    case SCENE3D_PICKER:
        Camera_ApplyPreset(CAMERA_PRESET_PICKER);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_PICKER_BUTTONS])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_PICKER_BOARD])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_PICKER_TRACE])->UploadToVram();
        PickerScene_Create(gMenuWork->transitionMode, gMenuWork->figureIndex);
        break;
    case SCENE3D_MESH_BACKDROP: {
        Camera_ApplyPreset(CAMERA_PRESET_MESH_BACKDROP);
        G3X_SetShading(GX_SHADING_HIGHLIGHT);
        Menu_FadeToonPalette(TOON_PALETTE_THEME_A, 0);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_FILE_SELECT])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[0])->UploadToVram();
        ((Ov007Texture *)gMenuWork->textures[MENU_TEXTURE_MESSAGE_WINDOW])->UploadToVram();
        MeshScene_Create();
    } break;
    }

    FileCache_Release(FILE_SLOT_MENU_TEXTURES);
    if (languageFile != 0) {
        FileCache_Release(languageFile);
    }
}
