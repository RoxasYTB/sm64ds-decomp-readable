#ifndef NITRO_SPI_PM_H
#define NITRO_SPI_PM_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SPI_PXI_START_BIT            0x02000000
#define SPI_PXI_END_BIT              0x01000000
#define SPI_PXI_INDEX_SHIFT          16
#define SPI_PXI_RESULT_COMMAND_MASK  0x00007f00
#define SPI_PXI_RESULT_COMMAND_SHIFT 8
#define SPI_PXI_RESULT_DATA_MASK     0x000000ff
#define SPI_PXI_RESULT_DATA_SHIFT    0

#define SPI_PXI_COMMAND_PM_SYNC        0x0060
#define SPI_PXI_COMMAND_PM_SLEEP_START 0x0061
#define SPI_PXI_COMMAND_PM_SLEEP_END   0x0062
#define SPI_PXI_COMMAND_PM_UTILITY     0x0063
#define SPI_PXI_COMMAND_PM_REG_READ    0x0065
#define SPI_PXI_COMMAND_PM_SELF_BLINK  0x0066
#define SPI_PXI_COMMAND_PM_GET_BLINK   0x0067
#define SPI_PXI_COMMAND_PM_REG0VALUE   0x0070
#define SPI_PXI_COMMAND_PM_REG3VALUE   0x0073

#define REG_PMIC_CTL_ADDR 0
#define PMIC_REG_NUMS     4

#define PMIC_CTL_BKLT1 (1 << 2)
#define PMIC_CTL_BKLT2 (1 << 3)

enum {
    PM_UTIL_DUMMY = 0,
    PM_UTIL_LED_ON,
    PM_UTIL_LED_BLINK_HIGH_SPEED,
    PM_UTIL_LED_BLINK_LOW_SPEED,
    PM_UTIL_LCD1_BACKLIGHT_ON,
    PM_UTIL_LCD1_BACKLIGHT_OFF,
    PM_UTIL_LCD2_BACKLIGHT_ON,
    PM_UTIL_LCD2_BACKLIGHT_OFF,
    PM_UTIL_LCD12_BACKLIGHT_ON,
    PM_UTIL_LCD12_BACKLIGHT_OFF,
    PM_UTIL_SOUND_POWER_ON,
    PM_UTIL_SOUND_POWER_OFF,
    PM_UTIL_SOUND_VOL_CTRL_ON,
    PM_UTIL_SOUND_VOL_CTRL_OFF,
    PM_UTIL_FORCE_POWER_OFF,
    PM_UTIL_FORCE_POWER_ON
};

#define PM_TRIGGER_KEY       (1 << 0)
#define PM_TRIGGER_RTC_ALARM (1 << 1)
#define PM_TRIGGER_COVER_OPEN (1 << 2)
#define PM_TRIGGER_CARD      (1 << 3)
#define PM_TRIGGER_CARTRIDGE (1 << 4)

typedef u32 PMWakeUpTrigger;
typedef u32 PMLogic;

#define PM_SUCCESS         0
#define PM_BUSY            1
#define PM_INVALID_COMMAND 0xffff

#define PM_RESULT_SUCCESS 0
#define PM_RESULT_BUSY    1
#define PM_RESULT_ERROR   2

typedef enum {
    PM_LCD_TOP = 0,
    PM_LCD_BOTTOM = 1,
    PM_LCD_ALL = 2
} PMLCDTarget;

typedef enum {
    PM_BACKLIGHT_OFF = 0,
    PM_BACKLIGHT_ON = 1
} PMBackLightSwitch;

typedef enum {
    PM_LCD_POWER_OFF = 0,
    PM_LCD_POWER_ON = 1
} PMLCDPower;

typedef enum {
    PM_LED_NONE = 0,
    PM_LED_ON = 1,
    PM_LED_BLINK_LOW = 2,
    PM_LED_BLINK_HIGH = 3
} PMLEDStatus;

typedef enum {
    PM_LED_PATTERN_NONE = 0,
    PM_LED_PATTERN_ON = 1,
    PM_LED_PATTERN_BLINK_LOW = 2,
    PM_LED_PATTERN_BLINK_HIGH = 3,
    PM_LED_PATTERN_BLINK1 = 4,
    PM_LED_PATTERN_BLINK2 = 5,
    PM_LED_PATTERN_BLINK3 = 6,
    PM_LED_PATTERN_BLINK4 = 7,
    PM_LED_PATTERN_BLINK5 = 8,
    PM_LED_PATTERN_BLINK6 = 9,
    PM_LED_PATTERN_BLINK8 = 10,
    PM_LED_PATTERN_BLINK10 = 11,
    PM_LED_PATTERN_PATTERN1 = 12,
    PM_LED_PATTERN_PATTERN2 = 13,
    PM_LED_PATTERN_PATTERN3 = 14,
    PM_LED_PATTERN_WIRELESS = 15
} PMLEDPattern;

typedef void (*PMCallback)(u32 result, void* arg);

typedef struct {
    int lock;
    PMCallback callback;
    void* callbackArg;
    void* work;
} PMiWork;
extern PMiWork PMi_Work;

typedef struct {
    u16 flag;
    u16 padding;
    u16* buffer;
} PMData16;
extern PMData16 PMi_RegisterBuffer[PMIC_REG_NUMS];

void PM_Init(void);
u32 PM_SendUtilityCommandAsync(u32, PMCallback, void*);
u32 PMi_ReadRegisterAsync(u16, u16*, PMCallback, void*);
u32 PMi_ReadRegister(u16, u16*);
u32 PMi_SetLEDAsync(PMLEDStatus, PMCallback, void*);
u32 PMi_SetLED(PMLEDStatus);
u32 PM_SetBackLightAsync(PMLCDTarget, PMBackLightSwitch, PMCallback, void*);
u32 PM_SetBackLight(PMLCDTarget, PMBackLightSwitch);
u32 PM_ForceToPowerOffAsync(PMCallback, void*);
u32 PM_ForceToPowerOff(void);
u32 PM_GetBackLight(PMBackLightSwitch*, PMBackLightSwitch*);
void PM_GoSleepMode(PMWakeUpTrigger, PMLogic, u16);
int PMi_SetLCDPower(PMLCDPower, PMLEDStatus, int, int);
int PM_SetLCDPower(PMLCDPower);
PMLCDPower PM_GetLCDPower(void);
u32 PMi_SendLEDPatternCommandAsync(PMLEDPattern, PMCallback, void*);
u32 PMi_SendLEDPatternCommand(PMLEDPattern);

#ifdef __cplusplus
}
#endif

#endif
