#include "Ov007Picker.h"
#include "Ov007Camera.h"
#include "dsmt/g3d.h"

void Ov007Picker::UpdateClampBounds() {
    int depth;
    Ov007Camera *pickerCamera = camera;
    depth = -pickerCamera->distance;
    Camera_Unproject(pickerCamera, pickerCamera->viewportMinX << 12, pickerCamera->viewportMinY << 12, depth, &boundsMin);
    Camera_Unproject(pickerCamera, pickerCamera->viewportMaxX << 12, pickerCamera->viewportMaxY << 12, depth, &boundsMax);
    {
        int swap = boundsMin.y;
        boundsMin.y = boundsMax.y;
        boundsMax.y = swap;
    }
}
