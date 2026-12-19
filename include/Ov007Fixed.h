#ifndef OV007_FIXED_H
#define OV007_FIXED_H

/* Fixed-point values the ov007 menu's math and mesh code share (20.12 unless a
 * 16-bit field says otherwise). */

/* A unit vector's s16 component is clamped to this: 1.0 would be 0x1000, which
 * the normals' 12-bit fraction format cannot hold. */
#define NORMAL_COMPONENT_MAX 0xfff

/* The largest 16-bit angle: the menu scales a Q12 progress by it to get a turn's worth
 * of angle (a whole turn is 0x10000). */
#define ANGLE_TURN_MAX 0xffff

/* Half of 1.0: added before a `>> 12` to round to nearest. */
#define FX_ROUND_HALF 0x800

/* The extremes of an int, for the running minimum and maximum searches. */
#define OV007_INT_MAX 0x7fffffff
#define OV007_INT_MIN ((int)0x80000000)

/* MSL rand() draws 15 bits: 0..0x7fff. */
#define RAND_RANGE 0x8000

/* 1.0 in Q24, shifted left 32 for the hardware divider: the numerator of
 * 1 / length^2 in the normalising routines. */
#define RECIPROCAL_NUMERATOR_Q24 0x1000000

#endif
