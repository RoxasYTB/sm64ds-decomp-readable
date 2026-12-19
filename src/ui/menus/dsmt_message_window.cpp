//cpp
/* dsmt_message_window -- ov007 unit: 27 functions, .text only.
 *
 * The title menu's message window and its text renderer. ov007 is the title
 * and file-select menu program that dScDSMT_c hosts; outside dScDSMT_c it
 * has no ROM RTTI or vtable, so no class name is claimed and the file keeps
 * the unit<addr> name.
 *
 * What the code does. The text renderer draws a string of the menu's
 * message bank into one of three 4bpp character planes
 * (gMenuTextPlanes[0..2]) one glyph at a time: MenuText_DrawGlyph blits
 * one 8x16 glyph of the glyph sheet at the cursor (column
 * gMenuTextColumn in pixels, line gMenuTextLine in tile rows) in
 * the current colour (gMenuTextColor) and advances the cursor by the
 * glyph's width; MenuText_RepeatGlyph repeats one glyph, MenuText_DrawString
 * draws a 0xff-terminated string (0xfd breaks the line) left-aligned,
 * centred or right-aligned, MenuText_DrawNumber draws a number of up to
 * three digits and MenuText_DrawSlotHeading a slot heading.
 * MenuText_MessageIDToIndex maps a message id to the bank's message index
 * through the arm9 range table at sObjectMessageRanges. MenuText_Init binds the
 * bank, the glyph sheet and the planes and lays out the three BG screens
 * (gMenuTextSourceScreen / gMenuTextSubScreen / gMenuTextMainScreen, which MenuText_GetSourceScreen
 * / GetSubScreen / GetMainScreen hand out); MenuText_LoadFontPalette loads
 * the font palette.
 *
 * The message window is two Ov007Sprites, a tiled frame and a translucent
 * fill, built by MessageWindow_Create and freed by MessageWindow_Destroy.
 * MessageWindow_Open opens it for a message kind (placing and sizing the
 * frame, MessageWindow_LayoutFrame laying out the frame's tile map),
 * MessageWindow_Update runs it each frame (grow, hold, show, shrink) and
 * draws the message once the window is nearly open, MessageWindow_Close
 * starts closing it and MessageWindow_Draw draws it. DrawSoundAndBacklightText
 * draws the file-select header and MenuText_DrawRecordBoard the record board;
 * MenuText_ScrollRecordBoard scrolls the record board through planes 0 and 1.
 *
 * Edges. The bss block from gGlyphSheetFirstTile on and the screens
 * gMenuTextSourceScreen, gMenuTextSubScreen and gMenuTextMainScreen, the
 * .data words and the .rodata tables gSlotHeadingGlyphs up to
 * gMessageWindowFirstLines are referenced by the functions from
 * MenuText_ClearMainPlane up to MenuText_MessageIDToIndex and by nothing
 * else in the overlay. The previous function, MenuEffect_AllocTextureVram,
 * ends dsmt_menu_effect (bss gMenuEffectPaletteVramHigh up to
 * gGlyphSheetFirstTile). MenuText_MessageIDToIndex touches no overlay
 * data; it sits between this block's last user and dsmt_picker_scene, whose start
 * edge leaves it out, and every caller of it is here.
 *
 * Code generation. Each place where a shape is load-bearing says so.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 * The MenuText_ and MessageWindow_ names are
 * coined from the bodies (MessageWindow after the in-tree
 * Ov007MessageWindow); the ones still called from files in open PRs keep
 * their ROM names.
 */
#include "types.h"
#include "nitro/gx/gx_load.h"
#include "Ov007Sprite.h"
#include "Ov007Settings.h"
#include "Ov007Work.h"
#include "nitro/mi/memory.h"
#include "menu_sound_ids.h"

#define MENU_GLYPH_SPACE      0x4d /* the 4-pixel space */
#define MENU_GLYPH_UNKNOWN    0x47 /* the dash drawn for "no slot" */
#define MENU_UNKNOWN_DASHES   5    /* how many of them */
#define MENU_STRING_BREAK     0xfd /* line break inside a message string */
#define MENU_STRING_END       0xff /* string terminator */
#define MENU_SPACE_WIDTH      4
#define MENU_PLANE_WIDTH      256  /* pixels in one text plane line */
#define MENU_GLYPH_ROWS       16   /* pixel rows in one glyph */
#define MENU_TILE_PAIR_WORDS  0xf8 /* words from the end of a glyph's first tile to its second (one sheet row, less the tile) */
#define MENU_NUMBER_DIGIT_PX  7    /* advance of one digit of MenuText_DrawNumber */
#define MENU_SLOT_HEADING_MSG 0x1f63
#define MENU_MSG_RANGE_LAST   0x1f40 /* ids from here on use the last range-table entry */
#define MENU_SCREEN_BYTES     0x600  /* one 32x24 BG screen map */
#define MENU_TEXT_SCREEN_ROWS 24     /* rows of that screen map */
#define MENU_TEXT_PALETTE     0xf    /* BG palette the text tiles use */
#define MENU_FONT_PLTT_OFFSET 0x1f6  /* byte offset of colours 0xb..0xf of palette 15, the text colours */
#define MENU_FONT_PLTT_SIZE   10     /* bytes loaded there */
#define MENU_STRING_MAX       0x100  /* longest line DrawString lays out */
#define MENU_NUMBER_DIGITS    3
#define MENU_TILE_ROWS        8      /* pixel rows of a tile */
#define MENU_TILE_WORDS       8      /* words of a 4bpp tile */
#define MENU_PLANE_ROWS       0x17   /* tile rows of one text plane */
#define MENU_PLANE_ROW_WORDS  0x100  /* words of one tile row of a plane */
#define MENU_PLANE_ROW_BYTES  0x400  /* bytes of one tile row of a plane */
#define MENU_BOARD_ROWS       0x24   /* tile rows of the record board plane */
#define MENU_PLANE_BOARD      2      /* the off-screen plane DrawRecordBoard draws into */
#define MENU_GLYPH_ONE        1      /* digit one: drawn 2 pixels in */
#define MENU_ONE_KERN         2

/* Text colours (gTextColorMasks index; palette 15). */
#define MENU_TEXT_COLOR_SELECTED   0xb /* the file-select header's lit option */
#define MENU_TEXT_COLOR_UNSELECTED 0xc /* its dimmed option */
#define MENU_TEXT_COLOR_ICON       0xd /* star and coin glyphs */
#define MENU_TEXT_COLOR_DEFAULT    0xe
#define MENU_TEXT_COLOR_WINDOW     0xf /* the message window's text */

