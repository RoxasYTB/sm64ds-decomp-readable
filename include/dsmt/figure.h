#ifndef DSMT_FIGURE_H
#define DSMT_FIGURE_H

#include "types.h"
#include "Ov007Figure.h"
#include "Ov007SpriteGroup.h"
#include "BCA_File.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char gParticleSpritesHeapName[];
extern const int gFigureStarAnimSlots[2][2];
extern const u16 gFigureSubScreenYOffsets[2];
extern int gLastParticleIndex;
extern int gParticleSpriteLayout;
extern struct BCA_File *gFigureStarAnimFiles[2][2];

#ifdef __cplusplus
}
#endif

Ov007Figure *Figure_Create(int index, int figureIndex);
Ov007Figure *Figure_GetShown(void);
int ParticleSprites_Update(void);
void ParticleSprites_CopyAffine(void);
void ParticleSprites_Create(void);
void ParticleSprites_Destroy(void);
void ParticleSprites_InitAffine(void);
void ParticleSprites_ProjectParticle(void *pos, unsigned short *outX, unsigned short *outY, int *outScale);
void ParticleSprites_TrackParticles(void *system, Ov007SpriteGroup *grp);

#endif
