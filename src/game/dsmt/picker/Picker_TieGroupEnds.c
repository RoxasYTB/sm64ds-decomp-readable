#include "Ov007Picker.h"

extern int Math_FindNearestPointXY(int *xs, int *ys, int count, int x, int y, int maxDist, int *dist);
extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);

/* Ties each group's ends to the other groups: the head link joins its first
 * point to the nearest point of any other group, the tail link its last
 * point. Math_FindNearestPointXY returns the point of a stroke nearest (x, y)
 * no farther than maxDist (any distance when it is negative) and stores
 * that distance, so each search narrows the next. */
void Picker_TieGroupEnds(Ov007Picker *picker) {
    int i;
    Ov007StrokePath *stroke;
    int j;
    int headPoint;
    int tailPoint;
    Ov007StrokePath *other;
    int headGroup;
    int tailGroup;
    int headDistance;
    int tailDistance;
    int nearest;

    for (i = 0; i < picker->groupCount; i++) {
        stroke = picker->groups[i];
        headPoint = -1;
        headDistance = -1;
        tailDistance = -1;
        tailPoint = -1;
        for (j = 0; j < picker->groupCount; j++) {
            other = picker->groups[j];
            if (i != j) {
                nearest = Math_FindNearestPointXY(other->xCoords, other->yCoords, other->pointCount,
                                          stroke->xCoords[0], stroke->yCoords[0], headDistance, &headDistance);
                if (nearest != -1) {
                    headPoint = nearest;
                    headGroup = j;
                }
                nearest = Math_FindNearestPointXY(other->xCoords, other->yCoords, other->pointCount,
                                          stroke->xCoords[stroke->pointCount - 1],
                                          stroke->yCoords[stroke->pointCount - 1], tailDistance, &tailDistance);
                if (nearest != -1) {
                    tailPoint = nearest;
                    tailGroup = j;
                }
            }
        }
        if (headPoint != -1) {
            picker->headLinkGroups[i] = headGroup;
            picker->headLinkPoints[i] = headPoint;
            Link_Connect(picker->headLinks[i], picker->pointLists[i]->items[0],
                                picker->pointLists[headGroup]->items[headPoint]);
        }
        if (tailPoint != -1) {
            picker->tailLinkGroups[i] = tailGroup;
            picker->tailLinkPoints[i] = tailPoint;
            Link_Connect(picker->tailLinks[i], picker->pointLists[i]->items[stroke->pointCount - 1],
                                picker->pointLists[tailGroup]->items[tailPoint]);
        }
    }
}
