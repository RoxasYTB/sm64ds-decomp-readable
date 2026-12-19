#include "types.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "Ov007Swing.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "math/ProgressRatio.h"
#include "Ov007MenuMem.h"

#define SWING_NUM_SIDE_POINTS 2
#define SWING_CHAIN_SPRING_MODE 2

extern "C" int Math_FindNearestPoint(VecFx32 *points, int count, VecFx32 *target, int maxDist,
                                   int *outDist);
extern "C" void PointList_Integrate(Ov007PointList *list, int damping, int shift);
extern "C" void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping);
extern "C" void PointList_BindLinks(Ov007PointList *list);
extern "C" void PointList_Destroy(void *p);
extern "C" Ov007PointList *PointList_Create(int springMode, int count, int pointMass, int flags);
extern "C" void Link_SpringZ(Ov007Link *link, int stiffness, int damping);
extern "C" void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
extern "C" void Link_Free(void *p);
extern "C" Ov007Link *Link_Create(void);
extern "C" void Follower_IntegrateZ(Ov007Follower *f, int damping, int shift);
extern "C" void Follower_Free(void *p);
extern "C" Ov007Follower *Follower_Create(VecFx32 *p, int q);

#include "Vector3Bits.h"

static inline void CopyVec3(VecFx32 *dst, const VecFx32 *src) {
    *(Vector3Bits *)dst = *(const Vector3Bits *)src;
}

struct SwingSideRows {
    u8 pad[0x20];
    Vector3Bits x[2];
    Vector3Bits y[2];
};

Ov007Swing *Ov007SwingParams::CreateSwing() {
    Ov007Swing *swing;
    int chainLength;
    int i;
    int j;
    Ov007PointList *chain;

    swing = (Ov007Swing *)MenuMem_Alloc(0, sizeof(Ov007Swing));
    swing->mesh = 0;
    swing->params = this;
    chainLength = this->chainLength;
    (Vector3Bits &)swing->anchor = Vector3Bits();
    swing->chainPositions = (VecFx32 *)MenuMem_Alloc(0, chainLength * sizeof(VecFx32));
    swing->chain = PointList_Create(SWING_CHAIN_SPRING_MODE, this->chainLength, this->chainPointMass, 1);
    chain = swing->chain;
    for (i = 0; i < this->chainLength; i++) {
        VecFx32 v = {0, 0, 0};
        v.z = i << 12;
        CopyVec3(&swing->chainPositions[i], &v);
        chain->items[i]->target = &swing->chainPositions[i];
    }
    PointList_BindLinks(chain);
    chain->items[0]->flags |= 1;
    for (j = 0; j < SWING_NUM_SIDE_POINTS; j++) {
        {
            VecFx32 a = {0, 0, 0};
            a.x = j << 12;
            ((SwingSideRows *)swing)->x[j] = (Vector3Bits &)a;
        }
        {
            VecFx32 b = {0, 0, 0};
            b.y = j << 12;
            ((SwingSideRows *)swing)->y[j] = (Vector3Bits &)b;
        }
        swing->xPoints[j] = Follower_Create(&swing->xPointPos[j], this->sidePointMass);
        swing->yPoints[j] = Follower_Create(&swing->yPointPos[j], this->sidePointMass);
        swing->xLinks[j] = Link_Create();
        swing->yLinks[j] = Link_Create();
    }
    return swing;
}

void Ov007Swing::FreeSwing() {
    int i;
    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        Follower_Free(this->xPoints[i]);
        Follower_Free(this->yPoints[i]);
        Link_Free(this->xLinks[i]);
        Link_Free(this->yLinks[i]);
    }
    PointList_Destroy(this->chain);
    MenuMem_Free(this->chainPositions);
    MenuMem_Free(this);
}

void Ov007Swing::PlaceSwing(VecFx32 *pos, int w, int h) {
    CopyVec3(&this->yPointPos[1], pos);
    CopyVec3(&this->yPointPos[0], &this->yPointPos[1]);
    CopyVec3(&this->xPointPos[1], &this->yPointPos[0]);
    CopyVec3(&this->xPointPos[0], &this->xPointPos[1]);
    CopyVec3(&this->anchor, &this->xPointPos[0]);
    this->xPointPos[0].x -= w / 2;
    this->xPointPos[1].x += w / 2;
    this->yPointPos[0].y -= h / 2;
    this->yPointPos[1].y += h / 2;
}