/* Glyphs the record board draws. */
#define MENU_GLYPH_COIN  0xee
#define MENU_GLYPH_TIMES 0xef
#define MENU_GLYPH_STAR  0xf0

/* DrawString's alignment modes: the column is the start, middle or end of the line. */
#define MENU_STRING_CENTER 0
#define MENU_STRING_LEFT   1
#define MENU_STRING_RIGHT  2

/* Record board layout (MenuText_DrawRecordBoard): lines of the board and the columns, px. */
#define BOARD_LINES            18
#define BOARD_LINE_HEADING     0
#define BOARD_LINE_SUBHEADS    1
#define BOARD_LINE_LEVEL_1D    0x11
#define BOARD_FIRST_COURSE_LINE 2
#define BOARD_COURSES_PER_SLOT 0xf
#define BOARD_COL_HEADING      0x5d
#define BOARD_COL_SUBHEAD_LEFT 0x30
#define BOARD_COL_RIGHT        0xc0 /* the right-hand heading, and the coin record */
#define BOARD_COL_LEVEL_1D     0xc
#define BOARD_COL_COURSE       6
#define BOARD_COL_STARS        0x9c
#define BOARD_MAX_STARS_SHOWN  7    /* the per-course star count is clamped to this */
/* Course record bytes in a slot's records: three tables of one byte per slot and course. */
#define BOARD_OFFSET_STARS      0x11
#define BOARD_OFFSET_COINS      0x3e
#define BOARD_OFFSET_FIRST_STAR 0x6b
/* Message ids the board prints. */
#define BOARD_MSG_SUBHEAD_LEFT      0x1f57
#define BOARD_MSG_SUBHEAD_RIGHT     0x1f58
#define BOARD_MSG_SUBHEAD_RIGHT_ALT 0x1f62
#define BOARD_MSG_LEVEL_1D          0x13b0
#define BOARD_MSG_FIRST_COURSE      0x1388
#define MENU_MSG_BACKLIGHT_ON       0x1f51
#define MENU_MSG_BACKLIGHT_OFF      0x1f52

/* The sound/backlight header (DrawSoundAndBacklightText): columns and lines. */
#define HEADER_SOUND_COL     0xac
#define HEADER_SOUND_LINE    4
#define HEADER_BACKLIGHT_ON_COL  0x8c
#define HEADER_BACKLIGHT_OFF_COL 0xcc
#define HEADER_BACKLIGHT_LINE    0xa

/* Message window frame sizes by kind group, px (the position is in MessageWindow_Open). */
#define MSGWIN_NOTICE_WIDTH   192
#define MSGWIN_NOTICE_HEIGHT  88  /* kinds 1, 2, 6, 7, 8 */
#define MSGWIN_PROGRESS_HEIGHT 64 /* kinds 3, 4, 5, 10, 11 (same width) */
#define MSGWIN_CHOICE_WIDTH   200
#define MSGWIN_CHOICE_HEIGHT  104 /* kinds 9 and 12 */
#define MSGWIN_TEXT_SCALE     0xaf0 /* open amount (Q12) from which the text is drawn, and below which it is wiped */
#define MSGWIN_HOLD_FRAMES    60
/* Tile ids in gMessageWindowFrameTiles (0xffff: not drawn). */
#define FRAME_TILE_NONE          0xffff
#define FRAME_TILE_TOP_LEFT      0
#define FRAME_TILE_TOP           1
#define FRAME_TILE_TOP_RIGHT     2
#define FRAME_TILE_LEFT          4
#define FRAME_TILE_RIGHT         6
#define FRAME_TILE_BOTTOM_LEFT   8
#define FRAME_TILE_BOTTOM        9
#define FRAME_TILE_BOTTOM_RIGHT  0xa
#define FRAME_DEPTH              0xffffec04
#define FILL_ALPHA               0x18000
#define FILL_POLYGON_ID          0x1d
#define FRAME_POLYGON_ID         0x1e
#define FILL_POLYGON_ATTR        0x800
#define FRAME_BORDER_PX          2

/* The window's state machine, as MessageWindow_Update steps it. */
enum Ov007MessageWindowState {
    OV007_WINDOW_OPENING = 0, /* scale grows to 0x1000 */
    OV007_WINDOW_HOLDING = 1, /* kinds 1, 2, 6..8: wait 60 frames before showing */
    OV007_WINDOW_SHOWN = 2,   /* closes itself after gMessageWindowShowFrames[kind] frames, if set */
    OV007_WINDOW_CLOSING = 3, /* scale shrinks to 0 */
    OV007_WINDOW_CLOSED = 4
};

/* The window record at gMessageWindow. */
typedef struct Ov007MessageWindow {
    s32 kind;      /* 0x00: the message kind MessageWindow_Open opened */
    s32 state;     /* 0x04: Ov007MessageWindowState */
    s32 timer;     /* 0x08: frames in the holding / shown state */
    s32 scale;     /* 0x0c: Q12 open amount, 0..0x1000 */
    s32 textDrawn; /* 0x10: the message is on plane 0 */
    s32 pad_14;    /* 0x14: cleared by MenuText_ClearMainPlane; no reader found */
    s32 textLine;  /* 0x18: the tile row the message starts on */
} Ov007MessageWindow;

typedef char Ov007MessageWindow_size_must_be_0x1c[sizeof(Ov007MessageWindow) == 0x1c ? 1 : -1];

/* The range table at sObjectMessageRanges: message ids from firstId on map to
 * message indices from firstIndex on. A firstId of 0x1f40 or more ends it. */
typedef struct Ov007MessageRange {
    u16 firstId;
    u16 firstIndex;
} Ov007MessageRange;

extern Ov007MessageRange sObjectMessageRanges[];

extern s32 gMenuTextColor;                /* text colour: gTextColorMasks index */
extern Ov007MessageWindow gMessageWindow; /* the window */
extern u8 gGlyphWidths[];               /* glyph widths in pixels */
extern char gMessageBankName[];             /* the bank's name, passed to the binder */
extern u16 gGlyphSheetFirstTile;          /* the glyph sheet's first tile; 2 bytes, next symbol +4 */
u32 *gGlyphSheet;                /* the glyph sheet, 4bpp tiles */
Ov007Sprite *gMessageWindowFrame;        /* the window frame */
s32 gMenuTextColumn;                 /* text cursor: column in pixels */
s32 gMenuTextLine;                 /* text cursor: line in tile rows */
Ov007Sprite *gMessageWindowFill;        /* the window fill */
struct Ov007Camera *gMessageWindowCamera; /* the camera the window is placed with */
s32 gMenuTextLanguage;                 /* the language: column of gMessageWindowFirstLines */
u32 *gMenuTextPlanes[3];             /* the three character planes */
u16 gMessageWindowFrameTiles[650];            /* the frame's tile map */
u16 gMenuTextSourceScreen[768];            /* BG screen, 32x24 */
u16 gMenuTextSubScreen[768];            /* BG screen copy */
u16 gMenuTextMainScreen[768];            /* BG screen copy */

