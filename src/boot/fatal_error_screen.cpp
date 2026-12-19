#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "game/framework/process_root.h"
#include "game/framework/process_tree_node.h"
#include "game/framework/process_manager.h"
#include "msl/msl_string.h"
#include "nitro/spi/spi_power.h"
#include "nitro/mb/mb_api.h"
#include "nitro/pad/pad_input.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_system_reset.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/mi/mi_memory_ops.h"
#include "game/scene/scene_base.h"
#include "nitro/hw/memory_map.h"

#define CRASH_ROW_BUILD       0
#define CRASH_COL_BUILD       3
#define CRASH_COL_RIGHT       20
#define CRASH_ROW_ENTRANCE    2
#define CRASH_ROW_STAR        3
#define CRASH_ROW_AREA        4
#define CRASH_ROW_LOOP_PROC   6
#define CRASH_ROW_PROFILE     7
#define CRASH_ROW_FILE_ID     8
#define CRASH_ROW_IRQ         10
#define CRASH_ROW_WFS_STAT    11
#define CRASH_ROW_REGISTERS   3
#define CRASH_ROW_ASSERT_FILE 15
#define CRASH_ROW_ASSERT_MSG  16
#define CRASH_ROW_ROOT_HEAP   20
#define CRASH_ROW_GAME_HEAP   21
#define CRASH_ROW_SPSR        20
#define CRASH_ROW_CP15        21
#define CRASH_ROW_TIME        23
#define CRASH_REGISTER_NAME_STRIDE 3

#define CRASH_COLS 32
#define CRASH_POS(row, col) ((row) * CRASH_COLS + (col))

#define CRASH_PRINT_BUFFER_SIZE 0x100
#define CRASH_NUM_LOOP_PROCS    6
#define CRASH_NO_ACTOR          0xffff
#define CRASH_NUM_REGISTERS     17
#define CRASH_SAVED_SPSR_INDEX  0x19
#define CRASH_SCR_BLANK         0xff
#define CRASH_SCREEN_SIZE       0x800
#define CRASH_FONT_CHAR_SIZE    0x2000
#define CRASH_BACKDROP_COLOR    0x7c00
#define CRASH_FONT_PLTT_OFFSET  0x1a0
#define CRASH_FONT_PLTT_SIZE    0x60
#define CRASH_SCREEN_LINES      192

#define CRASH_STEP_IDLE         0
#define CRASH_STEP_RELEASE_1    1
#define CRASH_STEP_DOWN_B       2
#define CRASH_STEP_RELEASE_2    3
#define CRASH_STEP_START_SELECT 4
#define CRASH_STEP_INIT         5
#define CRASH_STEP_SHOWN        6

extern "C" void put_print_glyph(unsigned short* dst, int glyph);
extern "C" int vsnprintf(char* s, size_t n, const char* format, char* arg);
extern "C" u64 tick_get_milliseconds(void);
extern "C" char* get_stage_debug_name(void);
extern "C" int get_actor_debug_name(unsigned int i);

extern u8 g_debug_font_chars[];
extern u8 g_font2_d_ncl[];
extern signed char g_current_sublevel;
extern u8 g_current_entrance_id;
extern u8 g_current_star_id;
extern signed char g_current_area_id;
extern void* g_executing_process_node;
extern u16 g_current_spawn_id;
extern u8 g_base_creation_state;
extern unsigned int g_last_used_file_id;
extern int g_wfs_stat;
extern char s_crash_time_template[];

char s_crash_header_string[4] = "EF ";
char s_crash_stage_no_format[16] = "StageNo %2d:%s";
char s_crash_player_id_format[16] = "PlayerID %1d";
char s_crash_layer_no_format[16] = "LayerNo  %1d";
char s_crash_room_no_format[16] = "RoomNo   %1d";
char s_crash_loop_proc_format[16] = "LoopProc %1u:%s";
char s_crash_prof_name_format[20] = "ProfName %u:%u:%s";
extern char s_crash_file_id_format[], s_crash_irq_format[], s_crash_wfs_stat_format[],
        s_crash_register_format[];
extern char s_crash_spsr_format[], s_crash_cp15_format[], s_crash_name_value_format[],
        s_crash_root_heap_format[];
extern char s_crash_root_heap_broken_string[], s_crash_game_heap_format[], s_crash_game_heap_broken_string[],
        g_build_time_string[];

typedef struct {
    char c[52];
} buf52;
extern buf52 s_crash_register_names;

u8 g_crash_screen_unlock_step;
u8 g_crash_screen_shown;
char* g_crash_assert_message;
int g_crash_assert_line;
int* g_saved_register_values;
int g_crash_assert_file;
u32 g_crash_screen_previous_keys;
char g_crash_screen_print_buffer[CRASH_PRINT_BUFFER_SIZE];

extern "C" void screen_print(unsigned short* dst, const char* str)
{
    while (*str != 0) {
        put_print_glyph(dst++, *str++);
    }
}

