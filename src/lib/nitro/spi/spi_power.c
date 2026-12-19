#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_vblank.h"
#include "nitro/os/os_mutexes.h"
#include "nitro/hw/io_registers.h"
#include "nitro/spi/spi_power.h"
#include "nitro/ctrdg/cartridge_core.h"
#include "nitro/hw/memory_map_shared.h"
#include "nitro/mb/mb_api.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/pxi/pxi_setup.h"

#define PM_DATA_BYTE_MASK 0xff
#define PM_SPIN_100MS 0x332340

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

inline u32 PMi_MakeData1(u32 bit, u32 seq, u32 command, u32 data)
{
    return (bit) | ((seq) << SPI_PXI_INDEX_SHIFT) | ((command) << 8) | ((data)&PM_DATA_BYTE_MASK);
}

inline u32 PMi_MakeData2(u32 bit, u32 seq, u32 data)
{
    return (bit) | ((seq) << SPI_PXI_INDEX_SHIFT) | ((data) & 0xffff);
}

#define PMi_SetCallback(callback, argument)      do {                                        PMi_Work.callback = (callback);         PMi_Work.callbackArg = (argument);       } while (0)

#define PMi_WAIT_FRAME 7

static inline BOOL OS_EnableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

static inline BOOL OS_DisableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

static inline BOOL OS_RestoreIrq(BOOL enable)
{
    u16 prep = REG_IME;
    REG_IME = enable;
    return prep;
}

#define REG_GX_POWCNT_LCD_MASK 0x0001

static inline void GXi_PowerLCD(BOOL enable)
{
    if (enable) {
        REG_POWCNT1 |= REG_GX_POWCNT_LCD_MASK;
    } else {
        REG_POWCNT1 &= ~REG_GX_POWCNT_LCD_MASK;
    }
}

extern u8 PMi_IsInit[];
extern volatile int PMi_SyncFlag;
extern int PMi_SleepEndFlag;
extern u32 PMi_LCDCount;
extern OSMutex PMi_Mutex;

void PMi_CommonCallback(PXIFifoTag tag, u32 data, BOOL err);
u32 PMi_SendSleepStart(u16 trigger_bits, u16 key_pattern);
void PMi_SendPxiData(u32 data);

int PMi_Lock(void)
{
    OSIntrMode saved_irq = OS_DisableInterrupts();

    if (PMi_Work.lock) {
        OS_RestoreInterrupts(saved_irq);
        return FALSE;
    }

    PMi_Work.lock = TRUE;
    OS_RestoreInterrupts(saved_irq);

    return TRUE;
}

void PMi_WaitBusy(void)
{
    volatile int* cursor = &PMi_Work.lock;

    while (*cursor) {
    }
}

void PMi_DummyCallback(u32 outcome, void* argument)
{
    *(u32*)argument = outcome;
}

void PMi_CallCallbackAndUnlock(u32 outcome)
{
    PMCallback callback;
    void* argument;

    callback = PMi_Work.callback;
    argument = PMi_Work.callbackArg;

    if (PMi_Work.lock) {
        PMi_Work.lock = FALSE;
    }

    if (callback) {
        PMi_Work.callback = NULL;
        (callback)(outcome, argument);
    }
}

void PM_Init(void)
{
    int index;

    if (*(u16*)PMi_IsInit) {
        return;
    }

    *(u16*)PMi_IsInit = TRUE;
    PMi_Work.lock = FALSE;
    PMi_Work.callback = NULL;

    PXI_Init();
    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_PM, PXI_PROC_ARM7)) {
    }

    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_PM, PMi_CommonCallback);

    for (index = 0; index < PMIC_REG_NUMS; index++) {
        PMi_RegisterBuffer[index].flag = FALSE;
    }

    OS_InitMutex(&PMi_Mutex);

    PMi_LCDCount = OS_GetVBlankCount();
}

