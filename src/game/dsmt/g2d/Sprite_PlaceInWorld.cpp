#include "Ov007Sprite.h"

extern "C" {
void Camera_Unproject(Ov007Camera *camera, int screenX, int y, int z, VecFx32 *out);

void Sprite_PlaceInWorld(Ov007Sprite *sprite, Ov007Camera *camera) {
    Camera_Unproject(camera, sprite->screenX, sprite->screenY, sprite->depth, &sprite->pos);
}
}
