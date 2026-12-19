#ifndef UNITS_H
#define UNITS_H

/* Values written in their unit instead of as the encoded word. Macros only, no
   declaration, so a file can include this alone without renumbering its
   compiler-generated @NNN symbols (types.h includes it too). */

/* NitroSDK's fixed-point constants: FX32_CONST(1.5) is 1.5 in 20.12 (0x1800), folded
   by the compiler. A tuning value (a speed, a radius, a height) is written in its unit
   with these, as in the SDK's own samples, instead of as the encoded word. Not for
   case labels or enumerators: the float arithmetic makes it a constant, not an
   integer constant expression. */
#ifndef FX32_CONST
#define FX32_CONST(x) ((fx32)(((x) > 0) ? ((x) * 4096.0f + 0.5f) : ((x) * 4096.0f - 0.5f)))
#define FX16_CONST(x) ((fx16)(((x) > 0) ? ((x) * 4096.0f + 0.5f) : ((x) * 4096.0f - 0.5f)))
#endif

/* An angle in degrees, as the game's 16-bit binary angle (a full turn is 0x10000):
   DEG(90) is 0x4000, DEG(22.5) is 0x1000, DEG(1.40625) is 0x100. Folded by the
   compiler like FX32_CONST, and like it not for case labels or enumerators. The
   value is an int, as the literal it replaces was; a s16 field takes DEG(180) as
   the same -0x8000 it took before. */
#ifndef DEG
#define DEG(d) ((int)(((d) > 0) ? ((d) * 65536.0f / 360.0f + 0.5f) : ((d) * 65536.0f / 360.0f - 0.5f)))
#endif

/* A 15-bit BGR555 colour from 5-bit red, green and blue (NitroSDK's gxcommon.h). */
#ifndef GX_RGB
#define GX_RGB(r, g, b) ((u16)(((r) << 0) | ((g) << 5) | ((b) << 10)))
#endif

#endif
