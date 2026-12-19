#ifndef MENU_SOUND_IDS_H
#define MENU_SOUND_IDS_H

/* The title menu's sound slots: the index MenuSound_Play, MenuSound_Stop
 * and MenuSound_KeepLoop take, one per entry of gMenuSoundSeqIds
 * (src/ui/menus/dsmt_menu_sound.cpp). Each slot is named after the
 * NCS_SEQARC_SYSTEM sound effect its table entry plays. Slots
 * MENU_SOUND_FIRST_LOOP and up are the looping sounds. */
#define MENU_SOUND_TITLE_ADVENTURE  0
#define MENU_SOUND_TITLE_VS         1
#define MENU_SOUND_TITLE_RECROOM    2
#define MENU_SOUND_TITLE_CUR_APPER  3
#define MENU_SOUND_TITLE_CUR_MOVE   4
#define MENU_SOUND_TITLE_CONFIG_BUT 5
#define MENU_SOUND_FILE_SELECT      6
#define MENU_SOUND_SCORE_SELECT     7
#define MENU_SOUND_COPY_SRC         8
#define MENU_SOUND_COPY_DST         9
#define MENU_SOUND_OW_YES           10
#define MENU_SOUND_OW_NO            11
#define MENU_SOUND_COPY_CANCEL      12
#define MENU_SOUND_DEL_SELECT       13
#define MENU_SOUND_DEL_YES          14
#define MENU_SOUND_DEL_NO           15
#define MENU_SOUND_COPY_COMP        16
#define MENU_SOUND_DEL_COMP         17
#define MENU_SOUND_BUZZER           18
#define MENU_SOUND_FILEMENU         19
#define MENU_SOUND_TITLE_BUTTON     20
#define MENU_SOUND_TITLE_RETBUTTON  21
#define MENU_SOUND_OPTION_SOUNDMODE 22
#define MENU_SOUND_OPTION_DECIDE    23
#define MENU_SOUND_OPTION_BACKLIGHT 24
#define MENU_SOUND_OPTION_BL_NOCHG  25
#define MENU_SOUND_DECIDE           26
#define MENU_SOUND_CLEAN_CANVAS     27
#define MENU_SOUND_FACE_MARIO       28
#define MENU_SOUND_FACE_YOSSY       29
#define MENU_SOUND_FACE_SUCK_TRG    30
#define MENU_SOUND_FACE_SMALLDOWN   31
#define MENU_SOUND_FACE_UNDO        32
#define MENU_SOUND_FACE_REDO        33
#define MENU_SOUND_FACE_LINE_FINE   34
#define MENU_SOUND_FACE_LINE_HEAVY  35
#define MENU_SOUND_FACE_SNAP        36
#define MENU_SOUND_FACE_GRAB        37
#define MENU_SOUND_STAR_BOUND_0     38
#define MENU_SOUND_STAR_BOUND_1     39
#define MENU_SOUND_STAR_BOUND_2     40
#define MENU_SOUND_FACE_TRANS_ON    41
#define MENU_SOUND_FACE_TRANS_OFF   42
#define MENU_SOUND_ITSME            43
#define MENU_SOUND_ITSME_Y          44
#define MENU_SOUND_MARIO            45
#define MENU_SOUND_YOSSY            46
#define MENU_SOUND_MA_YOSSY         47
#define MENU_SOUND_TITLE_WIPE_IN    48
#define MENU_SOUND_TITLE_WIPE_OUT   49
#define MENU_SOUND_STAR_BOUND_3     50
#define MENU_SOUND_STAR_BOUND_4     51
#define MENU_SOUND_TOUCH_STAR       52
#define MENU_SOUND_TITLE_DRAWLINE   53
#define MENU_SOUND_FACE_SUCK_LV     54
#define MENU_SOUND_FACE_REV_LV      55
#define MENU_SOUND_FACE_EXTEND_LV   56

#define MENU_SOUND_FIRST_LOOP       53 /* MENU_SOUND_TITLE_DRAWLINE */
#define MENU_SOUND_LOOP_COUNT       4
#define MENU_SOUND_COUNT            57

#endif
