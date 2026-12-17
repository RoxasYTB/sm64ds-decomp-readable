#include "Ov007Picker.h"

/* Resets the picker to drag mode at the origin: pos, restPos, anchorPos and
 * posOffset zero, an empty bounds rectangle, no hit and no limit. */
void Picker_Reset(char *o)
{
    Ov007Picker *picker = (Ov007Picker *)o;
    VecFx32 zero;
    VecFx32 *tp;
    picker->mode = 1;
    picker->word00 = 0;
    picker->pos.z = 0;
    picker->pos.y = picker->pos.z;
    picker->pos.x = picker->pos.y;
    picker->posOffset.z = 0;
    picker->posOffset.y = picker->posOffset.z;
    picker->posOffset.x = picker->posOffset.y;
    picker->restPos = picker->pos;
    picker->anchorPos = picker->pos;
    tp = (VecFx32 *)(&zero);
    tp->x = 0;
    tp->y = 0;
    tp->z = 0;
    picker->boundsMax = *tp;
    picker->boundsMin = picker->boundsMax;
    picker->hitIndex = -1;
    picker->hitGroup = picker->hitIndex;
    picker->hitOffset.z = 0;
    picker->hitOffset.y = picker->hitOffset.z;
    picker->hitOffset.x = picker->hitOffset.y;
    picker->limitGroup = 0;
    picker->limitIndex = 0;
}
