#include "base_types.h"
#include "nitro/os/os_cache_ops.h"

#define SND_BANK_WAVE_ARC_LINKS 4

extern "C" {
struct SNDWaveArc;

struct SNDWaveArcLink {
    SNDWaveArc* wave_arc;
    SNDWaveArcLink* next;
};

struct SNDWaveArc {
    char header[0x18];
    SNDWaveArcLink* top_link;
    char reserved[0x1c];
    u32 wave_count;
};

struct SNDBankData {
    char header[0x18];
    SNDWaveArcLink wave_arc_link[4];
    u32 inst_count;
};

typedef char SNDWaveArcSizeMustBe0x3c[sizeof(SNDWaveArc) == 0x3c ? 1 : -1];
typedef char SNDBankDataSizeMustBe0x3c[sizeof(SNDBankData) == 0x3c ? 1 : -1];

void SND_AssignWaveArc(SNDBankData* bank, int index, SNDWaveArc* wave_arc)
{
    SNDWaveArc* prev = bank->wave_arc_link[index].wave_arc;
    if (prev != 0) {
        if (wave_arc == prev)
            return;
        if (&bank->wave_arc_link[index] == prev->top_link) {
            prev->top_link = bank->wave_arc_link[index].next;
            DC_StoreRange(bank->wave_arc_link[index].wave_arc, sizeof(SNDWaveArc));
        } else {
            SNDWaveArcLink* link;
            for (link = prev->top_link; link != 0; link = link->next) {
                if (&bank->wave_arc_link[index] == link->next)
                    break;
            }
            link->next = bank->wave_arc_link[index].next;
            DC_StoreRange(link, sizeof(SNDWaveArcLink));
        }
    }
    {
        SNDWaveArcLink* old_top = wave_arc->top_link;
        wave_arc->top_link = &bank->wave_arc_link[index];
        bank->wave_arc_link[index].next = old_top;
        bank->wave_arc_link[index].wave_arc = wave_arc;
        DC_StoreRange(bank, sizeof(SNDBankData));
        DC_StoreRange(wave_arc, sizeof(SNDWaveArc));
    }
}

void SND_DestroyBank(SNDBankData* bank)
{
    int i;
    for (i = 0; i < SND_BANK_WAVE_ARC_LINKS; i++) {
        SNDWaveArc* wave_arc = bank->wave_arc_link[i].wave_arc;
        if (wave_arc == 0)
            continue;
        if (&bank->wave_arc_link[i] == wave_arc->top_link) {
            wave_arc->top_link = bank->wave_arc_link[i].next;
            DC_StoreRange(wave_arc, sizeof(SNDWaveArc));
        } else {
            SNDWaveArcLink* link;
            for (link = wave_arc->top_link; link != 0; link = link->next) {
                if (&bank->wave_arc_link[i] == link->next)
                    break;
            }
            link->next = bank->wave_arc_link[i].next;
            DC_StoreRange(link, sizeof(SNDWaveArcLink));
        }
    }
}

void SND_DestroyWaveArc(SNDWaveArc* wave_arc)
{
    SNDWaveArcLink* link = wave_arc->top_link;
    while (link != 0) {
        SNDWaveArcLink* next = link->next;
        link->wave_arc = 0;
        link->next = 0;
        DC_StoreRange(link, sizeof(SNDWaveArcLink));
        link = next;
    }
}
}
