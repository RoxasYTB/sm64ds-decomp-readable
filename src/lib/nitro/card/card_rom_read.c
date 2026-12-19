#include "nitro/card/card_rom_read.h"
#include "nitro/card/card_removal.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_tightly_coupled_memory.h"
#include "nitro/mi/mi_dma_transfer.h"
#include "nitro/mi/mi_memory_ops.h"

#define REG_CARD_CMD (HW_REG_BASE + 0x1a8)
#define REG_CARD_DATA_ADDR (HW_REG_BASE + 0x100010)

#define CARDMST_SEL_ROM 0x00
#define CARDMST_IF_ENABLE 0x40
#define CARDMST_ENABLE 0x80

#define CARD_DATA_READY 0x00800000
#define CARD_COMMAND_PAGE 0x01000000
#define CARD_COMMAND_MASK 0x07000000
#define CARD_RESET_HI 0x20000000
#define CARD_READ_MODE 0x00000000
#define CARD_START 0x80000000

#define MROM_OP_READ_PAGE 0xb7000000

#define MI_DMA_MAX_NUM 3

#define CARD_ALIGN_HI_BIT(n) (((n)) & ~(CARD_ROM_PAGE_SIZE - 1))
#define CARD_ALIGN_LO_BIT(n) (((n)) & (CARD_ROM_PAGE_SIZE - 1))

extern char ITCM_TEXT_START;

CARDRomStat s_card_rom_stat;

static inline int CARDi_IsInTcm(u32 buf, u32 len)
{
    const u32 d = OS_GetDTCMAddress();
    return (buf + len > (u32)&ITCM_TEXT_START && buf < HW_MAIN_MEM)
            || (d < buf + len && d + HW_DTCM_SIZE > buf);
}

static inline u32 CARDi_GetRomFlag(u32 flag)
{
    const u32 rom_ctrl = *(vu32*)(HW_ROM_HEADER_BUF + 0x60);
    return ((rom_ctrl & ~CARD_COMMAND_MASK) | flag | CARD_READ_MODE | CARD_START | CARD_RESET_HI);
}

static inline int CARDi_OnReadPageDirect(CARDRomStat* argument)
{
    CARDiCommon* cursor = &g_card_common;
    argument;

    cursor->src += CARD_ROM_PAGE_SIZE;
    cursor->dst += CARD_ROM_PAGE_SIZE;
    cursor->len -= CARD_ROM_PAGE_SIZE;

    return (cursor->len > 0);
}

static int CARDi_ReadFromCache(CARDRomStat* cursor)
{
    CARDiCommon* c = &g_card_common;
    const u32 cur_page = CARD_ALIGN_HI_BIT(c->src);

    if (cur_page == (u32)cursor->cache_page) {
        const u32 mod = c->src - cur_page;
        u32 len = CARD_ROM_PAGE_SIZE - mod;

        if (len > c->len)
            len = c->len;

        MI_CpuCopy8(cursor->cache_buf + mod, (void*)c->dst, len);

        c->src += len;
        c->dst += len;
        c->len -= len;
    }

    return (c->len > 0);
}

static void CARDi_ReadEnd(void)
{
    CARDiCommon* const cursor = &g_card_common;
    const MIDmaCallback irq_handler = cursor->callback;
    void* const argument = cursor->callback_arg;
    OSIntrMode saved_psr;

    cursor->cmd->result = CARD_RESULT_SUCCESS;
    saved_psr = OS_DisableInterrupts();
    cursor->flag &= ~(CARD_STAT_BUSY | CARD_STAT_TASK);
    OS_WakeupThread(&cursor->busy_q);
    if ((cursor->flag & CARD_STAT_RECV) != 0) {
        OS_WakeupThreadDirect(&cursor->thread);
    }
    OS_RestoreInterrupts(saved_psr);
    if (irq_handler) {
        (*irq_handler)(argument);
    }
}

static void CARDi_SetRomOp(u32 cmd1, u32 cmd2)
{
    while ((REG_CARD_CNT & CARD_START) != 0)
        ;

    REG_CARD_MASTERCNT = CARDMST_SEL_ROM | CARDMST_ENABLE | CARDMST_IF_ENABLE;
    {
        vu8* const cmd_ptr = REG_CARD_CMD;
        cmd_ptr[0] = (cmd1 >> (8 * 3));
        cmd_ptr[1] = (cmd1 >> (8 * 2));
        cmd_ptr[2] = (cmd1 >> (8 * 1));
        cmd_ptr[3] = (cmd1 >> (8 * 0));
        cmd_ptr[4] = (cmd2 >> (8 * 3));
        cmd_ptr[5] = (cmd2 >> (8 * 2));
        cmd_ptr[6] = (cmd2 >> (8 * 1));
        cmd_ptr[7] = (cmd2 >> (8 * 0));
    }
}

static inline void CARDi_SetRomOpReadPage1(u32 src)
{
    CARDi_SetRomOp((MROM_OP_READ_PAGE | (src >> 8)), (src << 24));
}

typedef struct {
    u32 src;
    u32 dst;
    u32 ctrl;
} dma_ch;