extern const u8 gSlotHeadingGlyphs[];   /* slot-heading glyphs */
extern const u8 gDigitGlyphs[];   /* digit glyphs */
extern const u16 gMenuFontPalette[];  /* font palette, 10 colours */
extern const s32 gSoundModeMessageIds[];  /* file-select header messages */
extern const s32 gMenuTextPlaneSizes[3]; /* plane sizes in bytes */
extern const u16 gMessageWindowMessageIds[];  /* message per window kind */
extern const s16 gMessageWindowShowFrames[];  /* shown-state frames per window kind; 0 stays open */
extern const u32 gGlyphKeepMasks[];  /* keep-masks per pixel offset in a tile */
extern const u32 gTextColorMasks[];  /* colour masks per text colour */
extern const u8 gMessageWindowFirstLines[80]; /* first text line per kind and language */

extern "C" int MenuSound_Play(int sound);
extern void BgScreen_FillTileSequence(unsigned short *dst, int b, int c);
extern "C" void InputLock_Clear(int i);
extern "C" void InputLock_Set(int i);
extern int Math_SplitDigits(int value, int count, char *digits, int base);
extern int MessageBank_GetText(int unused, unsigned int messageIndex);
extern void MessageBank_Unbind(void);
/* local extern: the definition (dsmt_message_bank.cpp) takes two parameters;
 * this call passes the bank's name as a third, which retail never reads. */
struct MessageBank;
extern void MessageBank_Bind(int unused, struct MessageBank *bank, const char *name);

extern "C" void MessageWindow_Close(void);
void MenuText_ClearMainPlane(void);

/* Glyph `glyph`'s advance in pixels; 0x4d is the 4-pixel space. */
static inline int GlyphWidth(int glyph) {
    return glyph == MENU_GLYPH_SPACE ? MENU_SPACE_WIDTH : gGlyphWidths[glyph];
}

/* Returns the message index for message id `id`. */
int MenuText_MessageIDToIndex(int id) {
    int i = 0;
    for (;;) {
        int first = sObjectMessageRanges[i].firstId;
        int next = sObjectMessageRanges[i + 1].firstId;
        if (first <= id && id < next) {
            return sObjectMessageRanges[i].firstIndex + (id - first);
        }
        if (next >= MENU_MSG_RANGE_LAST) {
            return sObjectMessageRanges[i + 1].firstIndex + (id - next);
        }
        i++;
    }
}

/* Draws glyph `glyph` into plane `plane` at the cursor and advances the
 * cursor by its width. Glyph 0x4d is a 4-pixel space; a glyph that would run
 * past column 0x100 is dropped. Each glyph is 8 pixels by 16: its two tiles
 * sit one sheet row apart, and a glyph that starts inside a tile spills its
 * right part into the next tile. */
void MenuText_DrawGlyph(int plane, int glyph) {
    int w;
    u32 pal;
    int adj;
    int pos;
    int row, col;
    u16 tile;
    u16 t;
    int i;
    u32 *dst;
    u32 palmask;
    u32 *src;
    int q, rem;
    int shift;

    pal = gMenuTextColor;
    if (glyph == MENU_GLYPH_STAR || glyph == MENU_GLYPH_COIN)
        pal = MENU_TEXT_COLOR_ICON;

    if (glyph == MENU_GLYPH_SPACE) {
        gMenuTextColumn += MENU_SPACE_WIDTH;
        return;
    }

    w = GlyphWidth(glyph);

    adj = 0;
    if (glyph == MENU_GLYPH_ONE)
        adj += MENU_ONE_KERN;
    w -= adj;
    pos = gMenuTextColumn + adj;
    gMenuTextColumn = pos;
    if (pos >= MENU_PLANE_WIDTH - w)
        return;

    row = glyph >> 5;
    col = glyph - (row << 5);
    tile = (col + (row << 6));
    t = (gGlyphSheetFirstTile + tile);

    q = pos >> 3;
    rem = pos - (q << 3);

    dst = gMenuTextPlanes[plane] + (q + gMenuTextLine * 32) * 8;
    src = gGlyphSheet + t * 8;

    shift = rem * 4;
    palmask = gTextColorMasks[pal];

    for (i = 0; i < MENU_GLYPH_ROWS; i++) {
        u32 s = *src++ & palmask;
        *dst = (*dst & gGlyphKeepMasks[rem]) | (s << shift);
        if (rem != 0) {
            /* Both halves index the const keep-mask table directly; the
               compiler shares the one load. A `mask` local hoists the
               complement out of the loop instead (0x174). */
            u32 *d2 = (dst + MENU_TILE_WORDS);
            *d2 = (*d2 & ~gGlyphKeepMasks[rem]) | (s >> (32 - shift));
        }
        dst++;
        if (i == MENU_TILE_ROWS - 1) {
            dst += MENU_TILE_PAIR_WORDS;
            src += MENU_TILE_PAIR_WORDS;
        }
    }

    gMenuTextColumn += w;
}

/* Draws glyph `glyph` `n` times. */
void MenuText_RepeatGlyph(int plane, int glyph, int n) {
    int i = 0;
    if (n <= 0)
        return;
    do {
        MenuText_DrawGlyph(plane, glyph);
        i++;
    } while (i < n);
}

/* Draws string `s` from the cursor. Each line is laid out first, then drawn
 * left-aligned (mode 1), centred (mode 0) or right-aligned (mode 2) on the
 * starting column; 0xfd ends a line (the next starts two tile rows down) and
 * 0xff ends the string. */
