/* Hand-edited, against evidence. This file used to carry the
 * "AUTO-GENERATED ... by tools/gen_header.py" banner, which was never true --
 * see notes/runbook-type-reconstruction.md section 2.
 *
 * class Message: 15 matched functions, 1 evidenced field.
 * Offsets/widths are observed, not guessed. Gaps are explicit padding.
 * Field NAMES are placeholders - renaming cannot change codegen.
 *
 * Message is NOT polymorphic -- no RTTI record, no vtable, no ctor or dtor -- so
 * the key-function rule (runbook section 7) does not apply and its methods migrate
 * freely. They are STATIC: the ROM bodies take no `this` and drive a set of file
 * globals (gMsgBoxOpen and its neighbours). */
#ifndef MESSAGE_H
#define MESSAGE_H
#include "types.h"

/* gMsgState (and gVsMsgState, the VS box's copy): the step Message::Update
   runs while a message box is open. MeasureLine and LayoutLine pick the next
   one from the control byte that ends the line. */
#define MSG_STATE_IDLE          0
#define MSG_STATE_LAYOUT        1 /* lay out the next line */
#define MSG_STATE_DRAW_LINE     2 /* draw it, then MSG_STATE_LAYOUT */
#define MSG_STATE_SCROLL        3 /* scroll up a line over 16 frames */
#define MSG_STATE_CHOICE_ROW    4 /* two choices side by side (left/right) */
#define MSG_STATE_CHOICE_COLUMN 5 /* two choices one above the other */
#define MSG_STATE_CHOICE_3      6 /* three choices, the stylus drags the cursor */
#define MSG_STATE_WAIT_PAGE     7 /* the blinking marker: a press shows the next page */
#define MSG_STATE_WAIT_CLOSE    8 /* the last page: a press closes the box */
#define MSG_STATE_CLOSED        9
#define MSG_STATE_FIRST_WAITING MSG_STATE_CHOICE_ROW /* the states from here on wait for the player; the ones below lay out and draw */

/* gLoadedFontKind (LoadFont's argument): which layer the text is drawn on. */
#define MSG_FONT_KIND_MAIN_BG3 0 /* the main screen's BG3, the usual box */
#define MSG_FONT_KIND_SUB_BG1  1 /* the sub screen's BG1 */
#define MSG_FONT_KIND_MAIN_BG1 2 /* the main screen's BG1, glyphs composed in a work buffer */

/* The number text code (AddNumber, AddNumberVS): its mode byte picks what is counted, and the
   number prints as MSG_NUMBER_DIGITS decimal digits, leading zeros dropped. */
#define MSG_NUMBER_STARS_LEFT           0 /* the code's base minus the stars collected */
#define MSG_NUMBER_RABBITS_CAUGHT       1
#define MSG_NUMBER_GLOWING_RABBITS_LEFT 2 /* the code's base minus the glowing rabbits found */
#define MSG_NUMBER_DIGITS               3

/* The text codes (the byte after MSG_CODE_ESCAPE's length) and, for the number code, the
   argument that prints a player's name instead of a count (VS mode). */
#define MSG_TEXT_CODE_NUMBER    1
#define MSG_TEXT_CODE_CHOICE    2
#define MSG_TEXT_CODE_CHAR_PAIR 3
#define MSG_NUMBER_PLAYER_NAME  1
/* A glyph code is a byte; the VS name code tables hold this many. A name character the
   tables lack prints as MSG_CHAR_UNKNOWN. */
#define MSG_NUM_GLYPH_CODES     256
#define MSG_CHAR_UNKNOWN        0x47
/* GetLanguageIndexVS: the VS text tables' order. */
#define VS_LANGUAGE_ENGLISH     0
#define VS_LANGUAGE_FRENCH      1
#define VS_LANGUAGE_GERMAN      2
#define VS_LANGUAGE_ITALIAN     3
#define VS_LANGUAGE_SPANISH     4

/* The control bytes of a message's text. */
#define MSG_CODE_LINE_END 0xfd /* ends the line */
#define MSG_CODE_ESCAPE   0xfe /* a text code and its arguments follow */
#define MSG_CODE_END      0xff /* ends the message */

