#ifndef MG_BANNER_IDS_H
#define MG_BANNER_IDS_H

/* The minigame banners: the id Mg_ShowBanner and Mg_SetNextBanner take,
 * one per banner file Mg_LoadBannerFiles loads (src/minigames/d_mg_banner.cpp),
 * named after its msg_*_ncg file. MG_BANNER_NONE shows nothing. */
#define MG_BANNER_RETRY           0
#define MG_BANNER_GIVE_UP         1
#define MG_BANNER_QUIT            2
#define MG_BANNER_LEVEL_CLEAR     3
#define MG_BANNER_GOAL            4
#define MG_BANNER_HI_SCORE        5
#define MG_BANNER_PERFECT         6
#define MG_BANNER_RESULT_HI_SCORE 7
#define MG_BANNER_GAME_OVER       8
#define MG_BANNER_YOU_WIN         9
#define MG_BANNER_TOO_BAD         10
#define MG_BANNER_DRAW            11
#define MG_BANNER_START           12
#define MG_BANNER_LEVEL           13
#define MG_BANNER_TIME_OVER       14
#define MG_BANNER_WHERE           15
#define MG_BANNER_LIKE            16
#define MG_BANNER_HATE            17
#define MG_BANNER_LOVE            18
#define MG_BANNER_DISLIKE         19
#define MG_BANNER_ESPER           20
#define MG_BANNER_SUPER_ESPER     21
#define MG_BANNER_NO_PAIR         22
#define MG_BANNER_ONE_PAIR        23
#define MG_BANNER_TWO_PAIR        24
#define MG_BANNER_THREE_CARD      25
#define MG_BANNER_FULL_HOUSE      26
#define MG_BANNER_FOUR_CARD       27
#define MG_BANNER_FIVE_CARD       28
#define MG_BANNER_NONE            29

/* The style argument of Mg_ShowBanner (Banner_Init) that picks the banner's
 * own style from its id. */
/* How a banner enters and animates: indices into the per-style setup, update and draw tables. */
#define MG_BANNER_STYLE_NONE         0
#define MG_BANNER_STYLE_SLIDE_TOP    1  /* slides in from above */
#define MG_BANNER_STYLE_SLIDE_BOTTOM 2
#define MG_BANNER_STYLE_SLIDE_LEFT   3
#define MG_BANNER_STYLE_SLIDE_RIGHT  4
#define MG_BANNER_STYLE_ZOOM_BURST_B 5
#define MG_BANNER_STYLE_POP_SPIN_B   6
#define MG_BANNER_STYLE_ZOOM_B       7
#define MG_BANNER_STYLE_ZOOM_BURST_A 8
#define MG_BANNER_STYLE_POP_SPIN_A   9
#define MG_BANNER_STYLE_FALL         10
#define MG_BANNER_STYLE_DROP         11
#define MG_BANNER_STYLE_LEVEL_NUMBER 12 /* draws the level number */
#define MG_BANNER_STYLE_AUTO 0xd /* pick the style from the banner */

#endif
