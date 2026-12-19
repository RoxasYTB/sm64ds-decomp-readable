#ifndef DSMT_TEXTURE_H
#define DSMT_TEXTURE_H

#include "base_types.h"
#include "menu/gfx2d/menu_texture.h"

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
}
#endif

int Texture_GetNextPaletteSlot(void);
int Texture_GetNextTextureSlot(void);
void Texture_GetSizes(int fmt, int width, int height, int colorCount, u32 *texSize, u32 *plttSize);
void Texture_InitRegions(int textureOffset, int paletteOffset);
void Texture_ResetRegions(void);

#endif
