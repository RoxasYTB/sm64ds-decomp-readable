#include "base_types.h"
#include "menu/hud/cap_icon_manager.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

extern unsigned char g_map_cap_icon_shown[];
extern unsigned char g_match_player_count;
extern signed char g_star_select_picked_character;
extern int g_map_cap_icon_owners[];

extern daPly_c* g_players[];
extern unsigned char g_show_touch_screen_arrows;
extern unsigned char g_game_mode;
extern signed char g_current_sublevel;

int claim_map_cap_icon_slot(int a, u8 b);
int is_actor_on_current_minimap(int x);
extern "C" int sublevel_to_level(int i);

extern "C" void cap_icon_mgr_dispatch_vs(void);
void cap_icon_mgr_set_map_icon_shown(dCapIcon_c* icon, int shown);
void cap_icon_mgr_clear_dispatched(int character);
void cap_icon_mgr_commit(int character, unsigned icon_kind, dCapIcon_c* icon);
int cap_icon_mgr_is_dispatched(int character);
int cap_icon_mgr_should_commit_vs(int character, dCapIcon_c* best);
int cap_icon_mgr_should_commit(
        int character, dCapIcon_c* best, int request_state, int real_seen, int bank_seen
);
int cap_icon_mgr_should_dispatch(int character, daPly_c* player);
void cap_icon_mgr_dispatch(void);
void cap_icon_mgr_dispatch_no_cap(void);
void cap_icon_mgr_update(void);

static inline int IsVsMode(void)
{
    return g_game_mode == 1;
}

typedef struct {
    unsigned char bank : 1;
    unsigned char real : 1;
    unsigned char unlinked : 1;
    unsigned char skipped : 1;
    unsigned char : 4;
} cap_icon_flags;

void cap_icon_mgr_update(void)
{
    int character;
    int i;

    if (g_cap_icon_flash_timer != 0) {
        g_cap_icon_flash_timer -= 1;
        for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
            dCapIcon_c* node = g_cap_icon_list_heads[i];
            while (node) {
                if (node->m_slot != -1 && node->m_flash_frames != 0) {
                    int frames;
                    node->m_flash_frames -= 1;
                    frames = node->m_flash_frames;
                    if (frames == 0) {
                        cap_icon_mgr_set_map_icon_shown(node, 1);
                    } else if (frames % CAPICON_FLASH_TOGGLE_FRAMES == 0) {
                        cap_icon_mgr_set_map_icon_shown(
                                node, ((frames / CAPICON_FLASH_TOGGLE_FRAMES) & 1) == 0
                        );
                    }
                }
                node = node->m_next;
            }
        }
        if (g_cap_icon_flash_timer == 0)
            g_show_touch_screen_arrows = 0;
    }

    if (IsVsMode()) {
        cap_icon_mgr_dispatch_vs();
        return;
    }

    {
        daPly_c* player = g_players[0];
        if (player->has_no_cap() && !player->is_collecting_cap()) {
            cap_icon_mgr_dispatch_no_cap();
            g_cap_icon_dispatch_locked = 1;
            return;
        }
        for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
            if (g_cap_icon_dispatch_flags[character] & CAPDISP_NOCAP_DONE)
                g_cap_icon_dispatch_flags[character] &= ~CAPDISP_DONE_MASK;
        }
        cap_icon_mgr_dispatch();
        g_cap_icon_dispatch_locked = 0;
    }
}

void cap_icon_mgr_dispatch_no_cap(void)
{
    daPly_c* player = g_players[0];
    dCapIcon_c* node;
    u8 character;
    u8 i;

    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        if (g_cap_icon_dispatch_flags[character] & CAPDISP_NOCAP_DONE)
            continue;
        cap_icon_mgr_clear_dispatched(character);
        node = g_cap_icon_list_heads[character];
        while (node != 0) {
            node->m_flags &= ~CAPICON_FLAG_REAL;
            if (node->m_slot != -1) {
                cap_icon_mgr_set_map_icon_shown(node, 0);
                g_map_cap_icon_owners[node->m_slot] = 0;
            }
            node = node->m_next;
        }
        if (character != player->m_character) {
            g_cap_icon_dispatch_flags[character] |= CAPDISP_NOCAP_DONE;
        }
    }

    for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
        u8* dispatch_flags = &g_cap_icon_dispatch_flags[i];
        if (*dispatch_flags & CAPDISP_NOCAP_DONE)
            continue;
        node = g_cap_icon_list_heads[i];
        while (node != 0) {
            void* found = dActor_c::find_with_id(node->m_owner_unique_id);
            if (found != 0 || found != node->m_owner) {
                if (node->m_icon_kind == CAPICON_KIND_RESET) {
                    node->m_flags |= CAPICON_FLAG_REAL;
                    node->m_slot = claim_map_cap_icon_slot((int)node->m_owner, node->m_character);
                    cap_icon_mgr_set_map_icon_shown(node, 1);
                    cap_icon_mgr_commit(i, node->m_icon_kind, 0);
                    *dispatch_flags |= CAPDISP_NOCAP_DONE;
                }
            } else {
                node->unlink();
            }
            node = node->m_next;
        }
    }
}

