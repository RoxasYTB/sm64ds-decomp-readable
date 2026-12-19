#include "menu/core/menu_input_lock.h"
int s_input_locks[10];

int input_lock_is_set(int index) {
    return s_input_locks[index];
}

void input_lock_set(int index) {
    s_input_locks[index] = 1;
}

void input_lock_clear(int index) {
    s_input_locks[index] = 0;
}
