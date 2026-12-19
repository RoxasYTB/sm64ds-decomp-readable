#ifndef DMGTRMPLNSHARED_H
#define DMGTRMPLNSHARED_H

#ifdef __cplusplus
extern "C" {
#endif

int Trmp2Mario_Hide(void);
void Trmp2Mario_EnterAll(void);
void Trmp2Mario_MoveToStart(void);
void Trmp2Mario_PlaceAtStart(void);
void Trmp2Mario_UpdateAll(void);

int Trmp3DMario_IsOffstage(struct dMgTrmpln3DMario_c *);
int Trmp3DMario_CountFinished(void);
void Trmp3DMario_StartAll(void);
void Trmp3DMario_UpdateAll(void);
void Trmp3DMario_SetTuning(int);
void Trmp3DMario_SetSpawnHeight(int);

#ifdef __cplusplus
}
#endif

#endif