extern "C" void screen_vprintf(unsigned short* dst, const char* fmt, char* args)
{
    vsnprintf(g_crash_screen_print_buffer, CRASH_PRINT_BUFFER_SIZE, fmt, args);
    screen_print(dst, g_crash_screen_print_buffer);
}

extern "C" void screen_printf(unsigned short* dst, const char* fmt, ...)
{
    char* args = (char*)(((u32)&fmt & ~3u) + 4);
    screen_vprintf(dst, fmt, args);
}

void screen_print_text(unsigned short* dest, const char* str, int value)
{
    int len = strlen(str);
    int c;
    unsigned short* p = dest + len;
    while (value != 0 && len != 0) {
        int out;
        len--;
        c = str[len];
        p--;
        if (c >= '0' && c <= '9') {
            out = value % (c - ('0' - 1));
            value = value / (c - ('0' - 1));
            out += '0';
        } else if (c >= 'a' && c <= 'z') {
            out = c;
        } else if (c >= 'A' && c <= 'Z') {
            out = c;
        } else {
            out = (int)(c);
        }
        put_print_glyph(p, (char)out);
    }
    if (len == 0)
        return;
    {
        unsigned short* q = dest + len;
        int space = ' ';
        do {
            q--;
            len--;
            put_print_glyph(q, space);
        } while (len != 0);
    }
}

void show_crash_screen(void)
{
    u16* scr = (u16*)G2_GetBG1ScrPtr();
    int hp;
    int rr;
    int cc;

    screen_print_text(
            scr + CRASH_POS(CRASH_ROW_TIME, CRASH_COL_RIGHT),
            s_crash_time_template,
            (u32)tick_get_milliseconds()
    );
    screen_print(scr, s_crash_header_string);
    screen_print(scr + CRASH_POS(CRASH_ROW_BUILD, CRASH_COL_BUILD), g_build_time_string);
    cc = g_current_sublevel;
    screen_printf(scr + CRASH_POS(1, 0), s_crash_stage_no_format, cc, get_stage_debug_name());
    screen_printf(scr + CRASH_POS(CRASH_ROW_ENTRANCE, 0), s_crash_player_id_format, g_current_entrance_id);
    screen_printf(scr + CRASH_POS(CRASH_ROW_STAR, 0), s_crash_layer_no_format, g_current_star_id);
    screen_printf(scr + CRASH_POS(CRASH_ROW_AREA, 0), s_crash_room_no_format, g_current_area_id);

    rr = FManagerC::m_now_loop_proc;
    if (rr != 0 && rr < CRASH_NUM_LOOP_PROCS)
        screen_printf(
                scr + CRASH_POS(CRASH_ROW_LOOP_PROC, 0),
                s_crash_loop_proc_format,
                rr,
                ProcessChain::get_loop_proc_name(rr)
        );

    hp = (g_executing_process_node != 0) ? ((FLiNdBaPrC*)g_executing_process_node)->owner->actor_id_value
                                         : *&g_current_spawn_id;
    if (hp != CRASH_NO_ACTOR) {
        int bb = g_base_creation_state;
        screen_printf(
                scr + CRASH_POS(CRASH_ROW_PROFILE, 0),
                s_crash_prof_name_format,
                hp,
                bb,
                get_actor_debug_name(hp)
        );
    }

    if (g_last_used_file_id != 0)
        screen_printf(scr + CRASH_POS(CRASH_ROW_FILE_ID, 0), s_crash_file_id_format, g_last_used_file_id);

    {
        u32 dispb = REG_IF;
        u32 dispa = REG_IE;
        screen_printf(scr + CRASH_POS(CRASH_ROW_IRQ, 0), s_crash_irq_format, dispa, dispb);
    }

    if (g_wfs_stat != 0)
        screen_printf(scr + CRASH_POS(CRASH_ROW_WFS_STAT, 0), s_crash_wfs_stat_format, g_wfs_stat);

    {
        int* regs = g_saved_register_values;
        if (regs != 0) {
            buf52 buf = s_crash_register_names;
            int i;
            int* tail;
            {
                i = 0;
                if (i < CRASH_NUM_REGISTERS)
                    do {
                        screen_printf(
                                scr + CRASH_POS(i + CRASH_ROW_REGISTERS, 0) + CRASH_COL_RIGHT,
                                s_crash_register_format,
                                &buf.c[i * CRASH_REGISTER_NAME_STRIDE],
                                regs[i]
                        );
                        i++;
                    } while (i < CRASH_NUM_REGISTERS);
            }
            tail = g_saved_register_values + CRASH_SAVED_SPSR_INDEX;
            screen_printf(scr + CRASH_POS(CRASH_ROW_SPSR, CRASH_COL_RIGHT), s_crash_spsr_format, tail[0]);
            screen_printf(scr + CRASH_POS(CRASH_ROW_CP15, CRASH_COL_RIGHT), s_crash_cp15_format, tail[1]);
        }
    }

    if (g_crash_assert_file != 0) {
        screen_printf(
                scr + CRASH_POS(CRASH_ROW_ASSERT_FILE, 0),
                s_crash_name_value_format,
                g_crash_assert_file,
                g_crash_assert_line
        );
        screen_print(scr + CRASH_POS(CRASH_ROW_ASSERT_MSG, 0), g_crash_assert_message);
    }

    if (Memory::root_heap_ptr->intact()) {
        int mx = Memory::root_heap_ptr->max_allocation_unit_size();
        screen_printf(
                scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0),
                s_crash_root_heap_format,
                ((int)Memory::root_heap_ptr->heap_size - mx) / 1024,
                mx / 1024
        );
    } else {
        screen_print(scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0), s_crash_root_heap_broken_string);
    }

    if (g_game_heap->intact()) {
        int mx = g_game_heap->max_allocation_unit_size();
        screen_printf(
                scr + CRASH_POS(CRASH_ROW_GAME_HEAP, 0),
                s_crash_game_heap_format,
                ((int)g_game_heap->heap_size - mx) / 1024,
                mx / 1024
        );
    } else {
        screen_print(scr + CRASH_POS(CRASH_ROW_ROOT_HEAP, 0), s_crash_game_heap_broken_string);
    }

    g_crash_screen_shown = 1;
}

