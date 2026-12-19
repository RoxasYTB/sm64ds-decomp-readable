#ifndef DSMT_MESSAGE_WINDOW_H
#define DSMT_MESSAGE_WINDOW_H

#include "base_types.h"
#include "menu/core/settings_screen.h"

typedef struct Ov007MessageWindow {
    s32 kind;
    s32 state;
    s32 timer;
    s32 scale;
    s32 textDrawn;
    s32 pad_14;
    s32 textLine;
} Ov007MessageWindow;

typedef char Ov007MessageWindow_size_must_be_0x1c[sizeof(Ov007MessageWindow) == 0x1c ? 1 : -1];

typedef struct Ov007MessageRange {
    u16 firstId;
    u16 firstIndex;
} Ov007MessageRange;

#ifdef __cplusplus
extern "C" {
#endif

extern Ov007MessageWindow gMessageWindow;
extern char gMessageBankName[48];
extern const s16 gMessageWindowShowFrames[14];
extern const s32 gMenuTextPlaneSizes[3];
extern const s32 gSoundModeMessageIds[3];
extern const u16 gMenuFontPalette[6];
extern const u16 gMessageWindowMessageIds[14];
extern const u32 gGlyphKeepMasks[9];
extern const u32 gTextColorMasks[16];
extern const u8 gDigitGlyphs[12];
extern const u8 gMessageWindowFirstLines[80];
extern const u8 gSlotHeadingGlyphs[4];
extern s32 gMenuTextColor;
extern u8 gGlyphWidths[256];
extern Ov007MessageRange sObjectMessageRanges[];
extern u16 gGlyphSheetFirstTile;

int MessageWindow_IsOpen(void);
int MessageWindow_IsShown(void);
void *MenuText_GetMainScreen(void);
void *MenuText_GetSourceScreen(void);
void *MenuText_GetSubScreen(void);
void MenuText_DrawRecordBoard(int slot, Ov007Settings *settings, int alt);
void MenuText_ScrollRecordBoard(int n);
void MessageWindow_Close(void);
void MessageWindow_Open(int kind);

#ifdef __cplusplus
}
#endif

int MenuText_MessageIDToIndex(int id);
int MessageWindow_GetKind(void);
void MenuText_ClearMainPlane(void);
void MenuText_DrawGlyph(int plane, int glyph);
void MenuText_DrawNumber(int plane, int value);
void MenuText_DrawSlotHeading(int plane, int slot);
void MenuText_DrawString(int plane, u8 *s, int mode);
void MenuText_Init(void *unused, void *sheet, int baseTile, void *plane0, void *plane1, int plane2, void *bank);
void MenuText_LoadFontPalette(void);
void MenuText_RepeatGlyph(int plane, int glyph, int n);
void MessageWindow_Create(int camera, int texture, int language);
void MessageWindow_Destroy(void);
void MessageWindow_Draw(void);
void MessageWindow_LayoutFrame(void);
void MessageWindow_SetClosed(void);
void MessageWindow_Start(int kind, int state);
void MessageWindow_Update(void);

#endif
