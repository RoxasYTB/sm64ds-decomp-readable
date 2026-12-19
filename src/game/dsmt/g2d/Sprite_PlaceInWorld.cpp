#include "Ov007Sprite.h"
#include "dsmt/g3d.h"

void Ov007Sprite::PlaceInWorld(Ov007Camera *camera) {
    Camera_Unproject(camera, screenX, screenY, depth, &pos);
}