/* gMsgChoiceMode, set by the choice text code: the state LayoutLine picks once
   the last line is drawn. */
#define MSG_CHOICE_MODE_ROW    1 /* MSG_STATE_CHOICE_ROW */
#define MSG_CHOICE_MODE_3      2 /* MSG_STATE_CHOICE_3 */
#define MSG_CHOICE_MODE_COLUMN 3 /* MSG_STATE_CHOICE_COLUMN */

/* Message ids of the stage and menu screens (gCurrentMsgId); MSG_SOUND_MODES
   is the first of the three sound modes, MSG_YES is followed by "no". */
#define MSG_PAUSE_COURSE    0x277
#define MSG_LEVEL_CLEAR     0x27a
#define MSG_GAME_OVER       0x27d /* and its second line, the next message */
#define MSG_CONTROLLER_MODE 0x280
#define MSG_SOUND_MODES     0x284
/* The texts the pause screens draw, in the order Message::Display and DisplayPauseText
   draw them (rows 5, 10, 15 and 20 of the sub screen map). */
#define MSG_PAUSE_TEXT_A    0x276
#define MSG_PAUSE_TEXT_B    0x279
#define MSG_PAUSE_TEXT_C    0x28b /* also the last line of DisplayPauseText */
#define MSG_PAUSE_TEXT_D    0x28f
/* DisplayOptionsMenuText: the two texts at row 12, then the line at row 20. */
#define MSG_OPTIONS_MENU_LINES  0x287
#define MSG_OPTIONS_MENU_FOOTER 0x283
/* The course title screens (DrawCourseTitle, DisplayCourseNameForStarSelect). */
#define MSG_COURSE_LABEL           0x28d /* the word the course number follows */
#define MSG_COURSE_SUBTITLE        0x28e /* the line under a main course's title and name */
#define MSG_STAR_LINE_NON_MAIN     0x21d /* the star line's text of a course past the fifteen main ones */
#define MSG_CLEAR_LINE             0x28c /* the last line of the level-clear title */
#define MSG_CLEAR_LINE_BOWSER_EX   0x2b3 /* the same, for the Bowser and Ex courses */
/* The texts of the signposts: their boxes open with the sign's sound and the black arrow. */
#define MSG_FIRST_SIGN      0x2a
#define MSG_END_OF_SIGNS    0x83
#define MSG_QUIT_MENU       0x290
#define MSG_YES             0x293
#define MSG_SAVING          0x295
#define MSG_SAVED           0x296
#define MSG_DONT_SAVE       0x297
#define MSG_ERASE_ALL_CONFIRM       0x29a /* the boot screen's erase prompt */
#define MSG_ERASE_ALL_FINAL_CONFIRM 0x29b
#define MSG_ERASING_ALL             0x29c
#define MSG_ERASED_ALL              0x29d
/* The screen entry of the cleared message layers: a blank tile. */
#define MSG_BLANK_TILE      0x2ff
/* Message tables indexed by course (enum Course, Sublevel.h). */
#define MSG_NUM_MAIN_COURSES    0xf  /* COURSE_KOOPA1: the fifteen main courses come first */
#define MSG_FIRST_SECRET_COURSE 0x15 /* COURSE_PEACH_SLIDER, after the Bowser and Ex courses */
#define MSG_COURSE_NAMES    0x196 /* + course */
#define MSG_STAR_NAMES      0x1b3 /* + course * 7 + star */
#define MSG_CREDITS         0x24e /* + the credit text's index */
#define MSG_SAVE_AUTO_CLOSE_FRAMES 60 /* DisplaySaving: the box saves at once, then closes */
/* Message glyphs drawn by code. */
#define MSG_CHAR_STAR       0xf0
#define MSG_CHAR_STAR_EMPTY 0xf1
#define MSG_CHAR_SPACER     0x4d /* added as a gap: before each choice's text, and before the course number */
/* The text layer's glyph tiles start this far into the BG character base. */
#define MSG_GLYPH_CHAR_OFFSET 0x4000
#define MSG_GLYPH_CHAR_SIZE   0x2000
#define MSG_GLYPH_CHAR_SIZE_EXTENDED 0x3000 /* the tile clear of a box (OpenMessage, OpenMessageVS), and of two VS screens */
#define MSG_SCREEN_SIZE       0x800 /* a 256x256 text screen, in bytes */
/* The text layers' tile geometry. A tile is MSG_TILE_PX pixels wide; a text screen
   map is MSG_MAP_COLUMNS tiles wide, and a line of text is two tile rows, the
   second one MSG_MAP_COLUMNS entries after the first. */
