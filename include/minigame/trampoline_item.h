#ifndef TRMPITEM_H
#define TRMPITEM_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_srt.h"
#include "engine/math/vector_2d.h"

struct VecFx32;

struct TrampolineObjectCallbacks;

#define TRMP_MOTION_STILL         0
#define TRMP_MOTION_PATROL        1
#define TRMP_MOTION_BOB           2
#define TRMP_MOTION_SPIN          3
#define TRMP_MOTION_SWAY          4
#define TRMP_MOTION_SPIN_SWAY     5
#define TRMP_MOTION_HOVER         6
#define TRMP_MOTION_SPIN_HOVER    7
#define TRMP_MOTION_SPIN_DRIFT    8
#define TRMP_ITEM_RING_A          0
#define TRMP_ITEM_RING_B          1
#define TRMP_ITEM_RING_C          2

struct TrmpItem {
    typedef void (TrmpItem::*state_fn)();

    TrmpItem();
    ~TrmpItem();

    void GrowScale();
    void project_to_screen(unsigned short score_value);
    void motion_spin_hover();
    void set_motion_spin_hover();
    void motion_spin_drift();
    void set_motion_spin_drift();
    void motion_spin_sway();
    void set_motion_spin_sway();
    void motion_hover();
    void set_motion_hover();
    void motion_sway();
    void set_motion_sway();
    void motion_spin();
    void set_motion_spin();
    void motion_bob();
    void set_motion_bob();
    void motion_patrol();
    void set_motion_patrol();
    void motion_still();
    void set_motion_still();
    void state_appear();
    void start_appear();

    void reflect_off_line(TrampolineObjectCallbacks *jumper);
    int hit_test2_d(TrampolineObjectCallbacks *jumper, int arg);
    void project_on_line(TrampolineObjectCallbacks *jumper, Vector2 *current, Vector2 *previous);
    void update_matrix();
    void Update();
    void Init(const VecFx32 *pos, const Vector3 *normal, int item_type, short motion);
    void hide();
    void Load();

    static void update_with_jumper(TrampolineObjectCallbacks *jumper, int arg);
    static void update_matrices_all();
    static void update_all();
    static void hide_all(u32);
    static void release_files();
    static void load_all(char *items, int count);
    static TrmpItem *spawn(const VecFx32 *pos, const Vector3 *normal, int item_type, short motion);

    void (TrmpItem::*m_state)();
    Vector3 m_pos;
    Vector3 m_prev_pos;
    Vector3 m_spawn_pos;
    Vector3 m_vel;
    Vector3 m_forward;
    Vector3 m_side;
    Vector3 m_prev_forward;
    Vector3 m_prev_side;
    Vector3 m_scale;
    s32 m_rotation[4];
    s32 m_active;
    s32 m_appear_scale;
    u8 pad_08c[0x6];

    s16 m_unused_init;
    u8 pad_094[0x2];
    s16 m_size_idx;
    s16 m_motion_kind;
    u16 m_phase;
    u8 m_alpha;
    u8 pad_09d[0x3];
    dExtSimpleModel_c m_ring_a;
    dExtSimpleModel_c m_ring_b;
    dExtSimpleModel_c m_ring_c;
    dExtSimpleModel_c *m_model;
    dExtAnmTexSRT_c m_tex_anim;

    Vector2 m_unused_vec[5];
};

typedef char TrmpItemSizeMustBe0x1d0[sizeof(TrmpItem) == 0x1d0 ? 1 : -1];

#endif
