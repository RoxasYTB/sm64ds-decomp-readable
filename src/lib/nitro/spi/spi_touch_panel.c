#include "base_types.h"
#include "nitro/cp/cp_divide.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_shared_work.h"
#include "nitro/spi/spi_touch_panel.h"
#include "nitro/pxi/pxi_fifo_queue.h"
#include "nitro/pxi/pxi_setup.h"
#include "nitro/spi/spi_user_settings.h"

#define TP_RESULT_DATA_MASK     0x00ff
#define TP_RESULT_COMMAND_MASK  0x7f00
#define TP_RESULT_COMMAND_SHIFT 8
#define TP_DIV_ONE 0x10000000

typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define NULL 0

#define SPI_PXI_START_BIT 0x02000000
#define SPI_PXI_END_BIT 0x01000000
#define SPI_PXI_INDEX_SHIFT 16
#define SPI_PXI_DATA_MASK 0x0000ffff

#define SPI_PXI_COMMAND_TP_SAMPLING 0x0000
#define SPI_PXI_COMMAND_TP_AUTO_ON 0x0001
#define SPI_PXI_COMMAND_TP_AUTO_OFF 0x0002
#define SPI_PXI_COMMAND_TP_SETUP_STABILITY 0x0003
#define SPI_PXI_COMMAND_TP_AUTO_SAMPLING 0x0010

#define SPI_PXI_RESULT_SUCCESS 0x0000
#define SPI_PXI_RESULT_INVALID_COMMAND 0x0001
#define SPI_PXI_RESULT_INVALID_PARAMETER 0x0002
#define SPI_PXI_RESULT_ILLEGAL_STATUS 0x0003
#define SPI_PXI_RESULT_EXCLUSIVE 0x0004

typedef union {
    struct {
        u32 x : 12;
        u32 y : 12;
        u32 touch : 1;
        u32 validity : 2;
        u32 dummy : 5;
    } e;
    u32 raw;
    u16 half_words[2];
} spi_tp_data;

#define GX_LCD_SIZE_X 256
#define GX_LCD_SIZE_Y 192

#define TP_RAW_MAX 0x1000
#define TP_CALIBRATE_DOT_SCALE_SHIFT 8
#define TP_CALIBRATE_ORIGIN_SCALE_SHIFT 2
#define TP_CALIBRATE_DOT_INV_SCALE_SHIFT (28 - TP_CALIBRATE_DOT_SCALE_SHIFT)

static void TPi_TpCallback(PXIFifoTag tag, u32 payload, BOOL err);

typedef struct {
    s32 x0;
    s32 xDotSize;
    s32 x_dot_size_inv;
    s32 y0;
    s32 yDotSize;
    s32 y_dot_size_inv;
} t_pi_calibrate_param;

static struct {
    TPRecvCallback callback;
    TPData buf;
    u16 index;
    u16 frequence;
    TPData* samplingBufs;
    u16 bufSize;
    t_pi_calibrate_param calibrate;
    u16 calibrate_flg;
    vu16 state;
    vu16 err_flg;
    vu16 command_flg;
} s_tp_state;

static inline BOOL TPi_SamplingNow(void)
{
    if (0 > PXI_SendWordByFifo(
                PXI_FIFO_TAG_TOUCHPANEL,
                SPI_PXI_START_BIT | SPI_PXI_END_BIT | (0 << SPI_PXI_INDEX_SHIFT)
                        | (SPI_PXI_COMMAND_TP_SAMPLING << 8),
                0
        )) {
        return FALSE;
    }

    return TRUE;
}