#define MSG_TILE_PX           8
#define MSG_TILE_PX_MASK      7 /* the pixel within a tile: x & MSG_TILE_PX_MASK */
#define MSG_PX_TO_TILES(px)   (((px) + MSG_TILE_PX_MASK) / MSG_TILE_PX) /* tile columns a width covers */
#define MSG_MAP_COLUMNS       0x20
#define MSG_MAP_POS(row, col) ((row) * MSG_MAP_COLUMNS + (col)) /* index into a text screen map */
#define MSG_SCREEN_WIDTH      256 /* the DS screen, in pixels */
#define MSG_SCREEN_CENTER_X   0x7f /* the screen's centre column, as the box rectangle takes it */
/* Tile numbers: the glyph tiles start MSG_GLYPH_CHAR_OFFSET bytes into the character
   base, 32 bytes a tile. The BG2 lines (Message_DrawLineBG2) and the star-select name
   strip start 0x80 tiles later. */
#define MSG_GLYPH_FIRST_TILE  0x200
#define MSG_GLYPH_SECOND_BLOCK_TILE 0x280
/* The box opens from this point (gMsgBoxWinLeft/Top at the start of the opening animation). */
#define MSG_BOX_OPEN_FROM_X   MSG_SCREEN_CENTER_X
#define MSG_BOX_OPEN_FROM_Y   0x87
#define MSG_COURSE_NAME_SKIP_BYTES 3 /* a course name's text starts with a three-byte code, skipped */
#define MSG_BOX_BORDER_TILES  2 /* a box is its text plus one border tile each side */
/* Where the bank's pieces start, from the bank base (MessageBank.h): the info section
   follows the 0x20-byte header, the text follows the data section's 8-byte header. */
#define MSG_BANK_INFO_OFFSET  0x20
#define MSG_BANK_TEXT_OFFSET  0x28
#define MSG_BANK_ENTRIES_OFFSET 0x30
/* Glyph tiles: 4 bits a pixel, so a tile is MSG_TILE_BYTES bytes, a word for each of its
   eight pixel rows. A glyph is two tiles (MSG_GLYPH_HEIGHT rows). The font sheet is
   MSG_FONT_SHEET_COLUMNS tiles wide and a glyph code picks its tile pair: the low five
   bits the column, the high three the row pair. The large font sheet (LoadFont decompresses
   it MSG_LARGE_FONT_CHAR_OFFSET bytes in) is 16 glyphs wide: the code's low nibble is the
   column, the high one the row. */
#define MSG_TILE_BYTES        0x20
#define MSG_TILE_WORDS        8
#define MSG_GLYPH_HEIGHT      16
#define MSG_TILE_PAIR_BYTES   0x40
#define MSG_GLYPH_BUFFER_BYTES 0xf00 /* the line's glyph words: gMsgGlyphBuffer, gVsMsgGlyphBuffer */
#define MSG_FONT_SHEET_COLUMNS 0x20
#define MSG_FONT_COL_MASK     0x1f
#define MSG_FONT_ROW_MASK     0xe0
#define MSG_LARGE_FONT_COL_MASK 0xf
#define MSG_LARGE_FONT_ROW_MASK 0xf0
#define MSG_LARGE_FONT_CHAR_OFFSET 0x8000
/* The choice box: the stick must pass MSG_STICK_THRESHOLD to move the cursor, which sits
   MSG_CURSOR_OFFSET_X / _Y pixels in from the box's corner. The stylus drags the
   three-choice cursor: MSG_TOUCH_STEP_PX pixels per choice, up to MSG_TOUCH_DRAG_MAX. */
