#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

#define MEASURE_REST_TO_REST_POINTS 0
#define MEASURE_BETWEEN_END_POINTS 1
#define MEASURE_REST_TO_LIVE_POINTS 2

void Picker_MeasureRestLinks(Ov007Picker *self, int idx, int flag) {
    int i;
    Ov007Link *link;

    switch (flag) {
    case MEASURE_REST_TO_REST_POINTS:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(&self->restPos, &self->groupPointCopies[idx][i], &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    case MEASURE_BETWEEN_END_POINTS:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(link->from->target, link->to->target, &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    case MEASURE_REST_TO_LIVE_POINTS:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(&self->restPos, &self->groupPoints[idx][i], &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    }
}