static inline BOOL TPi_AutoSamplingOn(u16 v_count, u8 frequency)
{
    if (0 > PXI_SendWordByFifo(
                PXI_FIFO_TAG_TOUCHPANEL,
                SPI_PXI_START_BIT | (0 << SPI_PXI_INDEX_SHIFT) | (SPI_PXI_COMMAND_TP_AUTO_ON << 8)
                        | frequency,
                0
        )) {
        return FALSE;
    }

    if (0 > PXI_SendWordByFifo(
                PXI_FIFO_TAG_TOUCHPANEL, SPI_PXI_END_BIT | (1 << SPI_PXI_INDEX_SHIFT) | v_count, 0
        )) {
        return FALSE;
    }

    return TRUE;
}

static inline BOOL TPi_SetupStability(u8 retry, u16 range)
{
    if (0 > PXI_SendWordByFifo(
                PXI_FIFO_TAG_TOUCHPANEL,
                SPI_PXI_START_BIT | (0 << SPI_PXI_INDEX_SHIFT) | (SPI_PXI_COMMAND_TP_SETUP_STABILITY << 8)
                        | retry,
                0
        )) {
        return FALSE;
    }

    if (0 > PXI_SendWordByFifo(
                PXI_FIFO_TAG_TOUCHPANEL, SPI_PXI_END_BIT | (1 << SPI_PXI_INDEX_SHIFT) | range, 0
        )) {
        return FALSE;
    }

    return TRUE;
}

static inline void TPi_CopyTpFromSystemWork(TPData* outcome)
{
    spi_tp_data spi_tp;

    spi_tp.half_words[0] = *(u16*)(&(OS_GetSystemWork()->touch_panel[0]));
    spi_tp.half_words[1] = *(u16*)(&(OS_GetSystemWork()->touch_panel[2]));

    outcome->x = spi_tp.e.x;
    outcome->y = spi_tp.e.y;
    outcome->touch = (u8)spi_tp.e.touch;
    outcome->validity = (u8)spi_tp.e.validity;
}

static inline void TPi_ErrorAtPxi(TPRequestCommand command)
{
    s_tp_state.err_flg |= (1 << command);

    if (s_tp_state.callback) {
        (s_tp_state.callback)(command, TP_RESULT_PXI_BUSY, 0);
    }
}

static void TPi_TpCallback(PXIFifoTag tag, u32 payload, BOOL err)
{
#pragma unused(tag)

    u16 outcome;
    u16 command;

    outcome = (payload & SPI_PXI_DATA_MASK);
    command = ((outcome & TP_RESULT_COMMAND_MASK) >> TP_RESULT_COMMAND_SHIFT);

    if (err) {
        TPi_ErrorAtPxi(command);
        return;
    }

    if (command == SPI_PXI_COMMAND_TP_AUTO_SAMPLING) {
        s_tp_state.index++;

        if (s_tp_state.index >= s_tp_state.bufSize) {
            s_tp_state.index = 0;
        }

        TPi_CopyTpFromSystemWork(&s_tp_state.samplingBufs[s_tp_state.index]);

        if (s_tp_state.callback) {
            (s_tp_state.callback)(command, TP_RESULT_SUCCESS, (u8)s_tp_state.index);
        }

        return;
    }

    if (!(payload & SPI_PXI_END_BIT)) {
        return;
    }

    switch ((outcome & TP_RESULT_DATA_MASK)) {
        case SPI_PXI_RESULT_SUCCESS:
            switch (command) {
                case SPI_PXI_COMMAND_TP_SAMPLING:
                    TPi_CopyTpFromSystemWork(&s_tp_state.buf);
                    s_tp_state.state = TP_STATE_READY;
                    break;
                case SPI_PXI_COMMAND_TP_AUTO_ON:
                    s_tp_state.state = TP_STATE_AUTO_SAMPLING;
                    break;
                case SPI_PXI_COMMAND_TP_AUTO_OFF:
                    s_tp_state.state = TP_STATE_READY;
                    break;
            }

            s_tp_state.command_flg &= ~(1 << command);

            if (s_tp_state.callback) {
                (s_tp_state.callback)(command, TP_RESULT_SUCCESS, 0);
            }

            break;
        case SPI_PXI_RESULT_EXCLUSIVE:
            outcome = TP_RESULT_EXCLUSIVE;
            goto common;
        case SPI_PXI_RESULT_INVALID_PARAMETER:
            outcome = TP_RESULT_INVALID_PARAMETER;
            goto common;
        case SPI_PXI_RESULT_ILLEGAL_STATUS:
            outcome = TP_RESULT_ILLEGAL_STATUS;
        common:
            s_tp_state.err_flg |= (1 << command);
            s_tp_state.command_flg &= ~(1 << command);

            if (s_tp_state.callback) {
                (s_tp_state.callback)(command, (outcome & TP_RESULT_DATA_MASK), 0);
            }
            break;

        case SPI_PXI_RESULT_INVALID_COMMAND:
        default:
            OS_Terminate();
            return;
    }
}

