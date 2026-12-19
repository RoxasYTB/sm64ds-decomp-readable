#ifndef MG_NUMBER_H
#define MG_NUMBER_H

/* Arguments of Mg_DrawBigNumber(x, y, number, a4, a5, align, glyphSet): `align` says how the
   number sits against x, `glyphSet` is the index in sMgDigitSprites of the first of the ten
   digit glyphs used. */
#define MG_BIGNUM_CENTRE   0 /* centred on x */
#define MG_BIGNUM_END      1 /* ends at x (the units digit is at x) */
#define MG_BIGNUM_START    2 /* starts at x */
#define MG_BIGNUM_SET_20   20 /* glyph set that starts at sMgDigitSprites[20] */
#define MG_BIGNUM_SET_40   40 /* glyph set that starts at sMgDigitSprites[40] */

#endif
