#ifndef PRIVATE_OV007_PICKER_SCENE_H
#define PRIVATE_OV007_PICKER_SCENE_H

#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/doodle/picker.h"
#include "menu/util/tween.h"

typedef struct Ov007PickerScene {
    Ov007Picker *picker;

    Ov007MenuState *states[4];

    int totalPoints;

    int totalStrokeTime;

    int springSet;

    int introVariant;
    int restartCount;

    int idleFrames;
    int strokeCount;

    int awaitingTap;

    int strokeTime;

    int replayFrames;
    s32 tweenOut[2];
    Ov007Tween *tweens[2];
} Ov007PickerScene;

typedef char Ov007PickerScene_size_must_be_0x4c[sizeof(Ov007PickerScene) == 0x4c ? 1 : -1];

#endif