void TP_Init(void)
{
    static u16 initial = FALSE;

    if (initial) {
        return;
    }

    initial = TRUE;

    PXI_Init();

    s_tp_state.index = 0;
    s_tp_state.callback = NULL;
    s_tp_state.samplingBufs = NULL;
    s_tp_state.state = TP_STATE_READY;
    s_tp_state.calibrate_flg = FALSE;
    s_tp_state.command_flg = 0;
    s_tp_state.err_flg = 0;

    while (!PXI_IsCallbackReady(PXI_FIFO_TAG_TOUCHPANEL, PXI_PROC_ARM7)) {
    }

    PXI_SetFifoRecvCallback(PXI_FIFO_TAG_TOUCHPANEL, TPi_TpCallback);
}

BOOL TP_GetUserInfo(TPCalibrateParam* calibrate)
{
    NVRAMConfig* details = (NVRAMConfig*)(OS_GetSystemWork()->nvramUserInfo);

    u16 x_end, y_end, x2, y2, dx1, dy1, dx2, dy2;

    x_end = details->ncd.tp.raw_x1;
    y_end = details->ncd.tp.raw_y1;
    dx1 = (details->ncd.tp.dx1);
    dy1 = (details->ncd.tp.dy1);
    x2 = details->ncd.tp.raw_x2;
    y2 = details->ncd.tp.raw_y2;
    dx2 = (details->ncd.tp.dx2);
    dy2 = (details->ncd.tp.dy2);

    if (x_end == 0 && x2 == 0 && y_end == 0 && y2 == 0) {
        return FALSE;
    }

    if (TP_CalcCalibrateParam(calibrate, x_end, y_end, dx1, dy1, x2, y2, dx2, dy2) != 0) {
        return FALSE;
    }

    return TRUE;
}

void TP_SetCalibrateParam(const TPCalibrateParam* param)
{
    OSIntrMode saved_irq;

    if (param == NULL) {
        s_tp_state.calibrate_flg = FALSE;
        return;
    }

    saved_irq = OS_DisableInterrupts();

    CP_SetDiv32_32(TP_DIV_ONE, param->xDotSize);

    s_tp_state.calibrate.x0 = param->x0;
    s_tp_state.calibrate.xDotSize = param->xDotSize;
    s_tp_state.calibrate.x_dot_size_inv = CP_GetDivResult32();

    CP_SetDiv32_32(TP_DIV_ONE, param->yDotSize);

    s_tp_state.calibrate.y0 = param->y0;
    s_tp_state.calibrate.yDotSize = param->yDotSize;
    s_tp_state.calibrate.y_dot_size_inv = CP_GetDivResult32();

    OS_RestoreInterrupts(saved_irq);

    s_tp_state.calibrate_flg = TRUE;
}

void TP_RequestSamplingAsync(void)
{
    OSIntrMode saved_irq;

    saved_irq = OS_DisableInterrupts();

    if (TPi_SamplingNow() == FALSE) {
        OS_RestoreInterrupts(saved_irq);
        TPi_ErrorAtPxi(TP_REQUEST_COMMAND_SAMPLING);
        return;
    }

    s_tp_state.command_flg |= TP_REQUEST_COMMAND_FLAG_SAMPLING;
    s_tp_state.err_flg &= ~TP_REQUEST_COMMAND_FLAG_SAMPLING;

    OS_RestoreInterrupts(saved_irq);
}