void PMi_CommonCallback(PXIFifoTag tag, u32 data, BOOL err)
{
    u16 command;
    u16 pxi_result;

    if (err) {
        PMi_CallCallbackAndUnlock(PM_RESULT_ERROR);
        return;
    }

    command = ((data & SPI_PXI_RESULT_COMMAND_MASK) >> SPI_PXI_RESULT_COMMAND_SHIFT);
    pxi_result = ((data & SPI_PXI_RESULT_DATA_MASK) >> SPI_PXI_RESULT_DATA_SHIFT);

    if (SPI_PXI_COMMAND_PM_REG0VALUE <= command && command <= SPI_PXI_COMMAND_PM_REG3VALUE) {
        int num = (command - SPI_PXI_COMMAND_PM_REG0VALUE);
        u16 value = (pxi_result & SPI_PXI_RESULT_DATA_MASK);
        u16* buffer = PMi_RegisterBuffer[num].buffer;

        if (buffer) {
            *buffer = value;
        }
        PMi_RegisterBuffer[num].flag = TRUE;
        pxi_result = PM_RESULT_SUCCESS;
    } else if (command == SPI_PXI_COMMAND_PM_SYNC) {
        PMi_SyncFlag = TRUE;
    } else if (command == SPI_PXI_COMMAND_PM_SLEEP_END) {
        PMi_SleepEndFlag = TRUE;
    } else if (command == SPI_PXI_COMMAND_PM_GET_BLINK) {
        if (PMi_Work.work) {
            *(u32*)PMi_Work.work = pxi_result;
        }
        pxi_result = PM_RESULT_SUCCESS;
    }

    PMi_CallCallbackAndUnlock(pxi_result);
}

u32 PMi_SendSleepStart(u16 trigger_bits, u16 key_intr_data)
{
    u32 pxi_send_data;
    volatile int* cursor;

    if (!PMi_Lock()) {
        return PM_BUSY;
    }

    PMi_SyncFlag = 0;
    pxi_send_data = PMi_MakeData1(SPI_PXI_START_BIT | SPI_PXI_END_BIT, 0, SPI_PXI_COMMAND_PM_SYNC, 0);
    PMi_SendPxiData(pxi_send_data);

    cursor = &PMi_SyncFlag;
    while (*cursor == 0) {
    }

    *cursor = 0;
    PMi_SleepEndFlag = 0;

    PMi_SetLCDPower(PM_LCD_POWER_OFF, PM_LED_BLINK_LOW, FALSE, FALSE);

    pxi_send_data = PMi_MakeData1(SPI_PXI_START_BIT, 0, SPI_PXI_COMMAND_PM_SLEEP_START, trigger_bits);
    PMi_SendPxiData(pxi_send_data);

    pxi_send_data = PMi_MakeData2(SPI_PXI_END_BIT, 1, key_intr_data);
    PMi_SendPxiData(pxi_send_data);

    return PM_SUCCESS;
}

u32 PM_SendUtilityCommandAsync(u32 number, PMCallback callback, void* argument)
{
    u32 pxi_send_data;

    if (!PMi_Lock()) {
        return PM_BUSY;
    }

    PMi_SetCallback(callback, argument);

    pxi_send_data = PMi_MakeData1(SPI_PXI_START_BIT, 0, SPI_PXI_COMMAND_PM_UTILITY, number >> 16);
    PMi_SendPxiData(pxi_send_data);

    pxi_send_data = PMi_MakeData2(SPI_PXI_END_BIT, 1, number);
    PMi_SendPxiData(pxi_send_data);

    return PM_SUCCESS;
}

u32 PMi_ReadRegisterAsync(u16 register_addr, u16* buffer, PMCallback callback, void* argument)
{
    u32 pxi_send_data;

    if (!PMi_Lock()) {
        return PM_BUSY;
    }

    PMi_RegisterBuffer[register_addr].flag = FALSE;
    PMi_SetCallback(callback, argument);
    PMi_RegisterBuffer[register_addr].buffer = buffer;

    pxi_send_data = PMi_MakeData1(
            SPI_PXI_START_BIT | SPI_PXI_END_BIT, 0, SPI_PXI_COMMAND_PM_REG_READ, register_addr
    );
    PMi_SendPxiData(pxi_send_data);

    return PM_SUCCESS;
}

u32 PMi_ReadRegister(u16 register_addr, u16* buffer)
{
    u32 command_result;
    u32 send_result = PMi_ReadRegisterAsync(register_addr, buffer, PMi_DummyCallback, &command_result);

    if (send_result == PM_SUCCESS) {
        PMi_WaitBusy();
        return command_result;
    }

    return send_result;
}