void reset_crash_screen(void)
{
    void* ptr = G2_GetBG1ScrPtr();
    volatile unsigned short val = CRASH_SCR_BLANK;
    MI_CpuFill16(ptr, val, CRASH_SCREEN_SIZE);
}

void init_crash_screen(void)
{
    dScene_c::reset_hardware_registers();
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetVisiblePlane(DISPLAY_LAYER_BG1);
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0xf000,
            GX_BG_CHARBASE_0x10000,
            GX_BG_EXTPLTT_01
    );
    GX_LoadBG1Char(g_debug_font_chars, 0, CRASH_FONT_CHAR_SIZE);
    *(volatile short*)HW_BG_PLTT = CRASH_BACKDROP_COLOR;
    GX_LoadBGPltt(g_font2_d_ncl, CRASH_FONT_PLTT_OFFSET, CRASH_FONT_PLTT_SIZE);
    reset_crash_screen();
    show_crash_screen();
    GX_DispOn();
    GXS_DispOff();
}

void run_crash_screen_frame(void)
{
    u32 current;
    u32 old;
    u8 sel;
    u16 raw;

    raw = PAD_Read();
    current = raw & PAD_KEYPORT_MASK;
    old = g_crash_screen_previous_keys;
    g_crash_screen_previous_keys = current;
    old = current & (old ^ current);
    sel = g_crash_screen_unlock_step;

    switch (sel) {
        case CRASH_STEP_IDLE:
            if (old & PAD_BUTTON_DEBUG)
                g_crash_screen_unlock_step = CRASH_STEP_INIT;
            if (current == (PAD_BUTTON_L | PAD_BUTTON_R | PAD_KEY_LEFT | PAD_BUTTON_A))
                g_crash_screen_unlock_step++;
            break;
        case CRASH_STEP_RELEASE_1:
            if (current == 0)
                g_crash_screen_unlock_step = sel + 1;
            break;
        case CRASH_STEP_DOWN_B:
            if (current & ~(PAD_KEY_DOWN | PAD_BUTTON_B)) {
                g_crash_screen_unlock_step = CRASH_STEP_IDLE;
                break;
            }
            if (current == (PAD_KEY_DOWN | PAD_BUTTON_B))
                g_crash_screen_unlock_step = sel + 1;
            break;
        case CRASH_STEP_RELEASE_2:
            if (current == 0)
                g_crash_screen_unlock_step = sel + 1;
            break;
        case CRASH_STEP_START_SELECT:
            if (current & ~(PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
                g_crash_screen_unlock_step = CRASH_STEP_IDLE;
                break;
            }
            if (current == (PAD_BUTTON_START | PAD_BUTTON_SELECT))
                g_crash_screen_unlock_step = sel + 1;
            break;
        case CRASH_STEP_INIT:
            init_crash_screen();
            g_crash_screen_unlock_step++;
        case CRASH_STEP_SHOWN:
            show_crash_screen();
            if ((current & (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT))
                == (PAD_BUTTON_L | PAD_BUTTON_R | PAD_BUTTON_START | PAD_BUTTON_SELECT)) {
                if (!MB_IsMultiBootChild()) {
                    OS_ResetSystem(0);
                } else {
                    PM_ForceToPowerOff();
                }
            }
            if (old & PAD_BUTTON_A) {
                if (current & PAD_BUTTON_SELECT) {
                    mHeap::Heap_t* pa = Memory::root_heap_ptr;
                    mHeap::Heap_t* pb = Memory::default_heap_ptr;
                    mHeap::Heap_t* pc = g_game_heap;
                    if (current & PAD_KEY_LEFT) {
                        pa->rescue();
                    } else if (current & PAD_KEY_RIGHT) {
                        pc->rescue();
                    } else if (current & PAD_KEY_UP) {
                        pb->rescue();
                    }
                }
            }
            break;
    }

    while ((int)REG_VCOUNT >= CRASH_SCREEN_LINES) {
    }
    while ((int)REG_VCOUNT < CRASH_SCREEN_LINES) {
    }
}