u32 TP_GetCalibratedResult(TPData* outcome)
{
    if (s_tp_state.err_flg & TP_REQUEST_COMMAND_FLAG_SAMPLING) {
        return 1;
    }

    *outcome = s_tp_state.buf;
    TP_GetCalibratedPoint(outcome, outcome);
    return 0;
}

u32 TP_WaitCalibratedResult(TPData* outcome)
{
    TP_WaitBusy(TP_REQUEST_COMMAND_FLAG_SAMPLING);
    return TP_GetCalibratedResult(outcome);
}

void TP_RequestAutoSamplingStartAsync(u16 vcount, u16 frequence, TPData samplingBufs[], u16 bufSize)
{
    u32 i;
    OSIntrMode saved_irq;

    s_tp_state.samplingBufs = samplingBufs;
    s_tp_state.index = 0;
    s_tp_state.frequence = frequence;
    s_tp_state.bufSize = bufSize;

    for (i = 0; i < bufSize; i++) {
        s_tp_state.samplingBufs[i].touch = TP_TOUCH_OFF;
    }

    saved_irq = OS_DisableInterrupts();

    if ((u8)TPi_AutoSamplingOn(vcount, frequence) == FALSE) {
        OS_RestoreInterrupts(saved_irq);
        TPi_ErrorAtPxi(TP_REQUEST_COMMAND_AUTO_ON);
        return;
    }

    s_tp_state.command_flg |= TP_REQUEST_COMMAND_FLAG_AUTO_ON;
    s_tp_state.err_flg &= ~TP_REQUEST_COMMAND_FLAG_AUTO_ON;

    OS_RestoreInterrupts(saved_irq);
}

void TP_RequestSetStabilityAsync(u8 retry, u16 range)
{
    OSIntrMode saved_irq;

    saved_irq = OS_DisableInterrupts();

    if (TPi_SetupStability(retry, range) == FALSE) {
        OS_RestoreInterrupts(saved_irq);
        TPi_ErrorAtPxi(TP_REQUEST_COMMAND_SET_STABILITY);
        return;
    }

    s_tp_state.command_flg |= TP_REQUEST_COMMAND_FLAG_SET_STABILITY;
    s_tp_state.err_flg &= ~TP_REQUEST_COMMAND_FLAG_SET_STABILITY;

    OS_RestoreInterrupts(saved_irq);
}

u16 TP_GetLatestIndexInAuto(void)
{
    return s_tp_state.index;
}

#define IN_S16_RANGE(x) ((x) < 0x8000 && (x) >= -0x8000)

