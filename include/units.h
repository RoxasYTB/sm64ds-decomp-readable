#ifndef UNITS_H
#define UNITS_H

#ifndef FX32_CONST
#define FX32_CONST(x) ((fx32)(((x) > 0) ? ((x) * 4096.0f + 0.5f) : ((x) * 4096.0f - 0.5f)))
#define FX16_CONST(x) ((fx16)(((x) > 0) ? ((x) * 4096.0f + 0.5f) : ((x) * 4096.0f - 0.5f)))
#endif

#ifndef DEG
#define DEG(d) ((int)(((d) > 0) ? ((d) * 65536.0f / 360.0f + 0.5f) : ((d) * 65536.0f / 360.0f - 0.5f)))
#endif

#ifndef GX_RGB
#define GX_RGB(r, g, b) ((u16)(((r) << 0) | ((g) << 5) | ((b) << 10)))
#endif

#endif