#define MSG_STICK_THRESHOLD   0x80
#define MSG_CURSOR_OFFSET_X   12
#define MSG_CURSOR_OFFSET_Y   14
#define MSG_TOUCH_STEP_PX     8
#define MSG_TOUCH_DRAG_MAX    16
#define MSG_VS_CHOICE_CHAR_PX 9 /* VS choice positions count characters, drawn this wide */
/* The next-page marker sits this far in from the box's bottom-right corner. */
#define MSG_WAIT_MARKER_INSET_X 6
#define MSG_WAIT_MARKER_OFFSET_Y 2
/* UpdateWindow: the closing window is pushed in this far a frame, and the opening one
   reports which edges have arrived. */
#define MSG_BOX_CLOSE_STEP_X  7
#define MSG_BOX_CLOSE_STEP_Y  5
#define MSG_OPEN_LEFT_ARRIVED 1
#define MSG_OPEN_TOP_ARRIVED  2
/* The choice cursor blinks while gGlobalTimer has this bit (scaled by gFrameStep). */
#define MSG_CURSOR_BLINK_FRAMES 0x10
#define MSG_CHOICE_LINE_PX    16 /* a choice line is two tile rows */
/* Sound::ChangeMusicVolume's ramp rate (fx32) when a box ducks the music to
   MSG_TALK_MUSIC_VOLUME, and the slower one that brings it back. */
#define MSG_TALK_MUSIC_VOLUME  SOUND_VOLUME_HALF
#define MSG_MUSIC_DUCK_RATE    0xc999
#define MSG_MUSIC_RESTORE_RATE 0x64cc
#define MSG_STARS_PER_COURSE   7 /* MSG_STAR_NAMES holds seven names a course */
/* The page scroll (MSG_STATE_SCROLL) moves the text up MSG_SCROLL_ROWS pixel rows a
   frame, until gMsgScrollStep has counted a whole glyph (MSG_GLYPH_HEIGHT rows). */
#define MSG_SCROLL_ROWS       4
/* The VS message bank (Message3.cpp). */
#define VS_MSG_YES            0xf  /* followed by "no" */
#define VS_MSG_OPTIONS_MENU_FOOTER 8
#define VS_MSG_OPTIONS_MENU_LINES  0xc /* and the next: the two lines at row 12 */
#define VS_MSG_RECRUIT        0x18 /* DisplayRecruitTextVS: drawn above the player list */
#define VS_MSG_WINNER         0x20 /* DisplayWinnerTextVS: the round winner's line */
/* DisplayMessageVS clears MSG_GLYPH_CHAR_SIZE_EXTENDED bytes of tiles, not MSG_GLYPH_CHAR_SIZE, for these two. */
#define VS_MSG_EXTRA_TILES_A  0x13
#define VS_MSG_EXTRA_TILES_B  0x15
#define VS_MSG_INDENT_PX      12 /* DrawCenteredLinesVS draws those two lines indented this far */
#define VS_MSG_SOUND_MODES    9 /* + the sound mode */

/* fwd */
struct msg;
struct Message {
    u8 pad_000[0x196];
    u8 pad_196; /* 0x196 */
#ifdef __cplusplus
    /* methods */

    /* Static -- no `this`; see the header note. Parameter types are read off the
       mangled name: `Et` is u16, `Eth` is (u16, u8). */
    static void Display(u32 msg);
    static void PrepareTalk();
    static void EndTalk();
    /* The parameter is unnamed on purpose. In mwccarm a named parameter in a
       class-scope declaration takes a number from the counter that names the
       compiler's @NNN temporaries, so naming it would renumber every TU
       that includes this header, and the TU manifests pin those numbers. */
    static void AddChar(u8);
    static void AddCharVS(u8);
    /* Text-code handlers (MSG_GEN_TEXT_FUNCS) and the line layout pass. */
    static void AddChoice();
    static void AddChoiceVS();
    static void AddCharPair();
    static void AddCharPairVS();
    static void LayoutLine();
    static void LayoutLineVS();
    static int UpdateWindow();
    static void Update();
    static void ResetAllGlobals();
    static void DisplaySaveMenuText(u16 msgID);
    static void DisplayLevelClearText(u16 msgID, u8 course);
    static void SetTextGlobals();
    static void SetTextGlobalsVS();
    static void LoadText();