void Ov007Swing::BindToMesh(Ov007Mesh *mesh) {
    int count;
    int i;
    int nearestX;
    int nearestY;
    int column;
    int row;
    Ov007Grid *grid;
    Ov007Follower *point;
    int oldZ;

    count = mesh->grid->columns * mesh->grid->rows;
    this->mesh = mesh;
    this->meshPoint = Math_FindNearestPoint(mesh->verts, count, &this->anchor, -1, 0);

    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        nearestX = Math_FindNearestPoint(mesh->verts, count, &this->xPointPos[i], -1, 0);
        nearestY = Math_FindNearestPoint(mesh->verts, count, &this->yPointPos[i], -1, 0);

        grid = mesh->grid;
        column = FX_ModS32(nearestX, grid->columns);
        row = FX_DivS32(nearestX, grid->rows);
        point = grid->rowLists[row]->items[column];
        oldZ = point->target->z;
        point->target->z = mesh->params.restZ;
        Link_Connect(this->xLinks[i], this->xPoints[i], point);
        point->target->z = oldZ;

        grid = mesh->grid;
        column = FX_ModS32(nearestY, grid->columns);
        row = FX_DivS32(nearestY, grid->rows);
        point = grid->rowLists[row]->items[column];
        oldZ = point->target->z;
        point->target->z = mesh->params.restZ;
        Link_Connect(this->yLinks[i], this->yPoints[i], point);
        point->target->z = oldZ;
    }
}

void Ov007Swing::StepSwing(int shift) {
    int i;
    Vector3_16 *normal;
    s16 nx, ny;

    for (i = 0; i < SWING_NUM_SIDE_POINTS; i++) {
        Link_SpringZ(this->xLinks[i], this->params->sideStiffness,
                            this->params->sideDamping);
        Follower_IntegrateZ(this->xPoints[i], 0, shift);
        Link_SpringZ(this->yLinks[i], this->params->sideStiffness,
                            this->params->sideDamping);
        Follower_IntegrateZ(this->yPoints[i], 0, shift);
    }

    normal = &this->mesh->vertexNormals[this->meshPoint];
    nx = normal->x;
    ny = normal->y;
    if (nx > this->params->maxNormalX)
        nx = this->params->maxNormalX;
    else if (nx < -this->params->maxNormalX)
        nx = -this->params->maxNormalX;
    if (ny > this->params->maxNormalY)
        ny = this->params->maxNormalY;
    else if (ny < -this->params->maxNormalY)
        ny = -this->params->maxNormalY;

    this->chain->items[0]->target->x = FX_MUL(nx, this->params->normalScale);
    this->chain->items[0]->target->y = FX_MUL(ny, this->params->normalScale);

    PointList_StepSprings(this->chain, this->params->chainStiffness, this->params->chainDamping);
    PointList_Integrate(this->chain, 0, shift);
}

static inline int MulFx(int a, int b) {
    return (int)(((s64)a * b) >> 12);
}

static inline int Sign(int v) {
    return (v >= 0) ? 1 : -1;
}

void Ov007Swing::GetSpriteOffset(VecFx32 *offset, u16 *rotX, u16 *rotY) {
    VecFx32 span;
    int angleX, angleY;
    s16 tiltX, tiltY;
    int sizeX, sizeY;
    int fracX, fracY;
    int easeX, easeY;

    offset->x = this->chainPositions[this->chain->count - 1].x;
    offset->y = this->chainPositions[this->chain->count - 1].y;

    VEC_Subtract(&this->xPointPos[0], &this->xPointPos[1], &span);
    angleX = FX_Atan2(span.x, span.z);
    VEC_Subtract(&this->yPointPos[0], &this->yPointPos[1], &span);
    angleY = FX_Atan2(span.z, span.y);
    tiltX = (u16)(angleX + DEG(89.995));
    tiltY = (u16)(angleY + DEG(179.995));

    sizeX = (tiltX >= 0) ? tiltX : -tiltX;
    fracX = ProgressRatio(sizeX, this->params->maxRotX);
    sizeY = (tiltY >= 0) ? tiltY : -tiltY;
    fracY = ProgressRatio(sizeY, this->params->maxRotY);

    easeX = MulFx(fracX, FX32_CONST(2.0) - fracX);
    easeY = MulFx(fracY, FX32_CONST(2.0) - fracY);
    *rotX = (this->params->maxRotX * (easeX * Sign(tiltX))) >> 12;
    *rotY = (this->params->maxRotY * (easeY * Sign(tiltY))) >> 12;
}
