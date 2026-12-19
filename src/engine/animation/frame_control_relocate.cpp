#include "engine/animation/frame_control.h"
#include "engine/animation/bone_anim_file.h"

void dExtFrameCtrl_c::UpdateFileOffsets(BCA_File &file)
{
    file.scaleValues = (s32 *)((int)&file + (int)file.scaleValues);
    file.rotationValues = (s16 *)((int)&file + (int)file.rotationValues);
    file.translationValues = (s32 *)((int)&file + (int)file.translationValues);
    file.boneTracks = (BCA_BoneTrack *)((int)&file + (int)file.boneTracks);
}
