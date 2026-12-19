#include "base_types.h"
#include "nitro/os/os_cache_ops.h"

#define SND_BANK_WAVE_ARC_LINKS 4

extern "C" {
struct SNDWaveArc;

struct SNDWaveArcLink {
    SNDWaveArc *waveArc;
    SNDWaveArcLink *next;
};

struct SNDWaveArc {
    char header[0x18];
    SNDWaveArcLink *topLink;
    char reserved[0x1c];
    u32 waveCount;
};

struct SNDBankData {
    char header[0x18];
    SNDWaveArcLink waveArcLink[4];
    u32 instCount;
};

typedef char SNDWaveArc_size_must_be_0x3c[sizeof(SNDWaveArc) == 0x3c ? 1 : -1];
typedef char SNDBankData_size_must_be_0x3c[sizeof(SNDBankData) == 0x3c ? 1 : -1];

void SND_AssignWaveArc(SNDBankData *bank, int index, SNDWaveArc *waveArc) {
    SNDWaveArc *prev = bank->waveArcLink[index].waveArc;
    if (prev != 0) {
        if (waveArc == prev)
            return;
        if (&bank->waveArcLink[index] == prev->topLink) {
            prev->topLink = bank->waveArcLink[index].next;
            DC_StoreRange(bank->waveArcLink[index].waveArc, sizeof(SNDWaveArc));
        } else {
            SNDWaveArcLink *link;
            for (link = prev->topLink; link != 0; link = link->next) {
                if (&bank->waveArcLink[index] == link->next)
                    break;
            }
            link->next = bank->waveArcLink[index].next;
            DC_StoreRange(link, sizeof(SNDWaveArcLink));
        }
    }
    {
        SNDWaveArcLink *oldTop = waveArc->topLink;
        waveArc->topLink = &bank->waveArcLink[index];
        bank->waveArcLink[index].next = oldTop;
        bank->waveArcLink[index].waveArc = waveArc;
        DC_StoreRange(bank, sizeof(SNDBankData));
        DC_StoreRange(waveArc, sizeof(SNDWaveArc));
    }
}

void SND_DestroyBank(SNDBankData *bank) {
    int i;
    for (i = 0; i < SND_BANK_WAVE_ARC_LINKS; i++) {
        SNDWaveArc *waveArc = bank->waveArcLink[i].waveArc;
        if (waveArc == 0)
            continue;
        if (&bank->waveArcLink[i] == waveArc->topLink) {
            waveArc->topLink = bank->waveArcLink[i].next;
            DC_StoreRange(waveArc, sizeof(SNDWaveArc));
        } else {
            SNDWaveArcLink *link;
            for (link = waveArc->topLink; link != 0; link = link->next) {
                if (&bank->waveArcLink[i] == link->next)
                    break;
            }
            link->next = bank->waveArcLink[i].next;
            DC_StoreRange(link, sizeof(SNDWaveArcLink));
        }
    }
}

void SND_DestroyWaveArc(SNDWaveArc *waveArc) {
    SNDWaveArcLink *link = waveArc->topLink;
    while (link != 0) {
        SNDWaveArcLink *next = link->next;
        link->waveArc = 0;
        link->next = 0;
        DC_StoreRange(link, sizeof(SNDWaveArcLink));
        link = next;
    }
}
}