void MenuText_DrawString(int plane, u8 *s, int mode) {
    u8 buf[MENU_STRING_MAX];
    int newline;
    int x0;
    int n;
    int width;
    int i;
    int c;
    int cont;
    int flush;

    newline = 1;
    cont = 1;
    flush = 0;
    x0 = gMenuTextColumn;

    do {
        c = *s;
        if (newline) {
            width = 0;
            n = 0;
            newline = 0;
        }
        switch (c) {
        case MENU_STRING_BREAK:
            newline = 1;
            flush = 1;
            break;
        case MENU_STRING_END:
            cont = 0;
            flush = 1;
            break;
        default:
            buf[n] = c;
            n++;
            width += GlyphWidth(c);
            break;
        }
        if (flush) {
            switch (mode) {
            case MENU_STRING_LEFT:
                gMenuTextColumn = x0;
                break;
            case MENU_STRING_CENTER:
                gMenuTextColumn = x0 - width / 2;
                break;
            case MENU_STRING_RIGHT:
                gMenuTextColumn = x0 - width;
                break;
            }
            for (i = 0; i < n; i++)
                MenuText_DrawGlyph(plane, buf[i]);
            flush = 0;
        }
        if (newline) {
            gMenuTextColumn = x0;
            gMenuTextLine += 2; /* the next line starts two tile rows down */
        }
        s++;
    } while (cont);
}

/* Draws `value` as up to three decimal digits (blank digits are skipped),
 * then moves the cursor 7 pixels per digit drawn. */
void MenuText_DrawNumber(int plane, int value) {
    char buf[3];
    int i;
    int saved;
    int count;
    char *p;
    saved = gMenuTextColumn;
    count = Math_SplitDigits(value, MENU_NUMBER_DIGITS, buf, 10); /* decimal */
    p = buf + MENU_NUMBER_DIGITS - 1;
    for (i = MENU_NUMBER_DIGITS - 1; i >= 0; i--) {
        if (*p >= 0)
            MenuText_DrawGlyph(plane, gDigitGlyphs[*p]);
        p--;
    }
    gMenuTextColumn = saved + count * MENU_NUMBER_DIGIT_PX;
}

/* Draws the heading of save slot `slot`: message 0x1f63 and the slot's
 * glyph, or five dashes for no slot. */
void MenuText_DrawSlotHeading(int plane, int slot) {
    int msg;

    if (slot >= 0) {
        msg = MenuText_MessageIDToIndex(MENU_SLOT_HEADING_MSG);
        msg = MessageBank_GetText(0, msg);
        MenuText_DrawString(plane, (u8 *)msg, 1);

        gMenuTextColumn = gMenuTextColumn + MENU_SPACE_WIDTH;
        MenuText_DrawGlyph(plane, gSlotHeadingGlyphs[slot]);
    } else {
        MenuText_RepeatGlyph(plane, MENU_GLYPH_UNKNOWN, MENU_UNKNOWN_DASHES);
    }
}

/* Lays out the frame's tile map for the frame's size (8-pixel tiles: the
 * corners 0, 2, 8 and 0xa, the edges 1, 4, 6 and 9, the inside 0xffff) and
 * fits the fill inside the frame. The fill values go through volatile
 * locals, the corpus idiom for MIi_CpuClear16's value argument, and the
 * right-edge index's no-op long long round trip is load-bearing. */
void MessageWindow_LayoutFrame(void) {
    volatile u16 v0;
    volatile u16 v1;
    volatile u16 v2;
    int w;
    int h;
    int botrow;
    int i;
    int row;

    {
        Ov007Sprite *frame = gMessageWindowFrame;
        w = frame->width >> 3;
        h = frame->height >> 3;
    }

    v0 = FRAME_TILE_NONE;
    MI_CpuFill16(gMessageWindowFrameTiles, v0, (w * h) << 1);
    v1 = 1;
    MI_CpuFill16(gMessageWindowFrameTiles, v1, w << 1);
    v2 = FRAME_TILE_BOTTOM;
    botrow = (h - 1) * w;
    MI_CpuFill16(gMessageWindowFrameTiles + botrow, v2, w << 1);

    i = 0;
    if (h > 0) {
        row = 0;
        do {
            gMessageWindowFrameTiles[row] = FRAME_TILE_LEFT;
            gMessageWindowFrameTiles[(int)(((long long)row)) + w - 1] = FRAME_TILE_RIGHT;
            i++;
            row += w;
        } while (i < h);
    }

    gMessageWindowFrameTiles[0] = 0;
    gMessageWindowFrameTiles[w - 1] = FRAME_TILE_TOP_RIGHT;
    gMessageWindowFrameTiles[botrow] = FRAME_TILE_BOTTOM_LEFT;
    gMessageWindowFrameTiles[(unsigned int)w * h - 1] = FRAME_TILE_BOTTOM_RIGHT;

    gMessageWindowFill->screenX = gMessageWindowFrame->screenX;
    gMessageWindowFill->screenY = gMessageWindowFrame->screenY;
    gMessageWindowFill->width = (gMessageWindowFrame->width - FRAME_BORDER_PX);
    gMessageWindowFill->height = (gMessageWindowFrame->height - FRAME_BORDER_PX);

    Sprite_SizeForCamera(gMessageWindowFill, gMessageWindowCamera);
    Sprite_PlaceInWorld(gMessageWindowFill, gMessageWindowCamera);
    Sprite_SizeForCamera(gMessageWindowFrame, gMessageWindowCamera);
    Sprite_PlaceInWorld(gMessageWindowFrame, gMessageWindowCamera);
}

/* Starts the window for message kind `kind` in state `state` and clears
 * plane 0. */
void MessageWindow_Start(int kind, int state) {
    volatile int z = 0;
    gMessageWindow.state = state;
    gMessageWindow.kind = kind;
    gMessageWindow.timer = 0;
    gMessageWindow.scale = 0;
    gMessageWindow.textDrawn = 0;
    MI_CpuFillFast(gMenuTextPlanes[0], z, gMenuTextPlaneSizes[0]);
    InputLock_Set(0);
}

/* Marks the window closed. */
void MessageWindow_SetClosed(void) {
    gMessageWindow.kind = 0;
    gMessageWindow.state = OV007_WINDOW_CLOSED;
    InputLock_Clear(0);
}

/* Builds the window's sprites once (the fill: plain translucent quad; the
 * frame: tiled from gMessageWindowFrameTiles with texture `texture`) and resets
 * the window to closed. */
