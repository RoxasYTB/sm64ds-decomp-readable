#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_vector.h"
#include "nnsys/spl/spl_particle_layout.h"
#include "base_types.h"

#define TRACK_MASK_BITS    3
#define TRACK_FLAG_UPDATED 4
#define TRACK_FULL_WEIGHT  0xfff

extern u32 gSPLRandomState;

void particle_track_default_projection(int* src, short* o1, short* o2, int* o3)
{
    *o1 = (short)(src[0] >> 12);
    *o2 = (short)((-src[1]) >> 12);
    *o3 = TRACK_FULL_WEIGHT;
}

typedef struct ParticleTrack {
    short x;
    short y;
    short fade;
    unsigned char flags;
    unsigned char pad_07;
    void* particle;
} ParticleTrack;

void ParticleTrack_Clear(char* self)
{
    ParticleTrack* rec = (ParticleTrack*)self;
    rec->flags &= ~TRACK_MASK_BITS;
    rec->flags &= ~TRACK_FLAG_UPDATED;
    rec->fade = 0;
    rec->pad_07 = 0;
    rec->y = 0;
    rec->x = rec->y;
    rec->particle = 0;
}

typedef struct SplElement SplElement;
typedef struct TrackingRecord TrackingRecord;

struct TrackingRecord {
    short screen_x;
    short screen_y;
    short life_scale;

    unsigned char flags;
    unsigned char pad_07;
    SplElement* particle;
};

typedef char ParticleElementSizeMustBe0x44[sizeof(SplElement) == 0x44 ? 1 : -1];
typedef char TrackingRecordSizeMustBe0xc[sizeof(TrackingRecord) == 0xc ? 1 : -1];

extern void particle_track_default_projection(int* src, short* o1, short* o2, int* o3);

void Particle_UpdateTracking(void* sys, TrackingRecord* buffer, int total, unsigned int mask, void* cb)
{
    int sp[4];
    int i;
    int j;
    SplElement* walk;
    TrackingRecord* slot;
    TrackingRecord* cursor;
    int empty;
    unsigned char* fp6;
    void (*fn)(int*, short*, short*, int*);

    if (cb == 0)
        fn = particle_track_default_projection;
    else
        fn = (void (*)(int*, short*, short*, int*))cb;

    walk = ((SplSystem*)sys)->particles.head;
    while (walk != 0) {
        slot = 0;
        empty = -1;

        for (i = 0; i < total; i++) {
            SplElement* n = buffer[i].particle;

            if (n != 0) {
                if (walk == n) {
                    slot = &buffer[i];
                    break;
                }
            } else if (empty == -1) {
                empty = i;
            }
        }

        if (slot == 0 && empty != -1 && mask < TRACK_MASK_BITS + 1) {
            slot = &buffer[empty];
            slot->particle = walk;
            fp6 = &slot->flags;
            *fp6 = ((*fp6 & ~(unsigned)TRACK_MASK_BITS) | (mask & TRACK_MASK_BITS));
        }

        if (slot != 0) {
            int scale;

            scale = FX32_CONST(1) - FX_DivS32(walk->age << 12, walk->lifetime);

            sp[1] = walk->offset.x + walk->base_position.x;
            sp[2] = walk->offset.y + walk->base_position.y;
            sp[3] = walk->offset.z + walk->base_position.z;

            fn(&sp[1], &slot->screen_x, &slot->screen_y, &sp[0]);

            slot->life_scale = FX_MUL(sp[0], scale);
            fp6 = &slot->flags;
            *fp6 = (*fp6 | TRACK_FLAG_UPDATED);
        }

        walk = walk->next;
    }

    j = 0;
    cursor = buffer;

    if (total <= 0)
        return;

    do {
        if ((((unsigned int)cursor->flags << 29) >> 31) == 0) {
            if (cursor->particle != 0)
                cursor->particle = 0;
        }

        fp6 = &cursor->flags;
        *fp6 = (*fp6 & ~(unsigned)TRACK_FLAG_UPDATED);
        cursor++;
    } while (++j < total);
}
