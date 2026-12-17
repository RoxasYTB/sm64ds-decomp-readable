//cpp
#include "Ov007Picker.h"
#include "Ov007Camera.h"

extern "C" void Camera_Unproject(Ov007Camera *pickerCamera, int screenX, int y, int z, VecFx32 *out);

/* Unprojects the camera's screen rectangle at the camera distance into the
   picker's clamp rectangle; screen y runs down, so the two y bounds swap. */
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
