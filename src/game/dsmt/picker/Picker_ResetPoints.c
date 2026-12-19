#include "Ov007Picker.h"
#include "Ov007Camera.h"
#include "dsmt/g3d.h"
#include "dsmt/picker.h"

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
