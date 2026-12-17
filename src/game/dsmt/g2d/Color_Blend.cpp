//cpp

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
    BLEND(red, fraction, from, to, 0x1f, 0);
    BLEND(green, fraction, from, to, 0x3e0, 5);
    BLEND(blue, fraction, from, to, 0x7c00, 10);
    return (unsigned short)(red | (green << 5) | (blue << 10));
}
}