static void CARDi_SetCardDma(void)
{
    CARDiCommon* const c = &g_card_common;
    CARDRomStat* const cursor = &s_card_rom_stat;
    dma_ch* ch = (dma_ch*)(REG_DMA0SAD_ADDR + c->dma * sizeof(dma_ch));
    ch->src = REG_CARD_DATA_ADDR;
    ch->dst = c->dst;
    ch->ctrl = 0xaf000001;

    CARDi_SetRomOpReadPage1(c->src);
    REG_CARD_CNT = cursor->ctrl;
}

static void CARDi_OnReadCard(void)
{
    CARDRomStat* const cursor = &s_card_rom_stat;

    if (!CARDi_OnReadPageDirect(cursor)) {
        MI_StopDma(g_card_common.dma);
        OS_DisableIrqMask(OS_IE_CARD_DATA);
        OS_ResetRequestIrqMask(OS_IE_CARD_DATA);
        CARDi_ReadEnd();
    } else {
        CARDi_SetCardDma();
    }
}

int CARDi_TryReadCardDma(CARDRomStat* cursor)
{
    CARDiCommon* const c = &g_card_common;
    u32 len;
    s32 async = 0;
    s32 full_pages = 0;
    s32 outside_tcm = 0;
    s32 use_dma = 0;
    const u32 dst = c->dst;

    if (!(dst & 3) && c->dma <= MI_DMA_MAX_NUM)
        use_dma = 1;
    if (use_dma) {
        len = c->len;
        if (!CARDi_IsInTcm(dst, len))
            outside_tcm = 1;
    }
    if (outside_tcm && !CARD_ALIGN_LO_BIT(c->src | c->len))
        full_pages = 1;
    if (full_pages && c->len > 0)
        async = 1;

    cursor->ctrl = CARDi_GetRomFlag(CARD_COMMAND_PAGE);
    if (async) {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        DC_FlushRange((void*)c->dst, c->len);
        IC_InvalidateRange((void*)c->dst, c->len);
        OS_SetIrqFunction(OS_IE_CARD_DATA, CARDi_OnReadCard);
        OS_ResetRequestIrqMask(OS_IE_CARD_DATA);
        OS_EnableIrqMask(OS_IE_CARD_DATA);
        DC_WaitWriteBufferEmpty();
        OS_RestoreInterrupts(saved_psr);
        CARDi_SetCardDma();
    }
    return async;
}

void CARDi_ReadCard(CARDRomStat* cursor)
{
    CARDiCommon* const c = &g_card_common;
    for (;;) {
        const u32 len = CARD_ROM_PAGE_SIZE;
        u32 src = CARD_ALIGN_HI_BIT(c->src);
        u32 dst;

        if ((src != c->src) || ((c->dst & 3) != 0) || (c->len < len)) {
            dst = (u32)cursor->cache_buf;
            cursor->cache_page = (void*)src;
        } else {
            dst = c->dst;
        }

        CARDi_SetRomOpReadPage1(src);
        {
            u32 position = 0;
            REG_CARD_CNT = cursor->ctrl;
            for (;;) {
                const u32 ctrl = REG_CARD_CNT;
                if ((ctrl & CARD_DATA_READY) != 0) {
                    u32 payload = REG_CARD_DATA;
                    if (position < len)
                        ((u32*)dst)[position++] = payload;
                }
                if (!(ctrl & CARD_START))
                    break;
            }
        }

        if (dst == c->dst) {
            if (!CARDi_OnReadPageDirect(cursor))
                break;
        } else {
            if (!CARDi_ReadFromCache(cursor))
                break;
        }
    }
}

static void CARDi_ReadRomSyncCore(CARDiCommon* c)
{
    CARDRomStat* const cursor = &s_card_rom_stat;
    c;

    if (CARDi_ReadFromCache(cursor)) {
        (*cursor->read_func)(cursor);
    }
    CARDi_ReadEnd();
}

void CARDi_ReadRom(
        u32 dma, const void* src, void* dst, u32 len, MIDmaCallback callback, void* argument, int async
)
{
    CARDRomStat* const cursor = &s_card_rom_stat;
    CARDiCommon* const c = &g_card_common;

    {
        OSIntrMode saved_psr = OS_DisableInterrupts();
        while ((c->flag & CARD_STAT_BUSY) != 0)
            OS_SleepThread(&c->busy_q);
        c->flag |= CARD_STAT_BUSY;
        OS_RestoreInterrupts(saved_psr);
    }

    c->dma = dma;
    c->src = (u32)src;
    c->dst = (u32)dst;
    c->len = len;
    c->callback = callback;
    c->callback_arg = argument;

    if (dma <= MI_DMA_MAX_NUM)
        MI_StopDma(dma);

    if (CARDi_TryReadCardDma(cursor)) {
        if (!async)
            CARD_WaitRomAsync();
    } else if (async) {
        CARDi_SetTask(CARDi_ReadRomSyncCore);
    } else {
        c->cur_th = OSi_ThreadInfo.current;
        CARDi_ReadRomSyncCore(c);
    }
}

void CARD_WaitRomAsync(void)
{
    CARDi_WaitAsync();
}

void CARD_Init(void)
{
    CARDiCommon* const cursor = &g_card_common;

    if (!cursor->flag) {
        cursor->flag = CARD_STAT_INIT;
        cursor->src = cursor->dst = cursor->len = 0;
        cursor->dma = ~0;
        cursor->callback = 0;
        cursor->callback_arg = 0;

        CARDi_InitCommon();

        s_card_rom_stat.read_func = CARDi_ReadCard;

        CARD_InitPulledOutCallback();
    }
}
