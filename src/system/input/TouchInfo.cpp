#include "PlayerInput.h"

TouchInfo gTouchInfo[4];

void TouchBootStub(void) {}

struct EmptyInit {
    EmptyInit() {}
};

static EmptyInit sEmptyInit;