u32 PMi_SetLEDAsync(PMLEDStatus status, PMCallback callback, void* argument)
{
    u32 command;

    switch (status) {
        case PM_LED_ON:
            command = PM_UTIL_LED_ON;
            break;
        case PM_LED_BLINK_HIGH:
            command = PM_UTIL_LED_BLINK_HIGH_SPEED;
            break;
        case PM_LED_BLINK_LOW:
            command = PM_UTIL_LED_BLINK_LOW_SPEED;
            break;
        default:
            command = 0;
    }

    return (command) ? PM_SendUtilityCommandAsync(command, callback, argument) : PM_INVALID_COMMAND;
}

u32 PMi_SetLED(PMLEDStatus status)
{
    u32 command_result;
    u32 send_result = PMi_SetLEDAsync(status, PMi_DummyCallback, &command_result);

    if (send_result == PM_SUCCESS) {
        PMi_WaitBusy();
        return command_result;
    }

    return send_result;
}

u32 PM_SetBackLightAsync(PMLCDTarget goal, PMBackLightSwitch sw, PMCallback callback, void* argument)
{
    u32 command = 0;

    if (goal == PM_LCD_TOP) {
        if (sw == PM_BACKLIGHT_ON) {
            command = PM_UTIL_LCD2_BACKLIGHT_ON;
        }
        if (sw == PM_BACKLIGHT_OFF) {
            command = PM_UTIL_LCD2_BACKLIGHT_OFF;
        }
    } else if (goal == PM_LCD_BOTTOM) {
        if (sw == PM_BACKLIGHT_ON) {
            command = PM_UTIL_LCD1_BACKLIGHT_ON;
        }
        if (sw == PM_BACKLIGHT_OFF) {
            command = PM_UTIL_LCD1_BACKLIGHT_OFF;
        }
    } else if (goal == PM_LCD_ALL) {
        if (sw == PM_BACKLIGHT_ON) {
            command = PM_UTIL_LCD12_BACKLIGHT_ON;
        }
        if (sw == PM_BACKLIGHT_OFF) {
            command = PM_UTIL_LCD12_BACKLIGHT_OFF;
        }
    }

    return (command) ? PM_SendUtilityCommandAsync(command, callback, argument) : PM_INVALID_COMMAND;
}

u32 PM_SetBackLight(PMLCDTarget goal, PMBackLightSwitch sw)
{
    u32 command_result;
    u32 send_result = PM_SetBackLightAsync(goal, sw, PMi_DummyCallback, &command_result);

    if (send_result == PM_SUCCESS) {
        PMi_WaitBusy();
        return command_result;
    }

    return send_result;
}

u32 PM_ForceToPowerOffAsync(PMCallback callback, void* argument)
{
    return PM_SendUtilityCommandAsync(PM_UTIL_FORCE_POWER_OFF, callback, argument);
}

u32 PM_ForceToPowerOff(void)
{
    u32 command_result;
    u32 send_result = PM_ForceToPowerOffAsync(PMi_DummyCallback, &command_result);

    if (send_result == PM_SUCCESS) {
        PMi_WaitBusy();
        return command_result;
    }

    return send_result;
}

u32 PM_GetBackLight(PMBackLightSwitch* top, PMBackLightSwitch* bottom)
{
    u16 reg;
    u32 outcome;

    if ((outcome = PMi_ReadRegister(REG_PMIC_CTL_ADDR, &reg)) == PM_SUCCESS) {
        if (top) {
            *top = (reg & PMIC_CTL_BKLT2) ? PM_BACKLIGHT_ON : PM_BACKLIGHT_OFF;
        }
        if (bottom) {
            *bottom = (reg & PMIC_CTL_BKLT1) ? PM_BACKLIGHT_ON : PM_BACKLIGHT_OFF;
        }
    }

    return outcome;
}

void PMi_SendPxiData(u32 data)
{
    while (PXI_SendWordByFifo(PXI_FIFO_TAG_PM, data, FALSE) != PXI_FIFO_SUCCESS) {
    }
}

