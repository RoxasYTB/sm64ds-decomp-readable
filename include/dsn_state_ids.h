#ifndef DSN_STATE_IDS_H
#define DSN_STATE_IDS_H

/* daDsnBase_c::mState, the cycle the Thwomp shares with its base helpers
 * (src/game/actors/d_a_dsn_base.cpp): each State* helper moves on to the
 * next value when its part ends, and StateRecover goes back to the rise. */
#define DSN_STATE_RISE              0
#define DSN_STATE_HOVER             1
#define DSN_STATE_SLAM              2
#define DSN_STATE_REST              3
#define DSN_STATE_RECOVER           4

#endif
