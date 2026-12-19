#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"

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