    /* The rest of the display entry points. `Et` is u16, `Eth` is (u16, u8),
       `Ej` is u32 -- all read off the mangled name.

       The DrawCourseTitle disagreement this used to record is SETTLED. Both callers
       declared that one function locally and differently -- `signed char` here,
       `unsigned char` in DisplayPauseText, both returning `int` -- and neither matched
       its definition, `void DrawCourseTitle(u32)`. Each local declaration had been shaped
       to its own call site's argument, so no conversion was ever emitted: all five
       spellings tested byte-match at both sites, and the byte gate could not decide it.
       Settled on the definition instead, and moved to decl_common.h so there is one.

       The two Message methods' OWN char parameter is a separate question. Both are
       `Eth` (u8): DisplayLevelClearText used to be spelled `Eta` (s8), but its one
       caller narrows the course with `and 0xff`, which only a u8 parameter emits. */
    static void DisplayText(int msgID);
    static void DisplaySaving(u16 msgID);
    static void DisplayPauseText(u16 msgID, u8 course);
    static void DisplayVsExitText(u16 msgID);
    static void DisplayPauseTextVS(u16 msgID);
    static void DisplayDontSaveText(u16 msgID);
    static void DisplayDontSaveTextVS(u16);
    static void DisplaySaveStatusText(u16 msgID);
    static void DisplayOptionsMenuText(s16 msgID);
    static void DisplayOptionsMenuTextVS(s16);
    static void DisplayControllerModeText(u16 msgID);
    static void DisplayStarNameForStarSelect(u32 star);
    static void DisplayCourseNameForStarSelect(u32 course);
    static void LoadTextVS();

    /* Helpers; the func_ ones have no name yet. Static, like the rest of
       Message: the bodies drive the message globals and do not read this. Parameters are unnamed
       so this declaration does not renumber @NNN in includers. */
    static void DisplayBootConfirmText(int);
    static void DisplayGameOverText(short);
    static void DisplayCenteredMessage(int);
    static void DrawCenteredLines(int, int);
    static void DrawCourseTitle(u32);
    static void DisplayThreeLines(int);
    static void ResetGlobals();
    static void CloseDemoMessage();
    static void DisplayCreditText(int);
    static void ResetSubBg0ScreenMap();
    static void OpenDemoMessage();
    static void OpenMessage(int);
    static int ShouldLowerMusic();
    static void OpenObjectMessage(s16);
    static void AddNumber();
    static void ScrollText();
    static void DrawGlyphRun(int);
    static void DrawLine(int);
    static void MeasureLine(int);
    static void LoadPlayerNameVS(int);
    static void AddNumberVS();
    static void ScrollTextVS();
    static void BlitGlyphVS(int, int, u32, void *);
    static void DrawGlyphRunVS(int);
    static void DrawLineVS(int);
    static void MeasureLineVS(void *);
    static int UpdateWindowVS();
    static void UpdateVS();
    static void UpdateOpenMessageVS();
    static void DisplayWinnerTextVS(int);
    static void DisplayPlayerNameVS(int, int, int);
    static void ClearTextLayerVS(int);
    static void DrawPlayerNameVS(int, int, int);
    static void DisplayRecruitTextVS();
    static void DisplayMessageVS(int, int, short, int);
    static void DisplayCenteredMessageVS(int);
    static void DisplayControlSettingsTextVS(int);
    static void DrawCenteredLinesVS(int, int);
    static void ResetGlobalsVS();
    static void OpenMessageVS(int);
#endif
};

#endif