void MessageWindow_Create(int camera, int texture, int language) {
    if (gMessageWindowFill == 0 && gMessageWindowFrame == 0) {
        gMessageWindowFill = Sprite_Create(1);
        gMessageWindowFill->depth = FRAME_DEPTH;
        gMessageWindowFill->alpha = FILL_ALPHA;
        gMessageWindowFill->drawFlags |= SPRITE_DRAW_PLAIN;
        gMessageWindowFill->polygonId = FILL_POLYGON_ID;
        gMessageWindowFill->polygonAttr = FILL_POLYGON_ATTR;
        gMessageWindowFrame = Sprite_Create(1);
        gMessageWindowFrame->depth = FRAME_DEPTH;
        gMessageWindowFrame->polygonId = FRAME_POLYGON_ID;
        gMessageWindowFrame->texColor0 = 1;
        gMessageWindowFrame->drawFlags |= SPRITE_DRAW_TILEMAP;
        gMessageWindowFrame->tilemap = gMessageWindowFrameTiles;
        *gMessageWindowFrame->frames = (void *)texture;
    }
    gMessageWindowCamera = (struct Ov007Camera *)camera;
    gMessageWindow.kind = 0;
    gMessageWindow.state = OV007_WINDOW_CLOSED;
    gMessageWindow.timer = 0;
    gMessageWindow.scale = 0;
    gMessageWindow.textDrawn = 0;
    gMenuTextLanguage = language;
}

/* Unbinds the glyph sheet and the bank and frees the window's sprites. */
void MessageWindow_Destroy(void) {
    // The guard folds away, but it keeps sheet and baseTile alive through
    // propagation, so both addresses load before the zero (ROM: zero in r0,
    // baseTile in r1, sheet in r2). notes/mwccarm-codegen.md 6dh.
    u32 **sheet = &gGlyphSheet;
    u16 *baseTile = &gGlyphSheetFirstTile;
    if (sheet != 0 && baseTile != 0) {
        *sheet = 0;
        *baseTile = 0;
    }
    MessageBank_Unbind();
    if (gMessageWindowFill != 0) {
        Sprite_Destroy(gMessageWindowFill);
        gMessageWindowFill = 0;
    }
    if (gMessageWindowFrame != 0) {
        Sprite_Destroy(gMessageWindowFrame);
        gMessageWindowFrame = 0;
    }
}

/* Binds message bank `bank`, glyph sheet `sheet` (first tile `baseTile`)
 * and the planes (the third optional), clears them, lays out the BG
 * screen and its two copies, and opens no window. The zero values go
 * through volatile locals, the corpus idiom for MIi_CpuClearFast's value
 * argument. */
void MenuText_Init(void *unused, void *sheet, int baseTile, void *plane0, void *plane1, int plane2,
                   void *bank) {
    MessageBank_Bind(0, (struct MessageBank *)bank, gMessageBankName);

    gGlyphSheetFirstTile = baseTile;
    gGlyphSheet = (u32 *)sheet;
    gMenuTextColumn = 0;
    gMenuTextLine = 0;

    gMenuTextColor = MENU_TEXT_COLOR_DEFAULT;

    gMenuTextPlanes[0] = (u32 *)plane0;
    gMenuTextPlanes[1] = (u32 *)plane1;
    gMenuTextPlanes[2] = (u32 *)plane2;

    {
        volatile int v1 = 0;
        MI_CpuFillFast(gMenuTextPlanes[0], v1, gMenuTextPlaneSizes[0]);
    }
    {
        volatile int v2 = 0;
        MI_CpuFillFast(gMenuTextPlanes[1], v2, gMenuTextPlaneSizes[1]);
    }

    if (plane2 != 0) {
        volatile int v3 = 0;
        MI_CpuFillFast(gMenuTextPlanes[2], v3, gMenuTextPlaneSizes[2]);
    }

    BgScreen_FillTileSequence(gMenuTextSourceScreen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    MI_CpuCopyFast(gMenuTextSourceScreen, gMenuTextMainScreen, MENU_SCREEN_BYTES);
    MI_CpuCopyFast(gMenuTextSourceScreen, gMenuTextSubScreen, MENU_SCREEN_BYTES);

    MessageWindow_Start(0, OV007_WINDOW_CLOSED);
    MenuText_ClearMainPlane();
}

/* Loads the font palette into both engines' BG palettes. */
void MenuText_LoadFontPalette(void) {
    GX_LoadBGPltt(gMenuFontPalette, MENU_FONT_PLTT_OFFSET, MENU_FONT_PLTT_SIZE);
    GXS_LoadBGPltt(gMenuFontPalette, MENU_FONT_PLTT_OFFSET, MENU_FONT_PLTT_SIZE);
}

extern "C" void *MenuText_GetMainScreen(void) {
    return gMenuTextMainScreen;
}

extern "C" void *MenuText_GetSubScreen(void) {
    return gMenuTextSubScreen;
}

extern "C" void *MenuText_GetSourceScreen(void) {
    return gMenuTextSourceScreen;
}

/* Draws the record board of save slot `slot` into plane 2 (ov007,
 * 0x360 bytes). Line 0 prints the slot heading and the slot's star count;
 * line 1 prints one of two headings by `alt`; line 0x11 prints the level-0x1d
 * star count. Lines 2..0x10 print one course each: its other-star count
 * (clamped to 7), coin record and first-star marker.
 *
 * The ROM keeps the repeated constants in the frame (0x1c..0x4c) and reloads
 * them at each use; mwcc does that by itself for the literals. Shapes that
 * are load-bearing (re-measured 2026-11-16): `zero` is a volatile local
 * assigned right before the call (the corpus idiom for MIi_CpuClearFast's
 * value argument); `boardLine = 0; cursorLine = 0;` precede the loop so the
 * zero-valued slots store from the counter register; base15 is assigned
 * AFTER the call (a declaration initializer computes it before); the clamp
 * is a ternary, not an if (an if moves the 7's spill store); row/m use `+=`
 * for the ROM's add operand order; the line-1 heading is an if/else inside
 * case 1 (the 0x1f58 chain is the else arm, not part of case 0x11). */
extern "C" void MenuText_DrawRecordBoard(int slot, char *records, int alt) {
    volatile int zero;
    int boardLine;
    int b8, bc, b10;
    int cursorLine;
    int base15;

    zero = 0;
    MI_CpuFillFast(gMenuTextPlanes[2], zero, gMenuTextPlaneSizes[2]);
    base15 = slot * BOARD_COURSES_PER_SLOT;
    gMenuTextColor = MENU_TEXT_COLOR_DEFAULT;

    boardLine = 0;
    cursorLine = 0;
    for (; boardLine < BOARD_LINES; boardLine++) {
        gMenuTextLine = cursorLine;
        switch (boardLine) {
        case BOARD_LINE_HEADING:
            gMenuTextColumn = BOARD_COL_HEADING;
            MenuText_DrawSlotHeading(MENU_PLANE_BOARD, slot);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_SPACE);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_SPACE);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
            MenuText_DrawNumber(MENU_PLANE_BOARD, ((Ov007Settings *)records)->starCounts[slot]);
            break;
        case BOARD_LINE_SUBHEADS:
            gMenuTextColumn = BOARD_COL_SUBHEAD_LEFT;
            MenuText_DrawString(MENU_PLANE_BOARD, (u8 *)MessageBank_GetText(0, MenuText_MessageIDToIndex(BOARD_MSG_SUBHEAD_LEFT)),
                                1);
            if (alt != 0) {
                gMenuTextColumn = BOARD_COL_RIGHT;
                MenuText_DrawString(
                    MENU_PLANE_BOARD, (u8 *)MessageBank_GetText(0, MenuText_MessageIDToIndex(BOARD_MSG_SUBHEAD_RIGHT_ALT)), MENU_STRING_LEFT);
            } else {
                gMenuTextColumn = BOARD_COL_RIGHT;
                MenuText_DrawString(
                    MENU_PLANE_BOARD, (u8 *)MessageBank_GetText(0, MenuText_MessageIDToIndex(BOARD_MSG_SUBHEAD_RIGHT)), 1);
            }
            break;
        case BOARD_LINE_LEVEL_1D:
            gMenuTextColumn = BOARD_COL_LEVEL_1D;
            MenuText_DrawString(MENU_PLANE_BOARD, (u8 *)MessageBank_GetText(0, MenuText_MessageIDToIndex(BOARD_MSG_LEVEL_1D)),
                                1);
            gMenuTextColumn = BOARD_COL_STARS;
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
            MenuText_DrawNumber(MENU_PLANE_BOARD, ((Ov007Settings *)records)->bootArgs->level1dStars[slot]);
            break;
        default: {
            int row = MenuText_MessageIDToIndex(BOARD_MSG_FIRST_COURSE);
            row += boardLine - BOARD_FIRST_COURSE_LINE;
            u8 *m = (u8 *)(base15 + *(int *)records);
            m += boardLine - BOARD_FIRST_COURSE_LINE;
            b8 = m[BOARD_OFFSET_STARS];
            bc = m[BOARD_OFFSET_COINS];
            b10 = m[BOARD_OFFSET_FIRST_STAR];
            gMenuTextColumn = BOARD_COL_COURSE;
            MenuText_DrawString(MENU_PLANE_BOARD, (u8 *)MessageBank_GetText(0, row), 1);
            gMenuTextColumn = BOARD_COL_STARS;
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
            b8 = (b8 >= BOARD_MAX_STARS_SHOWN + 1) ? BOARD_MAX_STARS_SHOWN : b8;
            MenuText_DrawNumber(MENU_PLANE_BOARD, b8);
            gMenuTextColumn = BOARD_COL_RIGHT;
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_COIN);
            MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_TIMES);
            MenuText_DrawNumber(MENU_PLANE_BOARD, bc);
            if (b10 != 0)
                MenuText_DrawGlyph(MENU_PLANE_BOARD, MENU_GLYPH_STAR);
            break;
        }
        }
        cursorLine += 2; /* two tile rows a board line */
    }
}