void cap_icon_mgr_dispatch(void)
{
    unsigned bank_kind;
    int request_state;
    int bank_had_slot;
    daPly_c* player = g_players[0];
    dCapIcon_c* node;
    dCapIcon_c* best;
    unsigned max_kind;
    int bank_seen;
    u8 character;
    int real_seen;
    u8* request_flags;

    if (player->is_collecting_cap() != 0) {
        u8 i;
        for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
            if (g_cap_icon_request_flags[i] & CAPREQ_STAR_PICKED)
                g_cap_icon_request_flags[i] |= CAPREQ_PICKED_COLLECTED;
        }
    }

    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        u8 state = g_cap_icon_request_flags[character] & CAPREQ_STATE_MASK;
        max_kind = 0;
        bank_had_slot = 0;
        request_state = state;
        best = 0;
        bank_seen = 0;
        request_flags = &g_cap_icon_request_flags[character];
        real_seen = 0;

        if (cap_icon_mgr_should_dispatch(character, player) != 0) {
            node = g_cap_icon_list_heads[character];
            while (node != 0) {
                void* found = dActor_c::find_with_id(node->m_owner_unique_id);
                if (found != 0 || found != node->m_owner) {
                    cap_icon_flags* flags = (cap_icon_flags*)&node->m_flags;
                    if (!flags->bank && flags->real) {
                        real_seen = 1;
                        max_kind = node->m_icon_kind;
                    } else {
                        int request = *request_flags;
                        if ((request & CAPREQ_UNLOCKED_OR_KIND2) || node->m_icon_kind >= CAPICON_KIND_DOSSY) {
                            if (flags->bank) {
                                if (node->m_slot == -1) {
                                    node->m_slot
                                            = claim_map_cap_icon_slot((int)node->m_owner, node->m_character);
                                    node->m_flags |= CAPICON_FLAG_REAL;
                                    cap_icon_mgr_set_map_icon_shown(node, 1);
                                } else {
                                    bank_had_slot = 1;
                                }
                                bank_seen = 1;
                                bank_kind = node->m_icon_kind;
                                if ((*request_flags & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET)
                                    *request_flags |= CAPREQ_STATE_ACTIVE;
                                if (node->m_icon_kind >= CAPICON_KIND_DOSSY)
                                    *request_flags |= CAPREQ_KIND2_SEEN;
                            } else {
                                if (node->m_icon_kind != 0) {
                                    if (max_kind < node->m_icon_kind) {
                                        max_kind = node->m_icon_kind;
                                        best = node;
                                    }
                                    if ((request & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET)
                                        *request_flags |= CAPREQ_STATE_ACTIVE;
                                    if (node->m_icon_kind >= CAPICON_KIND_DOSSY)
                                        *request_flags |= CAPREQ_KIND2_SEEN;
                                } else {
                                    if ((request & CAPREQ_STATE_MASK) == CAPREQ_STATE_ACTIVE
                                        && max_kind == 0) {
                                        if (((cap_icon_flags*)&node->m_flags)->skipped) {
                                            best = node;
                                        } else {
                                            node->m_flags |= CAPICON_FLAG_SKIPPED;
                                        }
                                    }
                                }
                            }
                        }
                    }
                } else {
                    node->unlink();
                }
                node = node->m_next;
            }

            if (cap_icon_mgr_should_commit(character, best, request_state, real_seen, bank_seen) != 0) {
                best->m_flags |= CAPICON_FLAG_REAL;
                best->m_slot = claim_map_cap_icon_slot((int)best->m_owner, best->m_character);
                cap_icon_mgr_set_map_icon_shown(best, 1);
                cap_icon_mgr_commit(character, best->m_icon_kind, best);
            } else {
                if (bank_seen != 0
                    && (player->is_collecting_cap() != 0 || (*request_flags & CAPREQ_STAR_PICKED) != 0)) {
                    if (bank_had_slot != 0) {
                        cap_icon_mgr_commit(character, CAPICON_KIND_PRIORITY, 0);
                    } else {
                        cap_icon_mgr_commit(character, bank_kind, 0);
                    }
                } else {
                    if (real_seen != 0) {
                        cap_icon_mgr_commit(character, CAPICON_KIND_PRIORITY, 0);
                    }
                }
            }
        }

        if ((*request_flags & CAPREQ_STATE_MASK) == CAPREQ_STATE_UNSET) {
            int level = sublevel_to_level(g_current_sublevel);
            if ((unsigned)(level - COURSE_KOOPA1) <= COURSE_KOOPA3 - COURSE_KOOPA1)
                *request_flags |= CAPREQ_STATE_ACTIVE;
            else
                *request_flags |= CAPREQ_STATE_SUPPRESSED;
        }
    }
}

