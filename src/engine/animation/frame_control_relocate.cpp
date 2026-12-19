#include "engine/animation/frame_control.h"
#include "engine/animation/bone_anim_file.h"

void dExtFrameCtrl_c::update_file_offsets(BCAFile &file)
{
    file.scale_values = (s32 *)((int)&file + (int)file.scale_values);
    file.rotation_values = (s16 *)((int)&file + (int)file.rotation_values);
    file.translation_values = (s32 *)((int)&file + (int)file.translation_values);
    file.bone_tracks = (BCABoneTrack *)((int)&file + (int)file.bone_tracks);
}