/* Shows the record board (plane 2) scrolled by `n` tile rows across
 * planes 1 and 0, 0x17 rows each, clearing what it does not cover. */
extern "C" void MenuText_ScrollRecordBoard(int n) {
    volatile int z1, z2, z3, z4;
    if (n < MENU_PLANE_ROWS) {
        int b, a;
        a = MENU_PLANE_ROWS - n;
        b = MENU_BOARD_ROWS - a;
        if (b >= MENU_PLANE_ROWS)
            b = MENU_PLANE_ROWS - 1;
        MI_CpuCopyFast(gMenuTextPlanes[2], gMenuTextPlanes[1] + n * MENU_PLANE_ROW_WORDS, a * MENU_PLANE_ROW_BYTES);
        z1 = 0;
        MI_CpuFillFast(gMenuTextPlanes[1], z1, n * MENU_PLANE_ROW_BYTES);
        MI_CpuCopyFast(gMenuTextPlanes[2] + a * MENU_PLANE_ROW_WORDS, gMenuTextPlanes[0] + MENU_PLANE_ROW_WORDS,
                       b * MENU_PLANE_ROW_BYTES);
        z2 = 0;
        MI_CpuFillFast(gMenuTextPlanes[0] + (b + 1) * MENU_PLANE_ROW_WORDS, z2, (MENU_PLANE_ROWS - b) * MENU_PLANE_ROW_BYTES);
    } else {
        int a = n - (MENU_PLANE_ROWS - 1);
        z4 = 0;
        MI_CpuFillFast(gMenuTextPlanes[1], z4, gMenuTextPlaneSizes[1]);
        z3 = 0;
        MI_CpuFillFast(gMenuTextPlanes[0], z3, a * MENU_PLANE_ROW_BYTES);
        MI_CpuCopyFast(gMenuTextPlanes[2], gMenuTextPlanes[0] + a * MENU_PLANE_ROW_WORDS,
                       (MENU_PLANE_ROWS - a) * MENU_PLANE_ROW_BYTES);
    }
}

/* Draws the file-select header into plane 0 from the boot arguments: the
 * message for soundModeItem, then messages 0x1f51 and 0x1f52 in colours 0xb
 * and 0xc, swapped when backlightOn is clear. */
