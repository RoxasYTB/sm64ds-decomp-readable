#include "base_types.h"
#include "nitro/os/os_cp15.h"
#include "msl/msl_core.h"
#include "nitro/isd/isd_debugger.h"

#define ISD_NUM_OVERLAY_TABLES 2
#define ISD_EDIT_MPU_REGION    0x02600029
#define ISD_OVERLAY_LOCKED     0x80
#define ISD_OVERLAY_EDITING    0x2
#define ISD_ADDR_SPACE_END     0x100000000ULL
#define ISD_OVERLAY_MAX_SIZE   0xf0000000

#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma optimize_for_size on

#define EB(t, n) ((struct OverlayTable *)((char *)(t) + ((n) << 4)))

namespace InterruptState {
void set_fiq_enabled(bool);
void set_irq_enabled(bool);
}

extern "C" {
struct OverlayInfo {
    u32 m_VMA;
    u32 rom_offset;
    u32 m_SIZE;
    u32 unused;
};

struct OverlayInfoWords {
    u32 w[4];
};

inline void copy_info(struct OverlayInfo* d, const struct OverlayInfo* s)
{
    *(struct OverlayInfoWords*)d = *(const struct OverlayInfoWords*)s;
}

struct OverlayTableHeader {
    u32 m_nInfoCount;
    int lock;
    int flags;
    int pad;
};

struct OverlayTable {
    struct OverlayTableHeader m_header;
    struct OverlayInfo m_info[1];

    void InsertSlot(u32 nIndex);
    void DeleteSlot(u32 nIndex);
};

struct SavedIntState {
    u32 irq_state;
    u32 fiq_state;
    u32 mpu_region7;

    void EnterEdit();
    void LeaveEdit() const;
};

extern struct OverlayTable* sIsdOverlayTables[2];
extern const char sIsdOverlayFileName[0x15c];
extern const char sIsdAssertVmaAtOrBelow;
extern const char sIsdAssertEndAboveVma;
extern const char sIsdAssertVmaEqual;
extern const char sIsdAssertSizeAboveWrap;
extern const char sIsdAssertSizeNonZero[32];
extern const char sIsdAssertSizeInRange[44];
extern const char sIsdAssertIndexBelowCount[40];
extern const char sIsdAssertIndexAtMostCount[40];

extern int DisableIrqGetPrevious(void);
extern int DisableFiqGetPrevious(void);
extern u32 AtomicSwap(u32 value, void* lock);

void OverlayTable::InsertSlot(u32 nIndex)
{
    unsigned int n;
    int i;
    if (nIndex > this->m_header.m_nInfoCount) {
        CoreLib::__assert(sIsdOverlayFileName, 66, sIsdAssertIndexAtMostCount, 1);
    }
    n = this->m_header.m_nInfoCount;
    if (n - nIndex != 0) {
        for (i = (int)n - 1; i >= (int)nIndex; i--)
            copy_info(&this->m_info[i + 1], &this->m_info[i]);
    }
    this->m_header.m_nInfoCount++;
}

void OverlayTable::DeleteSlot(u32 nIndex)
{
    unsigned int n;
    if (nIndex >= this->m_header.m_nInfoCount) {
        CoreLib::__assert(sIsdOverlayFileName, 85, sIsdAssertIndexBelowCount, 1);
    }
    this->m_header.m_nInfoCount--;
    for (n = this->m_header.m_nInfoCount; nIndex < n; nIndex++)
        copy_info(&this->m_info[nIndex], &this->m_info[nIndex + 1]);
}

void SavedIntState::EnterEdit()
{
    this->irq_state = DisableIrqGetPrevious();
    this->fiq_state = DisableFiqGetPrevious();
    this->mpu_region7 = CP15::get_mpu_data_region7();
    CP15::set_mpu_data_region7(ISD_EDIT_MPU_REGION);
}

void SavedIntState::LeaveEdit() const
{
    CP15::set_mpu_data_region7(this->mpu_region7);
    ((void (*)(int))InterruptState::set_fiq_enabled)(this->fiq_state);
    ((void (*)(int))InterruptState::set_irq_enabled)(this->irq_state);
}

int _ISDbgLib_RegistOverlayInfo(OverlayInitProc type, u32 nVMA, u32 lma, u32 size)
{
    unsigned long long end;
    unsigned long long addr64;
    int found;
    unsigned long long vma64;
    u32 i;
    u32 k;
    u32 j;
    SavedIntState state;
    struct OverlayTable* pInfo;

    pInfo = ((unsigned)type >= ISD_NUM_OVERLAY_TABLES) ? 0 : sIsdOverlayTables[type];
    if (!pInfo)
        return 0;
    if (size == 0)
        return 1;

    (&state)->EnterEdit();
    while (AtomicSwap(ISD_OVERLAY_LOCKED, &pInfo->m_header.lock) != 0) {
    }

    pInfo->m_header.flags |= ISD_OVERLAY_EDITING;
    addr64 = nVMA;
    if (addr64 + size > ISD_ADDR_SPACE_END) {
        size = (u32)(ISD_ADDR_SPACE_END - addr64);
    }
    end = addr64 + size;

    found = 0;
    i = 0;
    vma64 = nVMA;
    for (; i < pInfo->m_header.m_nInfoCount && !found; i++) {
        u32 ea = pInfo->m_info[i].m_VMA;
        if (ea > nVMA) {
            found = 1;
            pInfo->InsertSlot(i);
            pInfo->m_info[i].m_VMA = nVMA;
            pInfo->m_info[i].rom_offset = lma;
            pInfo->m_info[i].m_SIZE = size;
            pInfo->m_info[i].unused = 0;
            j = i + 1;
            while (i + 1 < pInfo->m_header.m_nInfoCount) {
                if ((unsigned long long)pInfo->m_info[j].m_VMA + pInfo->m_info[j].m_SIZE <= end) {
                    pInfo->DeleteSlot(i + 1);
                    continue;
                }
                {
                    long long nWrapSize = (long long)end - (long long)pInfo->m_info[j].m_VMA;
                    if (nWrapSize <= 0)
                        break;
                    if (!(pInfo->m_info[j].m_SIZE > (u32)nWrapSize)) {
                        CoreLib::__assert(sIsdOverlayFileName, 289, &sIsdAssertSizeAboveWrap, 1);
                    }
                    EB(pInfo, j)->m_info[0].m_VMA += (u32)nWrapSize;
                    EB(pInfo, j)->m_info[0].rom_offset += (u32)nWrapSize;
                    EB(pInfo, j)->m_info[0].m_SIZE -= (u32)nWrapSize;
                    if (!(pInfo->m_info[j].m_SIZE != 0)) {
                        CoreLib::__assert(sIsdOverlayFileName, 295, sIsdAssertSizeNonZero, 1);
                    }
                    if (!(pInfo->m_info[j].m_SIZE < ISD_OVERLAY_MAX_SIZE)) {
                        CoreLib::__assert(sIsdOverlayFileName, 296, sIsdAssertSizeInRange, 1);
                    }
                    break;
                }
            }
        } else if (ea <= nVMA) {
            if (vma64 < (unsigned long long)(u32)ea + pInfo->m_info[i].m_SIZE) {
                if (!(ea <= nVMA)) {
                    CoreLib::__assert(sIsdOverlayFileName, 302, &sIsdAssertVmaAtOrBelow, 1);
                }
                if (!((unsigned long long)(u32)pInfo->m_info[i].m_VMA + pInfo->m_info[i].m_SIZE > vma64)) {
                    CoreLib::__assert(sIsdOverlayFileName, 303, &sIsdAssertEndAboveVma, 1);
                }
                if (nVMA != pInfo->m_info[i].m_VMA) {
                    u32 ni;
                    struct OverlayTable* dstb;
                    struct OverlayTable* srcb;
                    pInfo->InsertSlot(i);
                    ni = i + 1;
                    dstb = EB(pInfo, i);
                    srcb = EB(pInfo, ni);
                    i = ni;
                    copy_info(&dstb->m_info[0], &srcb->m_info[0]);
                    dstb->m_info[0].m_SIZE = nVMA - dstb->m_info[0].m_VMA;
                    srcb->m_info[0].m_VMA += dstb->m_info[0].m_SIZE;
                    srcb->m_info[0].rom_offset += dstb->m_info[0].m_SIZE;
                    srcb->m_info[0].m_SIZE -= dstb->m_info[0].m_SIZE;
                }
                if (!(nVMA == pInfo->m_info[i].m_VMA)) {
                    CoreLib::__assert(sIsdOverlayFileName, 316, &sIsdAssertVmaEqual, 1);
                }
                if (pInfo->m_info[i].m_SIZE <= size) {
                    found = 1;
                    pInfo->m_info[i].rom_offset = lma;
                    pInfo->m_info[i].m_SIZE = size;
                    k = i + 1;
                    while (i + 1 < pInfo->m_header.m_nInfoCount) {
                        u32 wc = pInfo->m_info[k].m_SIZE;
                        u32 wa = pInfo->m_info[k].m_VMA;
                        if ((unsigned long long)wa + wc <= end) {
                            pInfo->DeleteSlot(i + 1);
                            continue;
                        }
                        {
                            long long nWrapSize = (long long)end - (long long)wa;
                            if (nWrapSize <= 0)
                                break;
                            if (!(wc > (u32)nWrapSize)) {
                                CoreLib::__assert(sIsdOverlayFileName, 337, &sIsdAssertSizeAboveWrap, 1);
                            }
                            EB(pInfo, k)->m_info[0].m_VMA += (u32)nWrapSize;
                            EB(pInfo, k)->m_info[0].rom_offset += (u32)nWrapSize;
                            EB(pInfo, k)->m_info[0].m_SIZE -= (u32)nWrapSize;
                        }
                    }
                } else {
                    found = 1;
                    EB(pInfo, i)->m_info[0].m_VMA += size;
                    EB(pInfo, i)->m_info[0].rom_offset += size;
                    EB(pInfo, i)->m_info[0].m_SIZE -= size;
                    pInfo->InsertSlot(i);
                    pInfo->m_info[i].m_VMA = nVMA;
                    pInfo->m_info[i].rom_offset = lma;
                    pInfo->m_info[i].m_SIZE = size;
                    pInfo->m_info[i].unused = 0;
                }
            }
        }
    }

    if (!found) {
        pInfo->InsertSlot(i);
        pInfo->m_info[i].m_VMA = nVMA;
        pInfo->m_info[i].rom_offset = lma;
        pInfo->m_info[i].m_SIZE = size;
        pInfo->m_info[i].unused = 0;
    }

    pInfo->m_header.flags &= ~ISD_OVERLAY_EDITING;
    pInfo->m_header.lock = 0;
    (&state)->LeaveEdit();
    return 1;
}

int _ISDbgLib_UnregistOverlayInfo(OverlayInitProc type, u32 nVMA, u32 size)
{
    unsigned long long end;
    unsigned long long addr64;
    int found;
    u32 i;
    SavedIntState state;
    struct OverlayTable* pInfo;

    pInfo = ((unsigned)type >= ISD_NUM_OVERLAY_TABLES) ? 0 : sIsdOverlayTables[type];
    if (!pInfo)
        return 0;
    if (size == 0)
        return 1;

    (&state)->EnterEdit();
    while (AtomicSwap(ISD_OVERLAY_LOCKED, &pInfo->m_header.lock) != 0) {
    }

    pInfo->m_header.flags |= ISD_OVERLAY_EDITING;
    addr64 = nVMA;
    if (addr64 + size > ISD_ADDR_SPACE_END) {
        size = (u32)(ISD_ADDR_SPACE_END - addr64);
    }
    end = addr64 + size;

    found = 0;
    for (i = 0; i < pInfo->m_header.m_nInfoCount && !found; i++) {
        u32 ea = pInfo->m_info[i].m_VMA;
        if (ea > nVMA) {
            if ((unsigned long long)(u32)ea + pInfo->m_info[i].m_SIZE <= end) {
                size -= ea - nVMA;
                nVMA = ea;
                found = 1;
            }
        }
        if (ea <= nVMA) {
            if (nVMA < (unsigned long long)(u32)ea + pInfo->m_info[i].m_SIZE) {
                found = 1;
            }
        }
        if (!found)
            continue;

        if (!(ea <= nVMA)) {
            CoreLib::__assert(sIsdOverlayFileName, 425, &sIsdAssertVmaAtOrBelow, 1);
        }
        if (!((unsigned long long)(u32)pInfo->m_info[i].m_VMA + pInfo->m_info[i].m_SIZE > nVMA)) {
            CoreLib::__assert(sIsdOverlayFileName, 426, &sIsdAssertEndAboveVma, 1);
        }

        if (nVMA != pInfo->m_info[i].m_VMA) {
            u32 ni;
            struct OverlayTable* dstb;
            struct OverlayTable* srcb;
            pInfo->InsertSlot(i);
            ni = i + 1;
            dstb = EB(pInfo, i);
            srcb = EB(pInfo, ni);
            i = ni;
            copy_info(&dstb->m_info[0], &srcb->m_info[0]);
            dstb->m_info[0].m_SIZE = nVMA - dstb->m_info[0].m_VMA;
            srcb->m_info[0].m_VMA += dstb->m_info[0].m_SIZE;
            srcb->m_info[0].rom_offset += dstb->m_info[0].m_SIZE;
            srcb->m_info[0].m_SIZE -= dstb->m_info[0].m_SIZE;
        }

        if (!(nVMA == pInfo->m_info[i].m_VMA)) {
            CoreLib::__assert(sIsdOverlayFileName, 439, &sIsdAssertVmaEqual, 1);
        }

        if (pInfo->m_info[i].m_SIZE <= size) {
            pInfo->DeleteSlot(i);
            while (i < pInfo->m_header.m_nInfoCount) {
                u32 wc = pInfo->m_info[i].m_SIZE;
                u32 wa = pInfo->m_info[i].m_VMA;
                if ((unsigned long long)(u32)wa + wc <= end) {
                    pInfo->DeleteSlot(i);
                    continue;
                }
                {
                    long long nWrapSize = (long long)end - wa;
                    if (nWrapSize <= 0)
                        break;
                    if (!(wc > (u32)nWrapSize)) {
                        CoreLib::__assert(sIsdOverlayFileName, 458, &sIsdAssertSizeAboveWrap, 1);
                    }
                    EB(pInfo, i)->m_info[0].m_VMA += (u32)nWrapSize;
                    EB(pInfo, i)->m_info[0].rom_offset += (u32)nWrapSize;
                    EB(pInfo, i)->m_info[0].m_SIZE -= (u32)nWrapSize;
                }
            }
        } else {
            struct OverlayTable* eb = EB(pInfo, i);
            eb->m_info[0].m_VMA += size;
            eb->m_info[0].rom_offset += size;
            eb->m_info[0].m_SIZE -= size;
        }
    }

    pInfo->m_header.flags &= ~ISD_OVERLAY_EDITING;
    pInfo->m_header.lock = 0;
    (&state)->LeaveEdit();
    return 1;
}
}

extern const char sIsdOverlayFileName[0x15c]
        = "isdoverlay.c\0\0\0\0pInfo->m_info[i].m_VMA <= nVMA\0"
          "\0(u64)pInfo->m_info[i].m_VMA + pInfo->m_info[i].m_SIZE > nVMA\0"
          "\0\0\0pInfo->m_info[i].m_VMA == nVMA\0\0"
          "pInfo->m_info[i + j].m_SIZE > (u32)nWrapSize\0"
          "\0\0\0pInfo->m_info[i + j].m_SIZE > 0\0pInfo->m_info[i + j].m_SIZE < 0xf0000000\0"
          "\0\0\0nIndex < pInfo->m_header.m_nInfoCount\0"
          "\0\0nIndex <= pInfo->m_header.m_nInfoCount\0";