u32 TP_CalcCalibrateParam(
        TPCalibrateParam* calibrate,
        u16 raw_x1,
        u16 raw_y1,
        u16 dx1,
        u16 dy1,
        u16 raw_x2,
        u16 raw_y2,
        u16 dx2,
        u16 dy2
)
{
    s32 rx_span, dx_width, ry_span, dy_span;
    s32 div_tmp;
    OSIntrMode saved_irq;

    if (raw_x1 >= TP_RAW_MAX || raw_y1 >= TP_RAW_MAX || raw_x2 >= TP_RAW_MAX || raw_y2 >= TP_RAW_MAX) {
        return 1;
    }
    if (dx1 >= GX_LCD_SIZE_X || dx2 >= GX_LCD_SIZE_X || dy1 >= GX_LCD_SIZE_Y || dy2 >= GX_LCD_SIZE_Y) {
        return 1;
    }
    if (dx1 == dx2 || dy1 == dy2 || raw_x1 == raw_x2 || raw_y1 == raw_y2) {
        return 1;
    }

    rx_span = raw_x1 - raw_x2;
    dx_width = dx1 - dx2;

    saved_irq = OS_DisableInterrupts();

    CP_SetDiv32_32((rx_span) << TP_CALIBRATE_DOT_SCALE_SHIFT, dx_width);

    ry_span = raw_y1 - raw_y2;
    dy_span = dy1 - dy2;

    div_tmp = CP_GetDivResult32();
    CP_SetDiv32_32((ry_span) << TP_CALIBRATE_DOT_SCALE_SHIFT, dy_span);

    if (!IN_S16_RANGE(div_tmp)) {
        OS_RestoreInterrupts(saved_irq);
        return 1;
    }
    calibrate->xDotSize = div_tmp;
    div_tmp = (s16)((((raw_x1 + raw_x2) << TP_CALIBRATE_DOT_SCALE_SHIFT) - ((dx1 + dx2) * calibrate->xDotSize))
                  >> (TP_CALIBRATE_DOT_SCALE_SHIFT - TP_CALIBRATE_ORIGIN_SCALE_SHIFT + 1));
    if (!IN_S16_RANGE(div_tmp)) {
        OS_RestoreInterrupts(saved_irq);
        return 1;
    }
    calibrate->x0 = div_tmp;

    div_tmp = CP_GetDivResult32();
    OS_RestoreInterrupts(saved_irq);

    if (!IN_S16_RANGE(div_tmp)) {
        return 1;
    }

    calibrate->yDotSize = div_tmp;
    div_tmp = (s16)((((raw_y1 + raw_y2) << TP_CALIBRATE_DOT_SCALE_SHIFT) - ((dy1 + dy2) * calibrate->yDotSize))
                  >> (TP_CALIBRATE_DOT_SCALE_SHIFT - TP_CALIBRATE_ORIGIN_SCALE_SHIFT + 1));
    if (!IN_S16_RANGE(div_tmp)) {
        return 1;
    }

    calibrate->y0 = div_tmp;

    return 0;
}

void TP_GetCalibratedPoint(TPData* disp, const TPData* raw)
{
    t_pi_calibrate_param* cal;

    enum {
        MAX_X = GX_LCD_SIZE_X - 1,
        MAX_Y = GX_LCD_SIZE_Y - 1
    };

    if (!s_tp_state.calibrate_flg) {
        *disp = *raw;
        return;
    }

    cal = &s_tp_state.calibrate;

    disp->touch = raw->touch;
    disp->validity = raw->validity;

    if (raw->touch == 0) {
        disp->x = 0;
        disp->y = 0;
        return;
    }

    disp->x
            = ((((u64)(raw->x << TP_CALIBRATE_ORIGIN_SCALE_SHIFT) - cal->x0) * cal->x_dot_size_inv)
               >> (TP_CALIBRATE_DOT_INV_SCALE_SHIFT + TP_CALIBRATE_ORIGIN_SCALE_SHIFT));

    if ((s16)disp->x < 0) {
        disp->x = 0;
    } else if ((s16)disp->x > MAX_X) {
        disp->x = MAX_X;
    }

    disp->y
            = ((((u64)(raw->y << TP_CALIBRATE_ORIGIN_SCALE_SHIFT) - cal->y0) * cal->y_dot_size_inv)
               >> (TP_CALIBRATE_DOT_INV_SCALE_SHIFT + TP_CALIBRATE_ORIGIN_SCALE_SHIFT));

    if ((s16)disp->y < 0) {
        disp->y = 0;
    } else if ((s16)disp->y > MAX_Y) {
        disp->y = MAX_Y;
    }
}

void TP_WaitBusy(TPRequestCommandFlag command_flgs)
{
    while (s_tp_state.command_flg & command_flgs) {
    }
}

u32 TP_CheckError(TPRequestCommandFlag command_flgs)
{
    return (s_tp_state.err_flg & command_flgs);
}
