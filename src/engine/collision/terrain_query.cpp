#include "engine/collision/terrain_query.h"
#include "game/actor/game_actor.h"

dBgCh::dBgCh()
{
    m_detect_flags = BGCH_DETECT_ENABLED;
    m_owner = 0;
    m_owner_unique_id = -1;
}

dBgCh::~dBgCh()
{
}

void dBgCh::stop_detecting_ordinary()
{
    m_detect_flags &= ~BGCH_DETECT_ENABLED;
}

int dBgCh::is_detecting_ordinary() const {
    return m_detect_flags & BGCH_DETECT_ENABLED;
}

void dBgCh::start_detecting_water()
{
    m_detect_flags |= BGCH_DETECT_WATER;
}

void dBgCh::stop_detecting_water()
{
    m_detect_flags &= ~BGCH_DETECT_WATER;
}

int dBgCh::is_detecting_water() const {
    return m_detect_flags & BGCH_DETECT_WATER;
}

void dBgCh::enable_camera_mode() {
    m_detect_flags |= BGCH_DETECT_CAMERA_MODE;
}

int dBgCh::is_camera_mode() const {
    return m_detect_flags & BGCH_DETECT_CAMERA_MODE;
}

void dBgCh::start_detecting_toxic()
{
    m_detect_flags |= BGCH_DETECT_TOXIC;
}

int dBgCh::is_detecting_toxic() const {
    return m_detect_flags & BGCH_DETECT_TOXIC;
}

void dBgCh::start_ignoring_vanish_surfaces() {
    m_detect_flags |= BGCH_IGNORE_VANISH;
}

void dBgCh::stop_ignoring_vanish_surfaces() {
    m_detect_flags &= ~BGCH_IGNORE_VANISH;
}

int dBgCh::is_ignoring_vanish_surfaces() const {
    return m_detect_flags & BGCH_IGNORE_VANISH;
}

void dBgCh::start_ignoring_type14_walls() {
    m_detect_flags |= BGCH_IGNORE_TYPE14_WALLS;
}

void dBgCh::stop_ignoring_type14_walls() {
    m_detect_flags &= ~BGCH_IGNORE_TYPE14_WALLS;
}

int dBgCh::is_ignoring_type14_walls() const {
    return m_detect_flags & BGCH_IGNORE_TYPE14_WALLS;
}

void dBgCh::set_actor(dActor_c *actor) {
    if (!actor) {
        m_owner = 0;
        m_owner_unique_id = -1;
    } else {
        m_owner = actor;
        m_owner_unique_id = actor->unique_id;
    }
}

dBgCh &dBgCh::operator=(const dBgCh &other) {
    m_detect_flags = other.m_detect_flags;
    m_owner_unique_id = other.m_owner_unique_id;
    m_owner = other.m_owner;
    return *this;
}

bool dBgCh::is_owned_by(dActor_c *actor) const {
    if (actor == 0 || m_owner == 0)
        return false;
    u32 unique_id = actor->unique_id;
    if (m_owner == actor && m_owner_unique_id == unique_id)
        return true;
    return false;
}
