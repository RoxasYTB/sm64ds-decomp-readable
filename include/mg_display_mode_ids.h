#ifndef MG_DISPLAY_MODE_IDS_H
#define MG_DISPLAY_MODE_IDS_H

/* What dScMgBase_c::GetDisplayMode (vtable slot 26) returns: which branch of
 * minigame scenes the scene belongs to. */
#define MG_DISPLAY_2D       0 /* dScMgBase_c */
#define MG_DISPLAY_SINGLE3D 1 /* dScMgSingle3DBase_c */
#define MG_DISPLAY_D3D      2 /* dScMgD3DBase_c */

#endif
