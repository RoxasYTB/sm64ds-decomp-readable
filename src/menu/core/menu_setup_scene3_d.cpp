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

void menu_setup_scene3_d(int scene)
{
    int language_file = 0;
    int i;
    BMDFile* menu_textures;

    menu_fade_toon_palette(0, 0);

    *(Vector3Bits*)&g_menu_work->lights[0]->source = *(Vector3Bits*)&g_scene_light0_sources[scene];

    menu_textures = (BMDFile*)file_cache_get(FILE_SLOT_MENU_TEXTURES);
    for (i = 0; i < MENU_TEXTURE_COUNT; i++) {
        g_menu_work->textures[i]->bind_bmd_record(menu_textures, i);
    }

    {
        int language_offset = g_menu_work->settings->language - MENU_LANGUAGE_FRENCH;
        if (language_offset >= 0) {
            BMDFile* language_textures;
            language_file = language_offset + FILE_SLOT_FRENCH_TEXTURES;
            language_textures = (BMDFile*)file_cache_get(language_file);
            g_menu_work->textures[MENU_TEXTURE_FILE_SELECT]->bind_bmd_record(language_textures, 0);
            g_menu_work->textures[MENU_TEXTURE_TITLE_BUTTONS]->bind_bmd_record(language_textures, 1);
        }
    }

    switch (scene) {
        case SCENE3D_TITLE_FACE: {
            camera_apply_preset(CAMERA_PRESET_FIGURE);
            G3X_SetShading(GX_SHADING_TOON);
            *(Vector3Bits*)&g_menu_work->lights[1]->source = *(Vector3Bits*)&g_title_light1_source;
            g_menu_work->lights[1]->color = GX_RGB(6, 6, 6);
            menu_init_vram_allocators(0);
            figure_scene_create();
            g_menu_work->model_growth = 0;
            g_menu_work->cameras[0]->place_screen_fade_model();
            menu_init_vram_allocators(1);
            g_menu_work->textures[MENU_TEXTURE_SETTINGS_BUTTONS]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_OK_LOCALIZED]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_TITLE_BUTTONS]->upload_to_vram();
            g_menu_work->textures[9]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_MESSAGE_WINDOW]->upload_to_vram();
            menu_effect_upload_vram();
        } break;
        case SCENE3D_PICKER:
            camera_apply_preset(CAMERA_PRESET_PICKER);
            menu_init_vram_allocators(0);
            g_menu_work->cameras[0]->place_screen_fade_model();
            menu_init_vram_allocators(1);
            g_menu_work->textures[MENU_TEXTURE_PICKER_BUTTONS]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_PICKER_BOARD]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_PICKER_TRACE]->upload_to_vram();
            picker_scene_create(g_menu_work->transition_mode, g_menu_work->figure_index);
            break;
        case SCENE3D_MESH_BACKDROP: {
            camera_apply_preset(CAMERA_PRESET_MESH_BACKDROP);
            G3X_SetShading(GX_SHADING_HIGHLIGHT);
            menu_fade_toon_palette(TOON_PALETTE_THEME_A, 0);
            menu_init_vram_allocators(0);
            g_menu_work->cameras[0]->place_screen_fade_model();
            menu_init_vram_allocators(1);
            g_menu_work->textures[MENU_TEXTURE_FILE_SELECT]->upload_to_vram();
            g_menu_work->textures[0]->upload_to_vram();
            g_menu_work->textures[MENU_TEXTURE_MESSAGE_WINDOW]->upload_to_vram();
            mesh_scene_create();
        } break;
    }

    file_cache_release(FILE_SLOT_MENU_TEXTURES);
    if (language_file != 0) {
        file_cache_release(language_file);
    }
}
