#ifndef MENU_PAD_IDS_H
#define MENU_PAD_IDS_H

/* Ov007Pad::heldFrames[] and releasedFrames[]: one counter per button, in
 * the order Pad_Update tests the key bits. */
enum MenuPadButton {
    MENU_PAD_UP = 0,
    MENU_PAD_DOWN = 1,
    MENU_PAD_RIGHT = 2,
    MENU_PAD_LEFT = 3,
    MENU_PAD_A = 4,
    MENU_PAD_B = 5,
    MENU_PAD_X = 6,
    MENU_PAD_Y = 7,
    MENU_PAD_L = 8,
    MENU_PAD_R = 9,
    MENU_PAD_START = 10,
    MENU_PAD_SELECT = 11,
    MENU_PAD_BUTTON_COUNT = 12
};

#endif