void Ov007BootArgs::DrawSoundAndBacklightText() {
    int r;
    BgScreen_FillTileSequence(gMenuTextSourceScreen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    BgScreen_FillTileSequence(gMenuTextMainScreen, MENU_TEXT_SCREEN_ROWS, MENU_TEXT_PALETTE);
    {
        volatile int z = 0;
        MI_CpuFillFast(gMenuTextPlanes[0], z, gMenuTextPlaneSizes[0]);
    }
    gMenuTextColor = MENU_TEXT_COLOR_SELECTED;
    gMenuTextColumn = HEADER_SOUND_COL;
    gMenuTextLine = HEADER_SOUND_LINE;
    r = MenuText_MessageIDToIndex(gSoundModeMessageIds[this->soundModeItem]);
    r = MessageBank_GetText(0, r);
    MenuText_DrawString(0, (u8 *)r, 0);
    gMenuTextColumn = HEADER_BACKLIGHT_ON_COL;
    gMenuTextLine = HEADER_BACKLIGHT_LINE;
    if (this->backlightOn != 0) {
        gMenuTextColor = MENU_TEXT_COLOR_SELECTED;
    } else {
        gMenuTextColor = MENU_TEXT_COLOR_UNSELECTED;
    }
    r = MenuText_MessageIDToIndex(MENU_MSG_BACKLIGHT_ON);
    r = MessageBank_GetText(0, r);
    MenuText_DrawString(0, (u8 *)r, 0);
    gMenuTextColumn = HEADER_BACKLIGHT_OFF_COL;
    gMenuTextLine = HEADER_BACKLIGHT_LINE;
    r = gMenuTextColor;
    if (r == MENU_TEXT_COLOR_SELECTED) {
        gMenuTextColor = MENU_TEXT_COLOR_UNSELECTED;
    } else {
        gMenuTextColor = MENU_TEXT_COLOR_SELECTED;
    }
    r = MenuText_MessageIDToIndex(MENU_MSG_BACKLIGHT_OFF);
    r = MessageBank_GetText(0, r);
    MenuText_DrawString(0, (u8 *)r, 0);
}

/* Opens the window for message kind `kind` (0 opens nothing): places and
 * sizes the frame for the kind, picks the first text line for the kind and
 * language, and lays the frame out. */
extern "C" void MessageWindow_Open(int kind) {
    switch (kind) {
    case MSGWIN_NONE:
        return;
    case MSGWIN_FILES_FAILED:
    case MSGWIN_MINIGAMES_FAILED:
    case MSGWIN_COPY_FAILED_FILE_A:
    case MSGWIN_COPY_FAILED_FILE_B:
    case MSGWIN_COPY_FAILED_FILE_C:
        gMessageWindowFrame->screenX = FX32_CONST(128);
        gMessageWindowFrame->screenY = FX32_CONST(98);
        gMessageWindowFrame->width = MSGWIN_NOTICE_WIDTH;
        gMessageWindowFrame->height = MSGWIN_NOTICE_HEIGHT;
        break;
    case MSGWIN_EMPTY_FILE:
    case MSGWIN_COPYING:
    case MSGWIN_COPY_DONE:
    case MSGWIN_ERASING:
    case MSGWIN_ERASE_DONE:
        gMessageWindowFrame->screenX = FX32_CONST(128);
        gMessageWindowFrame->screenY = FX32_CONST(90);
        gMessageWindowFrame->width = MSGWIN_NOTICE_WIDTH;
        gMessageWindowFrame->height = MSGWIN_PROGRESS_HEIGHT;
        gMessageWindow.textLine = HEADER_BACKLIGHT_LINE; /* first text row (the table below overrides it) */
        break;
    case MSGWIN_COPY_CONFIRM:
    case MSGWIN_ERASE_CONFIRM:
        gMessageWindowFrame->screenX = FX32_CONST(128);
        gMessageWindowFrame->screenY = FX32_CONST(110);
        gMessageWindowFrame->width = MSGWIN_CHOICE_WIDTH;
        gMessageWindowFrame->height = MSGWIN_CHOICE_HEIGHT;
        gMessageWindow.textLine = HEADER_BACKLIGHT_LINE; /* first text row (the table below overrides it) */
        break;
    }
    gMessageWindow.textLine = ((const u8(*)[6])gMessageWindowFirstLines)[kind][gMenuTextLanguage];
    MessageWindow_Start(kind, OV007_WINDOW_OPENING);
    MessageWindow_LayoutFrame();
}

/* Q12 product, truncated. */
static inline int MulFx(int a, int b) {
    return (((s64)a * b) >> 12);
}

/* Runs the window for one frame. Opening, it grows by 0x100 a frame and
 * draws the kind's message once it is 0xaf0 open (kinds 5 and 0xb also play
 * a sound); closing, it wipes the message below 0xaf0 and shrinks to closed.
 * Both sprites are scaled by scale * (2 - scale), an ease-out. */
void MessageWindow_Update(void) {
    switch (gMessageWindow.state) {
    case OV007_WINDOW_OPENING:
        if (gMessageWindow.textDrawn == 0) {
            if (gMessageWindow.scale == 0) {
                volatile int zero;
                zero = 0;
                MI_CpuFillFast(gMenuTextPlanes[0], zero, gMenuTextPlaneSizes[0]);
            } else if (gMessageWindow.scale >= MSGWIN_TEXT_SCALE) {
                gMenuTextColor = MENU_TEXT_COLOR_WINDOW;
                gMenuTextColumn = MENU_PLANE_WIDTH / 2; /* centred: DrawString mode 0 */
                gMenuTextLine = gMessageWindow.textLine;
                MenuText_DrawString(0,
                                    (u8 *)MessageBank_GetText(
                                        0, MenuText_MessageIDToIndex(
                                               gMessageWindowMessageIds[gMessageWindow.kind])),
                                    0);
                gMessageWindow.textDrawn = 1;
                if (gMessageWindow.kind == MSGWIN_COPY_DONE) {
                    MenuSound_Play(MENU_SOUND_COPY_COMP);
                } else if (gMessageWindow.kind == MSGWIN_ERASE_DONE) {
                    MenuSound_Play(MENU_SOUND_DEL_COMP);
                }
            }
        }
        gMessageWindow.scale += FX32_CONST(0.0625);
        if (gMessageWindow.scale > FX32_CONST(1.0)) {
            gMessageWindow.scale = FX32_CONST(1.0);
            if (gMessageWindow.kind == MSGWIN_FILES_FAILED ||
                gMessageWindow.kind == MSGWIN_MINIGAMES_FAILED ||
                gMessageWindow.kind == MSGWIN_COPY_FAILED_FILE_A ||
                gMessageWindow.kind == MSGWIN_COPY_FAILED_FILE_B ||
                gMessageWindow.kind == MSGWIN_COPY_FAILED_FILE_C) {
                gMessageWindow.state = OV007_WINDOW_HOLDING;
            } else {
                gMessageWindow.state = OV007_WINDOW_SHOWN;
            }
        }
        break;
    case OV007_WINDOW_HOLDING:
        gMessageWindow.timer += 1;
        if (gMessageWindow.timer >= MSGWIN_HOLD_FRAMES) {
            gMessageWindow.timer = 0;
            gMessageWindow.state = OV007_WINDOW_SHOWN;
        }
        break;
    case OV007_WINDOW_SHOWN:
        if (gMessageWindow.timer == 0 &&
            (gMessageWindow.kind == MSGWIN_COPY_CONFIRM ||
             gMessageWindow.kind == MSGWIN_ERASE_CONFIRM)) {
            InputLock_Clear(0);
        }
        {
            short shownFrames = gMessageWindowShowFrames[gMessageWindow.kind];
            if (shownFrames > 0) {
                gMessageWindow.timer += 1;
                if (gMessageWindow.timer >= shownFrames) {
                    MessageWindow_Close();
                }
            }
        }
        break;
    case OV007_WINDOW_CLOSING:
        if (gMessageWindow.kind == MSGWIN_COPY_CONFIRM || gMessageWindow.kind == MSGWIN_ERASE_CONFIRM) {
            InputLock_Set(0);
        }
        if (gMessageWindow.textDrawn != 0 && gMessageWindow.scale <= MSGWIN_TEXT_SCALE) {
            volatile int zero;
            zero = 0;
            gMessageWindow.textDrawn = 0;
            MI_CpuFillFast(gMenuTextPlanes[0], zero, gMenuTextPlaneSizes[0]);
        }
        gMessageWindow.scale -= FX32_CONST(0.0625);
        if (gMessageWindow.scale < 0) {
            gMessageWindow.scale = 0;
            MessageWindow_SetClosed();
        }
        break;
    case OV007_WINDOW_CLOSED:
    default:
        break;
    }

    if (gMessageWindow.scale > 0) {
        int t = gMessageWindow.scale;
        int ease = MulFx(t, FX32_CONST(2.0) - t);
        gMessageWindowFill->scaleX = gMessageWindowFill->scaleY = ease;
        gMessageWindowFrame->scaleX = gMessageWindowFrame->scaleY = ease;
    } else {
        gMessageWindowFill->scaleX = gMessageWindowFill->scaleY = 0;
        gMessageWindowFrame->scaleX = gMessageWindowFrame->scaleY = 0;
    }
}

/* Starts closing the window. */
void MessageWindow_Close(void) {
    int kind = gMessageWindow.kind;
    gMessageWindow.state = OV007_WINDOW_CLOSING;
    gMessageWindow.timer = gMessageWindowShowFrames[kind];
    gMessageWindow.scale = FX32_CONST(1.0);
}

/* The message kind the window was opened for. */
int MessageWindow_GetKind(void) {
    return gMessageWindow.kind;
}

/* Draws the window: the fill, then the frame. */
void MessageWindow_Draw(void) {
    Sprite_Draw(gMessageWindowFill);
    Sprite_Draw(gMessageWindowFrame);
}

/* Nonzero unless the window is closed. */
extern "C" int MessageWindow_IsOpen(void) {
    return gMessageWindow.state != OV007_WINDOW_CLOSED;
}

/* Nonzero while the window is fully open and showing its message. */
extern "C" int MessageWindow_IsShown(void) {
    return gMessageWindow.state == OV007_WINDOW_SHOWN;
}

/* Clears plane 0. */
void MenuText_ClearMainPlane(void) {
    volatile int x = 0;
    MI_CpuFillFast(gMenuTextPlanes[0], x, gMenuTextPlaneSizes[0]);
    gMessageWindow.pad_14 = 0;
}

extern const u8 gSlotHeadingGlyphs[4] = {
    10,
    11,
    12,
    0,
};
extern const u8 gDigitGlyphs[12] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0,
};
extern const u16 gMenuFontPalette[6] = {
    0x111, 0x68, 0x57ff, 0x7fff, 0x0, 0x0,
};
extern const s32 gSoundModeMessageIds[3] = {
    8016,
    8014,
    8015,
};
extern const s32 gMenuTextPlaneSizes[3] = {
    0x6000,
    0x6000,
    0x9000,
};
extern const u16 gMessageWindowMessageIds[14] = {
    0, 8040, 8041, 8042, 8044, 8045, 8072, 8073, 8074, 8043, 8047, 8048, 8046, 0,
};
extern const s16 gMessageWindowShowFrames[14] = {
    0, -1, -1, 70, 60, 70, -1, -1, -1, -1, 60, 70, -1, 0,
};
extern const u32 gGlyphKeepMasks[9] = {
    0x0, 0xf, 0xff, 0xfff, 0xffff, 0xfffff, 0xffffff, 0xfffffff, 0xffffffff,
};
extern const u32 gTextColorMasks[16] = {
    0x0,        0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666, 0x77777777,
    0x88888888, 0x99999999, 0xaaaaaaaa, 0xbbbbbbbb, 0xcccccccc, 0xdddddddd, 0xeeeeeeee, 0xffffffff,
};
extern const u8 gMessageWindowFirstLines[80] = {
    0,  0,  0,  0,  0,  0,  10, 10, 10, 9,  10, 10, 10, 10, 9,  9,  10, 9,  10, 10,
    10, 10, 10, 9,  10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 9,  10, 10,
    10, 10, 10, 10, 10, 9,  10, 10, 10, 10, 10, 10, 10, 10, 10, 9,  10, 10, 0,  0,
};
s32 gMenuTextColor = 14;
Ov007MessageWindow gMessageWindow = {0x0, 0x4, 0x0, 0x0, 0x0, 0xffffffff, 0x0};
u8 gGlyphWidths[256] = {
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6, 6, 6, 4, 6, 6, 5, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 5, 5, 7, 4, 8, 3, 6, 6, 3, 5, 5, 5, 5, 5, 6, 6, 5, 2, 5, 5, 4, 6, 5, 5, 5, 5, 5, 5,
    5, 5, 6, 6, 6, 6, 5, 6, 3, 3, 3, 3, 7, 6, 6, 0, 7, 0, 3, 6, 6, 9, 6, 6, 6, 9, 6, 5, 7, 0, 6, 0,
    0, 3, 3, 6, 6, 6, 6, 8, 6, 9, 5, 5, 8, 0, 5, 6, 0, 3, 6, 6, 0, 6, 2, 6, 4, 5, 5, 9, 8, 6, 7, 9,
    4, 6, 4, 4, 4, 5, 7, 3, 0, 3, 4, 9, 9, 9, 9, 7, 6, 6, 6, 6, 6, 6, 7, 6, 6, 6, 6, 6, 4, 4, 6, 4,
    7, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 5, 5, 5, 5, 6, 5, 5, 8, 6, 5, 5, 5, 5, 4, 4, 4, 4,
    5, 6, 5, 5, 5, 6, 5, 6, 5, 5, 5, 5, 5, 6, 5, 6, 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 7, 9, 9, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};
char gMessageBankName[48] = {
    0x6d, 0x65, 0x73, 0x73, 0x61, 0x67, 0x65, 0x20, 0x64, 0x61, 0x74, 0x61, 0x00, 0x00, 0x00, 0x00,
    0x4e, 0x43, 0x43, 0x4c, 0xff, 0xfe, 0x00, 0x01, 0x2c, 0x02, 0x00, 0x00, 0x10, 0x00, 0x02, 0x00,
    0x50, 0x41, 0x4c, 0x54, 0x10, 0x02, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
};
