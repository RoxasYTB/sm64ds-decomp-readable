#ifndef PRIVATE_OV007_PICKER_SCENE_H
#define PRIVATE_OV007_PICKER_SCENE_H

#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/doodle/picker.h"
#include "menu/util/tween.h"

typedef struct Ov007PickerScene {
    Ov007Picker* picker;

    Ov007MenuState* states[4];

    int total_points;

    int total_stroke_time;

    int spring_set;

    int intro_variant;
    int restart_count;

    int idle_frames;
    int strokeCount;

    int awaiting_tap;

    int strokeTime;

    int replay_frames;
    s32 tween_out[2];
    Ov007Tween* tweens[2];
} Ov007PickerScene;

typedef char Ov007PickerSceneSizeMustBe0x4c[sizeof(Ov007PickerScene) == 0x4c ? 1 : -1];

#endif
