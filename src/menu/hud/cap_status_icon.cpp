#pragma defer_codegen off

#include "menu/hud/cap_icon_manager.h"
#include "game/actor/game_actor.h"
#include "engine/save/save_file.h"
#include "menu/hud/touch_icon.h"

typedef struct {
    unsigned char bank : 1;
    unsigned char is_real : 1;
    unsigned char is_unlinked : 1;
    unsigned char was_skipped : 1;
    unsigned char : 4;
} cap_icon_flags;

extern "C" {
extern int g_map_cap_icon_owners[];
}
extern void cap_icon_mgr_set_map_icon_shown(dCapIcon_c* icon, int shown);
extern void cap_icon_mgr_clear_dispatched(int character);

void dCapIcon_c::unlink()
{
    if (((cap_icon_flags*)&m_flags)->is_unlinked)
        return;

    if (m_slot != -1) {
        if ((dActor_c*)g_map_cap_icon_owners[m_slot] == m_owner) {
            cap_icon_mgr_set_map_icon_shown(this, 0);
            g_map_cap_icon_owners[m_slot] = 0;
            cap_icon_mgr_clear_dispatched(m_character);
        }
    }

    if (m_prev)
        m_prev->m_next = m_next;
    else if (g_cap_icon_list_heads[m_character] == this)
        g_cap_icon_list_heads[m_character] = m_next;

    if (m_next)
        m_next->m_prev = m_prev;

    cap_icon_mgr_set_map_icon_shown(this, 0);
    m_owner = 0;
    m_owner_unique_id = 0;
    m_prev = 0;
    m_next = 0;
    m_slot = -1;
    m_flags = 0;
    m_flags |= CAPICON_FLAG_UNLINKED;
    m_character = CAPICON_NO_CHARACTER;
    m_icon_kind = 0;

    if (g_cap_icon_counts[m_character])
        --g_cap_icon_counts[m_character];
}

void dCapIcon_c::attach_to(dActor_c* owner, int character, int icon_kind, unsigned char bank)
{
    m_character = character;
    m_owner = owner;
    m_owner_unique_id = owner->unique_id;
    m_icon_kind = icon_kind;
    m_next = g_cap_icon_list_heads[character];
    if (g_cap_icon_list_heads[character])
        g_cap_icon_list_heads[character]->m_prev = this;
    g_cap_icon_list_heads[character] = this;
    g_cap_icon_counts[character]++;
    if (icon_kind == CAPICON_KIND_PRIORITY)
        g_cap_icon_request_flags[character] |= CAPREQ_FORCE_DISPATCH;
    m_flash_frames = 0;
    m_flags = 0;
    ((cap_icon_flags*)&m_flags)->bank = bank;
    if (bank != 0 || icon_kind == CAPICON_KIND_PRIORITY)
        cap_icon_mgr_clear_dispatched(character);
    m_slot = -1;
}
#pragma defer_codegen on

void dThIcon_c::press()
{
    if (m_on != 0) {
        m_on = 0;
    } else {
        m_on = 1;
    }
    m_ready = 0;
    m_press_timer = m_press_time;
}

dCapIcon_c::dCapIcon_c()
{
    m_prev = 0;
    m_next = 0;
    m_flags |= CAPICON_FLAG_UNLINKED;
}

dCapIcon_c::~dCapIcon_c()
{
    unlink();
}

void cap_icon_mgr_reset_lists(void)
{
    int i;
    for (i = 0; i < CAPICON_NUM_CHARACTERS; i++) {
        g_cap_icon_list_heads[i] = 0;
        g_cap_icon_dispatch_flags[i] = 0;
        g_cap_icon_request_flags[i] = 0;
        if (SaveImage::is_character_unlocked(i))
            g_cap_icon_request_flags[i] |= CAPREQ_UNLOCKED;
        g_cap_icon_counts[i] = 0;
    }
    g_cap_icon_flash_timer = 0;
    g_cap_icon_dispatch_locked = 0;
}
