//cpp

#define COLOR_RED_MASK   0x1f
#define COLOR_GREEN_MASK 0x3e0
#define COLOR_GREEN_SHIFT 5
#define COLOR_BLUE_MASK  0x7c00
#define COLOR_BLUE_SHIFT 10

extern "C" {
#define BLEND(out, fraction, from, to, mask, shift) \
  do { \
    if ((fraction) >= 0x1000) (out) = ((to) & (mask)) >> (shift); \
    else if ((fraction) <= 0) (out) = ((from) & (mask)) >> (shift); \
    else { \
      int toChannel = ((to) & (mask)) >> (shift); \
      int fromChannel = ((from) & (mask)) >> (shift); \
      (out) = (int)(((long long)(0x1000 - (fraction)) * (fromChannel << 12) + (long long)(fraction) * (toChannel << 12)) >> 12) >> 12; \
    } \
  } while (0)

/* Blends two BGR555 colours channel by channel: `from` at fraction 0, `to` at
 * fraction 1.0. */
unsigned short Color_Blend(int fraction, int from, int to) {
    int red, green, blue;
    BLEND(red, fraction, from, to, COLOR_RED_MASK, 0);
    BLEND(green, fraction, from, to, COLOR_GREEN_MASK, COLOR_GREEN_SHIFT);
    BLEND(blue, fraction, from, to, COLOR_BLUE_MASK, COLOR_BLUE_SHIFT);
    return (unsigned short)(red | (green << COLOR_GREEN_SHIFT) | (blue << COLOR_BLUE_SHIFT));
}
}
