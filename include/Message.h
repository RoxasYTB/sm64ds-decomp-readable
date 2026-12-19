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
/* The text layer's glyph tiles start this far into the BG character base. */
#define MSG_GLYPH_CHAR_OFFSET 0x4000
#define MSG_GLYPH_CHAR_SIZE   0x2000
#define MSG_SCREEN_SIZE       0x800 /* a 256x256 text screen, in bytes */
/* The VS message bank (Message3.cpp). */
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
