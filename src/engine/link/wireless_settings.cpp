#include "engine/link/wireless_settings.h"
#include "engine/link/wireless_session.h"
#include "engine/link/wireless_link.h"
#include "engine/watchdog/hang_detector.h"

u8 is_player_warping(int player) {
    return (get_link_byte(player, LINK_BYTE_PLAYER) & LINK_PLAYER_WARP_MASK) >>
           LINK_PLAYER_WARP_SHIFT;
}

void warp_player(int player, int destination) {
    int v;
    if (player != get_local_player_id())
        return;
    v = get_link_byte(player, LINK_BYTE_PLAYER);
    set_link_byte(LINK_BYTE_PLAYER,
                (u8)((v & ~LINK_PLAYER_WARP_MASK) | (destination << LINK_PLAYER_WARP_SHIFT)));
}

void clear_player_warp(int player) {
    int v;
    if (player != get_local_player_id())
        return;
    v = get_link_byte(player, LINK_BYTE_PLAYER);
    set_link_byte(LINK_BYTE_PLAYER, (u8)(v & ~LINK_PLAYER_WARP_MASK));
}

u8 is_player_ready(int player) {
    return get_link_byte(player, LINK_BYTE_PLAYER) & LINK_PLAYER_READY;
}

void set_local_player_ready(void) {
    int v = get_link_byte(get_local_player_id(), LINK_BYTE_PLAYER);
    set_link_byte(LINK_BYTE_PLAYER, (u8)(v | LINK_PLAYER_READY));
}

void clear_local_player_ready(void) {
    int v = get_link_byte(get_local_player_id(), LINK_BYTE_PLAYER);
    set_link_byte(LINK_BYTE_PLAYER, (u8)(v & ~LINK_PLAYER_READY));
}

u8 get_parent_course_index(void) {
    return get_link_byte(0, LINK_BYTE_COURSE) & LINK_COURSE_INDEX_MASK;
}

void set_parent_course_index(u32 course) {
    int v;
    if (get_local_player_id() != 0)
        return;
    v = get_link_byte(0, LINK_BYTE_COURSE);
    set_link_byte(LINK_BYTE_COURSE, (u8)(course | (v & ~LINK_COURSE_INDEX_MASK)));
}

u8 is_player_in_session(int player) {
    return (get_session_player_mask() >> player) & 1;
}

u8 get_session_player_mask(void) {
    return get_link_byte(0, LINK_BYTE_SESSION) & LINK_SESSION_PLAYER_MASK;
}

void set_session_player_mask(u32 mask) {
    int v;
    if (get_local_player_id() != 0)
        return;
    v = get_link_byte(0, LINK_BYTE_SESSION);
    set_link_byte(LINK_BYTE_SESSION, (u8)(mask | (v & ~LINK_SESSION_PLAYER_MASK)));
}

u8 is_player_ready_for_rematch(int player) {
    return get_link_byte(player, LINK_BYTE_SESSION) & LINK_SESSION_REMATCH_READY;
}

void set_local_player_ready_for_rematch(void) {
    int v = get_link_byte(get_local_player_id(), LINK_BYTE_SESSION);
    set_link_byte(LINK_BYTE_SESSION, (u8)(v | LINK_SESSION_REMATCH_READY));
}

void clear_local_player_ready_for_rematch(void) {
    int v = get_link_byte(get_local_player_id(), LINK_BYTE_SESSION);
    set_link_byte(LINK_BYTE_SESSION, (u8)(v & ~LINK_SESSION_REMATCH_READY));
}

u8 is_go_signal_raised(void) {
    return get_link_byte(0, LINK_BYTE_SESSION) & LINK_SESSION_GO;
}

void raise_go_signal(void) {
    int v;
    if (get_local_player_id() != 0)
        return;
    v = get_link_byte(0, LINK_BYTE_SESSION);
    set_link_byte(LINK_BYTE_SESSION, (u8)(v | LINK_SESSION_GO));
}

void clear_go_signal(void) {
    int v;
    if (get_local_player_id() != 0)
        return;
    v = get_link_byte(0, LINK_BYTE_SESSION);
    set_link_byte(LINK_BYTE_SESSION, (u8)(v & ~LINK_SESSION_GO));
}

u8 get_course_select_action(void) {
    return get_link_byte(0, LINK_BYTE_COURSE_ACTION) & LINK_COURSE_ACTION_MASK;
}

void set_course_select_action(u32 action) {
    int v;
    if (get_local_player_id() != 0)
        return;
    v = get_link_byte(0, LINK_BYTE_COURSE_ACTION);
    set_link_byte(LINK_BYTE_COURSE_ACTION, (u8)(action | (v & ~LINK_COURSE_ACTION_MASK)));
}

u8 get_controller_mode(int player) {
    return get_link_byte(player, LINK_BYTE_CONTROLLER) & LINK_CONTROLLER_MODE_MASK;
}

void post_controller_mode(int player, u8 mode) {
    int v = get_link_byte(player, LINK_BYTE_CONTROLLER);
    set_link_byte(LINK_BYTE_CONTROLLER, (u8)(mode | (v & ~LINK_CONTROLLER_MODE_MASK)));
}

void link_run_frame(void) {
    unsigned char saved;
    if (g_link_started == 0)
        return;
    saved = watchdog_suspend(&g_watchdog);
    link_step();
    g_linked_player_count = link_get_present_player_count();
    watchdog_reset_base(&g_watchdog);
    watchdog_set_suspended(&g_watchdog, saved);
}
