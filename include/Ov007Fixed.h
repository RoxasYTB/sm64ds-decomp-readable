#ifndef OV007_FIXED_H
#define OV007_FIXED_H

/* Fixed-point values the ov007 menu's math and mesh code share (20.12 unless a
 * 16-bit field says otherwise). */

/* A unit vector's s16 component is clamped to this: 1.0 would be 0x1000, which
 * the normals' 12-bit fraction format cannot hold. */
#define NORMAL_COMPONENT_MAX 0xfff

/* Half of 1.0: added before a `>> 12` to round to nearest. */
#define FX_ROUND_HALF 0x800

#endif
