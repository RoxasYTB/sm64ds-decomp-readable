#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void Picker_ResetPoints(Ov007Picker *picker) {
    int i;
    for (i = 0; i < picker->groupCount; i++) {
        int j;
        for (j = 0; j < picker->groups[i]->pointCount; j++) {
            Ov007Camera *camera = picker->camera;
            Ov007StrokePath *group = picker->groups[i];
            Camera_Unproject(camera, group->xCoords[j], group->yCoords[j], -camera->distance,
                                &picker->groupPointCopies[i][j]);
            picker->groupPoints[i][j] = picker->groupPointCopies[i][j];
        }
    }
    picker->pos = picker->restPos;
    picker->hitGroup = picker->hitIndex = -1;
    picker->hitOffset.x = picker->hitOffset.y = picker->hitOffset.z = 0;
}