int cap_icon_mgr_should_dispatch(int character, daPly_c* player)
{
    if ((g_cap_icon_request_flags[character] & CAPREQ_PICKED_BOTH) == CAPREQ_PICKED_BOTH)
        g_cap_icon_request_flags[character] &= ~CAPREQ_STAR_PICKED;
    unsigned char request = g_cap_icon_request_flags[character];
    if (request & CAPREQ_FORCE_DISPATCH) {
        g_cap_icon_request_flags[character] = request & ~CAPREQ_FORCE_DISPATCH;
        return 1;
    }
    if (g_cap_icon_counts[character] == 0)
        return 0;
    if (request & CAPREQ_STAR_PICKED)
        return 0;
    if (character == player->m_character)
        return 0;
    if (cap_icon_mgr_is_dispatched(character))
        return 0;
    if ((g_cap_icon_request_flags[character] & CAPREQ_STATE_MASK) == CAPREQ_STATE_SUPPRESSED)
        return 0;
    if (!player->is_collecting_cap() && character == player->param1
        && (g_cap_icon_request_flags[character] & CAPREQ_STATE_MASK))
        return 0;
    return 1;
}

int cap_icon_mgr_should_commit(
        int character, dCapIcon_c* best, int request_state, int real_seen, int bank_seen
)
{
    if (request_state == 0 && character == g_star_select_picked_character) {
        g_cap_icon_request_flags[character] |= CAPREQ_STAR_PICKED;
        g_cap_icon_dispatch_flags[character] |= CAPDISP_COMMIT_SEEN;
        return 0;
    }
    if (best == 0)
        return 0;
    unsigned char kind = best->m_icon_kind;
    if (kind >= CAPICON_KIND_PRIORITY)
        return 1;
    if (real_seen != 0)
        return 0;
    daPly_c* player = g_players[0];
    if (kind != CAPICON_KIND_RESET) {
        if (player->is_collecting_cap())
            return 0;
    }
    if (!player->is_collecting_cap()) {
        if (character == player->param1)
            return 0;
    }
    return 1;
}

int cap_icon_mgr_should_commit_vs(int character, dCapIcon_c* best)
{
    if (best == 0)
        return 0;
    if (best->m_icon_kind == CAPICON_KIND_PRIORITY)
        return 1;
    int i = 0;
    for (i = 0; i < g_match_player_count; i++) {
        daPly_c* player = g_players[i];
        if (player == 0)
            continue;
        if (player->is_collecting_cap())
            return 0;
        if (character == player->param1)
            return 0;
    }
    return 1;
}

int cap_icon_mgr_is_dispatched(int character)
{
    return (g_cap_icon_dispatch_flags[character] & CAPDISP_DONE_MASK) != 0;
}

void cap_icon_mgr_commit(int character, unsigned icon_kind, dCapIcon_c* icon)
{
    g_cap_icon_dispatch_flags[character] |= CAPDISP_COMMITTED;
    if ((g_cap_icon_dispatch_flags[character] & CAPDISP_COMMIT_SEEN) && g_cap_icon_dispatch_locked == 0) {
        if (icon == 0)
            return;
        if (icon_kind >= CAPICON_KIND_PRIORITY)
            return;
        if (is_actor_on_current_minimap((int)icon->m_owner) == 0)
            return;
        g_show_touch_screen_arrows = 1;
        sound_play_bank2_2_d(NCS_SE_SYS_WATCH_LOWER);
        icon->m_flash_frames = CAPICON_FLASH_FRAMES;
        g_cap_icon_flash_timer = icon->m_flash_frames;
        return;
    }
    g_cap_icon_dispatch_flags[character] |= CAPDISP_COMMIT_SEEN;
}

