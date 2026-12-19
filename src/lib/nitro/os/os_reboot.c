#include "base_types.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/hw/memory_map_tcm.h"

#define BOOT_CARD_PAGE_SIZE       0x200
#define BOOT_CARD_MASTERCNT_OFS   0x1a1
#define BOOT_CARD_CNT_OFS         0x1a4
#define BOOT_CARD_CMD_OFS         0x1a8
#define BOOT_CARD_DATA_OFS        0x100010
#define BOOT_HDR_GAME_CTRL_OFS    0x60

#define OSi_HW_DTCM SDK_AUTOLOAD_DTCM_START
#define REG_IPCSYNC_ADDR (HW_REG_BASE + 0x180)

extern void ClearMemory32ByteBlocks(void* p, unsigned int n);

asm void OSi_DoBoot(void)
{
    mov ip, #HW_REG_BASE
    str ip, [ip, #0x208]
    ldr r1, =OSi_HW_DTCM
    add r1, r1, #0x3fc0
    add r1, r1, #HW_DTCM_SYSRV_OFS_INTR_VECTOR
    mov r0, #0
    str r0, [r1]
    ldr r1, =REG_IPCSYNC_ADDR
_wait_ack:
    ldrh r0, [r1]
    and r0, r0, #15
    cmp r0, #1
    bne _wait_ack
    mov r0, #0x100
    strh r0, [r1]
    ldr r0, =HW_EXCP_VECTOR_MAIN
    ldr ip, [r0]
    ldr r0, =HW_BIOS_EXCP_STACK_MAIN
    mov r1, #0x80
    bl ClearMemory32ByteBlocks
    ldr r0, =HW_EXCP_VECTOR_MAIN
    str ip, [r0]
    ldr r0, =HW_PXI_SIGNAL_PARAM_ARM9
    mov r1, #0x80
    bl ClearMemory32ByteBlocks
    ldr r1, =REG_IPCSYNC_ADDR
_wait_release:
    ldrh r0, [r1]
    and r0, r0, #15
    cmp r0, #1
    beq _wait_release
    mov r0, #0
    strh r0, [r1]
    ldr r3, =HW_ROM_HEADER_BUF
    ldr ip, [r3, #0x24]
    mov lr, ip
    ldr r11, =OSi_HW_DTCM
    ldmia r11, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10}
    mov r11, #0
    bx ip
}

void OSReadROMArea(u32 src, void* dst, int len)
{
    vu8* const reg_CARD_MASTERCNT = (vu8*)(HW_REG_BASE + BOOT_CARD_MASTERCNT_OFS);
    vu8* const reg_CARD_CMD = (vu8*)(HW_REG_BASE + BOOT_CARD_CMD_OFS);
    vu32* const reg_CARD_CNT = (vu32*)(HW_REG_BASE + BOOT_CARD_CNT_OFS);
    vu32* const reg_CARD_DATA = (vu32*)(HW_REG_BASE + BOOT_CARD_DATA_OFS);
    vu32* const hdr_GAME_BUF = (vu32*)(HW_ROM_HEADER_BUF + BOOT_HDR_GAME_CTRL_OFS);

    enum {
        CARD_MASTER_SELECT_ROM = 0x00,
        CARD_MASTER_ENABLE = 0x80,
        CARD_CMD_READ_PAGE = 0xb7,
        CARD_CTRL_CMD_MASK = 0x07000000,
        CARD_CTRL_CMD_PAGE = 0x01000000,
        CARD_CTRL_READ = 0x00000000,
        CARD_CTRL_RESET_HI = 0x20000000,
        CARD_CTRL_START = 0x80000000,
        CARD_CTRL_READY = 0x00800000,
        CARD_ENUM_END
    };

    const u32 ctrl_start
            = (u32)((*hdr_GAME_BUF & ~CARD_CTRL_CMD_MASK)
                    | (CARD_CTRL_CMD_PAGE | CARD_CTRL_READ | CARD_CTRL_START | CARD_CTRL_RESET_HI));

    int pos = -(int)(src & (BOOT_CARD_PAGE_SIZE - 1));

    while ((*reg_CARD_CNT & CARD_CTRL_START) != 0) {
    }
    *reg_CARD_MASTERCNT = (u32)(CARD_MASTER_SELECT_ROM | CARD_MASTER_ENABLE);

    for (src = (u32)(src + pos); pos < len; src += BOOT_CARD_PAGE_SIZE) {
        reg_CARD_CMD[0] = (u8)(CARD_CMD_READ_PAGE);
        reg_CARD_CMD[1] = (u8)(src >> 24);
        reg_CARD_CMD[2] = (u8)(src >> 16);
        reg_CARD_CMD[3] = (u8)(src >> 8);
        reg_CARD_CMD[4] = (u8)(src >> 0);
        reg_CARD_CMD[5] = (u8)(0);
        reg_CARD_CMD[6] = (u8)(0);
        reg_CARD_CMD[7] = (u8)(0);

        *reg_CARD_CNT = ctrl_start;
        for (;;) {
            u32 ctrl = *reg_CARD_CNT;

            if ((ctrl & CARD_CTRL_READY) != 0) {
                const u32 data = *reg_CARD_DATA;

                if ((pos >= 0) && (pos < len)) {
                    *(u32*)((u32)dst + pos) = data;
                }

                pos += sizeof(u32);
            }

            if (!(ctrl & CARD_CTRL_START)) {
                break;
            }
        }
    }
}