void PM_GoSleepMode(PMWakeUpTrigger trigger_bits, PMLogic logic, u16 key_pattern)
{
    BOOL prep_irq;
    OSIntrMode prep_intr_mode;
    OSIrqMask prep_intr_mask;
    BOOL power_off_flag = FALSE;

    prep_irq = OS_DisableIrq();
    prep_intr_mode = OS_DisableInterrupts();
    prep_intr_mask = OS_DisableIrqMask((1 << OS_IRQ_TABLE_MAX) - 1);
    OS_SetIrqMask(OS_IE_SPFIFO_RECV);
    OS_RestoreInterrupts(prep_intr_mode);
    OS_EnableIrq();

    if (trigger_bits & PM_TRIGGER_CARD) {
        if (MB_IsMultiBootChild()) {
            trigger_bits &= ~PM_TRIGGER_CARD;
        }
    }

    if (trigger_bits & PM_TRIGGER_CARTRIDGE) {
        if (!CTRDG_IsExisting()) {
            trigger_bits &= ~PM_TRIGGER_CARTRIDGE;
        }
    }

    while (PMi_SendSleepStart(trigger_bits, logic | key_pattern) != PM_SUCCESS) {
    }

    OS_Halt();

    OS_SpinWait(PM_SPIN_100MS);

    if (trigger_bits & PM_TRIGGER_CARD) {
        if (REG_IF & OS_IE_CARD_IREQ) {
            power_off_flag = TRUE;
        }
    }

    if (!power_off_flag) {
        PMi_SetLCDPower(PM_LCD_POWER_ON, PM_LED_ON, TRUE, FALSE);
    }

    OS_DisableInterrupts();
    OS_SetIrqMask(prep_intr_mask);
    OS_RestoreInterrupts(prep_intr_mode);
    OS_RestoreIrq(prep_irq);

    if (power_off_flag) {
        PM_ForceToPowerOff();
    }
}

int PMi_SetLCDPower(PMLCDPower sw, PMLEDStatus led_status, int skip, int is_sync)
{
    switch (sw) {
        case PM_LCD_POWER_ON:
            if (!skip && OS_GetVBlankCount() - PMi_LCDCount <= PMi_WAIT_FRAME) {
                return FALSE;
            }

            if (led_status != PM_LED_NONE) {
                if (is_sync) {
                    PMi_SetLED(led_status);
                } else {
                    PMi_SetLEDAsync(led_status, NULL, NULL);
                }
            }

            GXi_PowerLCD(TRUE);
            break;
        case PM_LCD_POWER_OFF:
            GXi_PowerLCD(FALSE);

            PMi_LCDCount = OS_GetVBlankCount();

            if (led_status != PM_LED_NONE) {
                if (is_sync) {
                    PMi_SetLED(led_status);
                } else {
                    PMi_SetLEDAsync(led_status, NULL, NULL);
                }
            }
            break;
    }

    return TRUE;
}

int PM_SetLCDPower(PMLCDPower sw)
{
    if (sw != PM_LCD_POWER_ON) {
        sw = PM_LCD_POWER_OFF;
    }

    return PMi_SetLCDPower(sw, PM_LED_NONE, FALSE, TRUE);
}

PMLCDPower PM_GetLCDPower(void)
{
    return (REG_POWCNT1 & REG_GX_POWCNT_LCD_MASK) ? PM_LCD_POWER_ON : PM_LCD_POWER_OFF;
}

u32 PMi_SendLEDPatternCommandAsync(PMLEDPattern pattern, PMCallback callback, void* argument)
{
    u32 pxi_send_data;

    if (!PMi_Lock()) {
        return PM_BUSY;
    }

    PMi_SetCallback(callback, argument);

    pxi_send_data
            = PMi_MakeData1(SPI_PXI_START_BIT | SPI_PXI_END_BIT, 0, SPI_PXI_COMMAND_PM_SELF_BLINK, pattern);
    PMi_SendPxiData(pxi_send_data);

    return PM_SUCCESS;
}

u32 PMi_SendLEDPatternCommand(PMLEDPattern pattern)
{
    u32 command_result;
    u32 send_result = PMi_SendLEDPatternCommandAsync(pattern, PMi_DummyCallback, &command_result);

    if (send_result == PM_SUCCESS) {
        PMi_WaitBusy();
        return command_result;
    }

    return send_result;
}

u8 PMi_IsInit[0x5c];