void cap_icon_mgr_clear_dispatched(int character)
{
    g_cap_icon_dispatch_flags[character] &= ~CAPDISP_DONE_MASK;
}

void cap_icon_mgr_set_map_icon_shown(dCapIcon_c* icon, int shown)
{
    int slot = icon->m_slot;
    if (slot != -1) {
        g_map_cap_icon_shown[slot] = shown;
    }
}

extern "C" void cap_icon_mgr_dispatch_vs(void)
{
    daPly_c* player;
    dCapIcon_c* best;
    int bank_seen;
    u8* request_flags;
    u8 request;
    dCapIcon_c* node;
    u8 max_kind;
    u8 character;
    void* found;
    u8 num_players;
    int idx;

    max_kind = 0;
    for (character = 0; character < CAPICON_NUM_CHARACTERS; character++) {
        best = 0;
        node = g_cap_icon_list_heads[character];
        bank_seen = 0;
        request_flags = &g_cap_icon_request_flags[character];
        request = g_cap_icon_request_flags[character];

        if (request == 0) {
            while (node != 0) {
                node->m_flags &= ~CAPICON_FLAG_REAL;
                if (node->m_icon_kind == 1) {
                    *request_flags = CAPREQ_STATE_ACTIVE;
                }
                node = node->m_next;
            }
            if (*request_flags == 0) {
                *request_flags = CAPREQ_STATE_SUPPRESSED;
            } else {
                *request_flags = CAPREQ_STATE_ACTIVE;
            }
        }

        node = g_cap_icon_list_heads[character];

        if (cap_icon_mgr_is_dispatched(character) != 0)
            continue;
        if (*request_flags == CAPREQ_STATE_SUPPRESSED)
            continue;
        if (g_cap_icon_counts[character] == 0)
            continue;

        while (node != 0) {
            found = dActor_c::find_with_id(node->m_owner_unique_id);
            if (found != 0 || found != node->m_owner) {
                if (((cap_icon_flags*)&node->m_flags)->bank) {
                    if (node->m_slot == -1) {
                        node->m_slot = claim_map_cap_icon_slot((int)node->m_owner, node->m_character);
                        node->m_flags |= CAPICON_FLAG_REAL;
                        cap_icon_mgr_set_map_icon_shown(node, 1);
                    }
                    bank_seen = 1;
                    max_kind = node->m_icon_kind;
                } else if (node->m_icon_kind != 0) {
                    if (max_kind < node->m_icon_kind) {
                        max_kind = node->m_icon_kind;
                        best = node;
                    }
                } else if (max_kind == 0) {
                    if (((cap_icon_flags*)&node->m_flags)->skipped) {
                        best = node;
                    } else {
                        node->m_flags |= CAPICON_FLAG_SKIPPED;
                    }
                }
            } else {
                node->unlink();
            }
            node = node->m_next;
        }

        if (cap_icon_mgr_should_commit_vs(character, best) != 0) {
            best->m_flags |= CAPICON_FLAG_REAL;
            best->m_slot = claim_map_cap_icon_slot((int)best->m_owner, best->m_character);
            cap_icon_mgr_set_map_icon_shown(best, 1);
            cap_icon_mgr_commit(character, best->m_icon_kind, best);
            continue;
        }

        if (bank_seen == 0)
            continue;

        num_players = g_match_player_count;
        for (idx = 0; idx < num_players; idx++) {
            player = g_players[idx];
            if (character == player->param1)
                break;
            player = 0;
        }
        if (player != 0 && player->is_collecting_cap() != 0) {
            cap_icon_mgr_commit(character, max_kind, 0);
        }
    }
}

u8 g_cap_icon_flash_timer;
u8 g_cap_icon_dispatch_locked;
u8 g_cap_icon_request_flags[3];
u8 g_cap_icon_dispatch_flags[3];
u8 g_cap_icon_counts[4];
dCapIcon_c* g_cap_icon_list_heads[3];
