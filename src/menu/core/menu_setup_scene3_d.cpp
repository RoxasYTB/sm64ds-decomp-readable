#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx3d/menu_light.h"
#include "menu/gfx2d/menu_texture.h"
#include "engine/model/model_file.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/fx/fx_types.h"
#include "menu/util/packed_vector.h"
#include "menu/core/figure_stage.h"
#include "menu/core/menu_file_cache.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_effects.h"
#include "menu/gfx3d/mesh_stage.h"
#include "menu/doodle/doodle_stage.h"

void Menu_SetupScene3D(int scene) {
    int languageFile = 0;
    int i;
    BMD_File *menuTextures;

    Menu_FadeToonPalette(0, 0);

    *(Vector3Bits *)&gMenuWork->lights[0]->source = *(Vector3Bits *)&gSceneLight0Sources[scene];

    menuTextures = (BMD_File *)FileCache_Get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        gMenuWork->textures[i]->BindBmdRecord(menuTextures, i);
    }

    {
        int languageOffset = gMenuWork->settings->language - MENU_LANGUAGE_FRENCH;
        if (languageOffset >= 0) {
            BMD_File *languageTextures;
            languageFile = languageOffset + FILE_SLOT_FRENCH_TEXTURES;
            languageTextures = (BMD_File *)FileCache_Get(languageFile);
            gMenuWork->textures[MENU_TEXTURE_FILE_SELECT]->BindBmdRecord(languageTextures, 0);
            gMenuWork->textures[MENU_TEXTURE_TITLE_BUTTONS]->BindBmdRecord(languageTextures, 1);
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
        gMenuWork->textures[MENU_TEXTURE_SETTINGS_BUTTONS]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_OK_LOCALIZED]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_TITLE_BUTTONS]->UploadToVram();
        gMenuWork->textures[9]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_MESSAGE_WINDOW]->UploadToVram();
        MenuEffect_UploadVram();
    } break;
    case SCENE3D_PICKER:
        Camera_ApplyPreset(CAMERA_PRESET_PICKER);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        gMenuWork->textures[MENU_TEXTURE_PICKER_BUTTONS]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_PICKER_BOARD]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_PICKER_TRACE]->UploadToVram();
        PickerScene_Create(gMenuWork->transitionMode, gMenuWork->figureIndex);
        break;
    case SCENE3D_MESH_BACKDROP: {
        Camera_ApplyPreset(CAMERA_PRESET_MESH_BACKDROP);
        G3X_SetShading(GX_SHADING_HIGHLIGHT);
        Menu_FadeToonPalette(TOON_PALETTE_THEME_A, 0);
        Menu_InitVramAllocators(0);
        gMenuWork->cameras[0]->PlaceScreenFadeModel();
        Menu_InitVramAllocators(1);
        gMenuWork->textures[MENU_TEXTURE_FILE_SELECT]->UploadToVram();
        gMenuWork->textures[0]->UploadToVram();
        gMenuWork->textures[MENU_TEXTURE_MESSAGE_WINDOW]->UploadToVram();
        MeshScene_Create();
    } break;
    }

    FileCache_Release(FILE_SLOT_MENU_TEXTURES);
    if (languageFile != 0) {
        FileCache_Release(languageFile);
    }
}
