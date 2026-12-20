#ifndef DSCSTAGE_C_H
#define DSCSTAGE_C_H

#define BG_SCR_TILE_MASK    0x3ff
#define BG_SCR_WIDTH_TILES  32
#define MENU_PLTT_NORMAL    0x1000
#define MENU_PLTT_HIGHLIGHT 0x2000

#include "game/scene/scene_base.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/render/distance_fog.h"

#define WIPE_MARIO  0
#define WIPE_LUIGI  1
#define WIPE_WARIO  2
#define WIPE_YOSHI  3
#define WIPE_KOOPA  4
#define WIPE_STAR   5
#define WIPE_CIRCLE 6
#define WIPE_COUNT  7

#define LEVEL_RETURN_NONE  0
#define LEVEL_RETURN_EXIT  1
#define LEVEL_RETURN_DEATH 2

#define BOSS_FIGHT_BIT(sublevel) (1 << ((sublevel) - SUBLEVEL_KOOPA1_BOSS))
#define BOSS_FIGHT_SUBLEVEL_BITS                                                     \
    (BOSS_FIGHT_BIT(SUBLEVEL_KOOPA1_BOSS) | BOSS_FIGHT_BIT(SUBLEVEL_KOOPA2_BOSS) |   \
     BOSS_FIGHT_BIT(SUBLEVEL_KOOPA3_BOSS) | BOSS_FIGHT_BIT(SUBLEVEL_EX_MARIO) |      \
     BOSS_FIGHT_BIT(SUBLEVEL_EX_LUIGI) | BOSS_FIGHT_BIT(SUBLEVEL_EX_WARIO))

struct SceneRelated;
struct LVLOverlay;
struct dExtAnmTexSRT_c;

#include "engine/particle/particle_effects.h"
#include "engine/math/matrix_2d.h"
#include "engine/render/graphics_callback.h"

struct StageAreaInfo {
    struct dExtAnmTexSRT_c* m_transformer;

    u8 m_showing;
    u8 pad_05[0x3];
    void* m_block_list;
};

typedef char StageAreaSizeMustBe0xc[sizeof(struct StageAreaInfo) == 0xc ? 1 : -1];

void load_minimap_change_object(int, fx32, s8);

struct dScStage_c : dScene_c {
    class graphCallback_c;

    dPa_c m_particle;
    dExtSimpleModel_c m_model;
    StageAreaInfo m_areas[8];
    dBgW_Kc m_mesh_collider;

    DistanceFog m_fog[2];
    dExtSimpleModel_c* m_skybox_model;

    virtual ~dScStage_c();

    virtual s32 init_resources();
    virtual bool before_init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void load_fog();
    void load_skybox();
    void load_model();
    void load_texture_transformers();
    void render_fog();
    void render_model();
    void render_model_transparent();

    int get_skybox_id();

    void check_input();

    static void load_clsn_and_objects(LVLOverlay& ovl, u32 param, dBgW_Kc& mc);
    static void render_vs_mode_new_star();
    static void render_vs_mode_countdown();
    static void render_bouncing_arrows();
    static void ve_init();
    static void ve_update();
    static void lc_render();
    static void lc_update();
    static void check_camera_input();
    static void ps_init();
    static void ps_render();
    static void ps_cleanup();
    static void ps_update_save_menu(bool held);
    static void ps_update_options_menu();
    static void ps_update_ok_and_back_buttons(bool held);
    static void update_menu_buttons(bool held);
    static void set_vram_banks();
    static void reset_mesh_colliders();
    static void render_number(u8 h, int i, int i2, bool b, int i3);
    static void load_graphics2_d(bool vs_mode, int sublevel);
    static void ps_update();
    static int is_pause_disabled();
    static int can_pause();
    static void update_message();

    u8 pad_9c0[0x4];

    s32 m_waiting_for_load;
};

class dScStage_c::graphCallback_c : public dGraph_c::callback_c {
public:
    Mat2x2 matrix;
    volatile u32 origin_x;
    volatile u32 origin_y;
    volatile u32 target_x;
    volatile u32 target_y;

    virtual int graph_callback1();
    virtual int graph_callback2();
};

typedef char StageSizeMustBe0x9c8[sizeof(struct dScStage_c) == 0x9c8 ? 1 : -1];

#endif
