#include "base_types.h"
#include "msl/msl_stdlib.h"

#define BCA_ANGLE_RANGE 0x1000
#define BCA_ANGLE_MASK  0xfff
#define BCA_SCALE_ONE   0x1000

typedef struct {
    unsigned char b[3];
} TrackKeyStrides;

struct AngleKeyStrides {
    unsigned char b[3];
};

typedef struct {
    u8 sx_shift;
    u8 sx_animated;
    u16 sx_start;
    u8 sy_shift;
    u8 sy_animated;
    u16 sy_start;
    u8 sz_shift;
    u8 sz_animated;
    u16 sz_start;
    u8 rx_shift;
    u8 rx_animated;
    u16 rx_start;
    u8 ry_shift;
    u8 ry_animated;
    u16 ry_start;
    u8 rz_shift;
    u8 rz_animated;
    u16 rz_start;
    u8 tx_shift;
    u8 tx_animated;
    u16 tx_start;
    u8 ty_shift;
    u8 ty_animated;
    u16 ty_start;
    u8 tz_shift;
    u8 tz_animated;
    u16 tz_start;
} BcaTrackView;

typedef struct {
    int pad_00, pad_04, pad_08;
    int scale_x, scale_y, scale_z;
    u16 scaled;
    u16 rot_x, rot_y, rot_z;
    int trans_x, trans_y, trans_z;
} JointPose;

typedef struct {
    u8 pad_00, pad_01;
    u16 num_frames;
    u32 looping;
    int* scale_values;
    short* rotation_values;
    int* translation_values;
} BcaHeaderView;

extern TrackKeyStrides s_bca_track_key_stride;
extern const struct AngleKeyStrides s_bca_angle_key_stride;

int bca_interpolate_track(int num_frames, int frame, int shift, int animated, int* values)
{
    TrackKeyStrides buf;
    int rem;
    int hi;
    int low_bound;
    s32 frac;
    s32 aligned;
    int base;
    int t;

    if (animated == 0)
        return values[0];

    if (shift == 0)
        return values[frame];

    base = ((num_frames - 1) >> shift) << shift;
    t = frame >> shift;

    if (frame >= base)
        return values[t + (frame - base)];

    low_bound = values[t];
    hi = values[t + 1];
    aligned = t << shift;
    rem = frame - aligned;
    buf = s_bca_track_key_stride;

    frac = buf.b[shift] - rem;

    if (rem != 0)
        return (low_bound * frac + hi * rem) >> shift;

    return low_bound;
}

unsigned short bca_interpolate_angle(int num_frames, int frame, int shift, int animated, short* values)
{
    int i, frac;
    short low_bound, hi, srange, sfrac;
    struct AngleKeyStrides buf;

    if (animated == 0)
        return ((unsigned short*)values)[0];
    if (shift == 0)
        return ((unsigned short*)values)[frame];

    i = frame >> shift;
    {
        int rounded = ((num_frames - 1) >> shift) << shift;
        if (frame >= rounded)
            return ((unsigned short*)values)[i + (frame - rounded)];
    }

    frac = frame - (i << shift);
    low_bound = values[i];
    hi = values[i + 1];

    buf = s_bca_angle_key_stride;

    sfrac = (short)frac;
    srange = (short)(buf.b[shift] - sfrac);

    if (sfrac == 0)
        return low_bound;

    if (abs(low_bound - hi) >= BCA_ANGLE_RANGE / 2) {
        if (low_bound > hi)
            hi = (short)(hi + BCA_ANGLE_RANGE);
        else
            low_bound = (short)(low_bound + BCA_ANGLE_RANGE);
        return (unsigned short)((unsigned short)((hi * sfrac + low_bound * srange) >> shift) & BCA_ANGLE_MASK);
    }
    return (unsigned short)((low_bound * srange + hi * sfrac) >> shift);
}

void bca_sample_bone(BcaHeaderView* ctx, BcaTrackView* track, int frame, JointPose* pose)
{
    u16 num_frames = ctx->num_frames;

    pose->scaled = 0;
    pose->scaled |= track->sx_start;
    pose->scaled |= track->sy_start;
    pose->scaled |= track->sz_start;
    pose->scaled |= track->sx_animated;
    pose->scaled |= track->sy_animated;
    pose->scaled |= track->sz_animated;

    if (pose->scaled == 0) {
        pose->scale_x = BCA_SCALE_ONE;
        pose->scale_y = BCA_SCALE_ONE;
        pose->scale_z = BCA_SCALE_ONE;
    } else {
        pose->scale_x = bca_interpolate_track(
                num_frames, frame, track->sx_shift, track->sx_animated, ctx->scale_values + track->sx_start
        );
        pose->scale_y = bca_interpolate_track(
                num_frames, frame, track->sy_shift, track->sy_animated, ctx->scale_values + track->sy_start
        );
        pose->scale_z = bca_interpolate_track(
                num_frames, frame, track->sz_shift, track->sz_animated, ctx->scale_values + track->sz_start
        );
    }

    pose->rot_x = bca_interpolate_angle(
                          num_frames,
                          frame,
                          track->rx_shift,
                          track->rx_animated,
                          ctx->rotation_values + track->rx_start
                  )
            << 4;
    pose->rot_y = bca_interpolate_angle(
                          num_frames,
                          frame,
                          track->ry_shift,
                          track->ry_animated,
                          ctx->rotation_values + track->ry_start
                  )
            << 4;
    pose->rot_z = bca_interpolate_angle(
                          num_frames,
                          frame,
                          track->rz_shift,
                          track->rz_animated,
                          ctx->rotation_values + track->rz_start
                  )
            << 4;

    pose->trans_x = bca_interpolate_track(
            num_frames, frame, track->tx_shift, track->tx_animated, ctx->translation_values + track->tx_start
    );
    pose->trans_y = bca_interpolate_track(
            num_frames, frame, track->ty_shift, track->ty_animated, ctx->translation_values + track->ty_start
    );
    pose->trans_z = bca_interpolate_track(
            num_frames, frame, track->tz_shift, track->tz_animated, ctx->translation_values + track->tz_start
    );
}
