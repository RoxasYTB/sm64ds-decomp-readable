//cpp
/* The minigame banners ("Start!", "Time Over", "Game Over"...): the three
 * MgBanner records in gMgBanners and the 29 files they show.
 * Mg_LoadBannerFiles loads the files for the game language; Banner_Init
 * decompresses one into a graphics slot and sets up a banner to show it. Each
 * banner then runs the setup, behavior and render handlers of its style
 * (spin, drop, wave, squeeze, fall, pop-spin, press, zoom, slide-in) and draws
 * its graphic as a list of OAM records.
 *
 * `#pragma defer_codegen off` keeps the functions in source order, which is
 * the cartridge's order. */

#pragma defer_codegen off

#include "types.h"
#include "OamAttr.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Vector2.h"
#include "Sound.h"
#include "math/Approach.h"
#include "nitro/gx/gxcommon.h"
#include "nitro/gx/gx_bgcnt.h"
#include "MWCPlusLib.h"
#include "dScMgBase_c.h"
#include "LevelRng.h"
#include "MgBanner.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "Matrix2x2.h"
#include "sound_data.h"
#include "mg_banner_ids.h"
#include "mg_display_mode_ids.h"
#include "mg_number.h"

struct SlotCharNos {
    int v[3];
};
/* The banner files: 29 graphics, loaded together. An MgBanner whose mFileIndex
   is MG_BANNER_FILE_NUM shows nothing. */
#define MG_BANNER_FILE_NUM 29
#define MG_BANNER_OAM_END       0xffff /* attr3 of the last record of a banner's OAM list */
#define MG_BANNER_OAM_X_SIGN    0x100  /* an OAM record's x is 9 bits signed: from here on it is negative */
#define MG_BANNER_OAM_X_WRAP    0x200
#define MG_BANNER_SQUEEZE_RATE  0xcc   /* squeeze amount gained per fixed-point frame of the timer */
#define MG_BANNER_DIGIT_W       0x10   /* px width of a level digit */
#define MG_BANNER_RADIX         10
#define MG_BANNER_DROP_DELAY    48     /* frames before a dropped banner starts moving */
#define MG_BANNER_DROP_SPEED    16     /* px per frame of the drop */
#define MG_BANNER_DROP_START_DY 96     /* px above the top of the screen where it starts */
#define MG_BANNER_FALL_START_Y  96
#define MG_BANNER_BURST_PARTICLES 32   /* a full turn in 11.25 degree steps */
#define MG_BANNER_BURST_LIFE_RAND 60   /* the burst particles live 90 to 150 frames */
#define MG_BANNER_BURST_LIFE_MIN  90
#define MG_BANNER_ZOOM_HOLD     0x1e   /* frames the zoom holds after one frame per four OAM records */
#define MG_BANNER_OFFSCREEN_RIGHT 320  /* px where a banner sliding in from the right starts */
#define MG_BANNER_OFFSCREEN_LEFT  (-0x40)
#define MG_BANNER_OFFSCREEN_BOTTOM 200
#define MG_BANNER_OFFSCREEN_TOP   (-8)
#define MG_BANNER_SLIDE_X_SPEED 0x10   /* px per frame of a horizontal slide */
#define MG_BANNER_SLIDE_Y_SPEED 4      /* ... and of a vertical one */

struct Entry {
    int file;
    OamAttr **sprites;
};
struct EntryTable {
    Entry e[MG_BANNER_FILE_NUM];
};

extern "C" {
void Deallocate(void *ptr);
int GetGameLanguage(void);
void *LoadFile(int handle);
void DecompressLZ16(void *src, void *dst);
int Mg_CopySpriteList(void *src, void *dst, int add);
void Mg_SpawnFx(short state, short timer, Vector2 *pos, Vector2 *vel, Vector2 *accel);
void Mg_RenderSpriteOnMtx(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
void Mg_RenderSpriteOn(OamAttr *a, int b, int c, int d, int e);
int Mg_GetLevel(void);
void Mg_DrawBigNumber(int a, int b, int c, int d, int e, int f, int g);
}

/* The first OBJ character number of each graphics slot, {0x380, 0x300, 0x340}
   (MG_BANNER_SLOTn_CHARS / 32). Banner_Init copies it whole to the stack and
   indexes the copy: the code of a local `int charNo[3] = {...}`, whose
   initializer template the ROM keeps here in .data. Written that way, mwccarm
   emits the same Banner_Init but puts the template in an anonymous .rodata
   object outside this unit's claimed .data (measured), so the copy stays. */
SlotCharNos sMgBannerGfxSlotCharNo = {{0x380, 0x300, 0x340}};
extern "C" {
/* The per-message banner graphics: one OAM sprite list for each message and
   language. The pointer cells sit together above the lists; the English
   cells are named after their message, the rest keep their ROM addresses, as
   do the lists themselves. Each list ends at the record whose attr3 is
   0xffff, which is the terminator Mg_CopySpriteList stops on. */
OamAttr sMgMsgFullHouseFrenchSprite0[4] = {{0x00f8, 0x41e3, 0xc000, 0x0000},
                                  {0x00f8, 0x41f1, 0xc002, 0x0000},
                                  {0x00f8, 0x41ff, 0xc004, 0x0000},
                                  {0x00f8, 0x400d, 0xc006, 0xffff}};
OamAttr sMgMsgNoPairSpanishSprite0[4] = {{0x00f8, 0x41e5, 0xc000, 0x0000},
                                  {0x00f8, 0x41f3, 0xc002, 0x0000},
                                  {0x00f8, 0x4001, 0xc004, 0x0000},
                                  {0x00f8, 0x400e, 0xc006, 0xffff}};
OamAttr sMgMsgFullHouseItalianSprite0[4] = {{0x00f8, 0x41e3, 0xc000, 0x0000},
                                  {0x00f8, 0x41f1, 0xc002, 0x0000},
                                  {0x00f8, 0x41ff, 0xc004, 0x0000},
                                  {0x00f8, 0x400d, 0xc006, 0xffff}};
OamAttr sMgMsgFullHouseSpanishSprite0[4] = {{0x00f8, 0x41e3, 0xc000, 0x0000},
                                  {0x00f8, 0x41f1, 0xc002, 0x0000},
                                  {0x00f8, 0x41ff, 0xc004, 0x0000},
                                  {0x00f8, 0x400d, 0xc006, 0xffff}};
OamAttr sMgMsgDislikeItalianSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgGoalGermanSprite0[4] = {{0x00f0, 0x81ca, 0x8000, 0x0000},
                                  {0x00f0, 0x81e2, 0x9004, 0x0000},
                                  {0x00f0, 0x81fb, 0xa008, 0x0000},
                                  {0x00f0, 0x8017, 0xb00c, 0xffff}};
OamAttr sMgMsgGoalSpanishSprite0[4] = {{0x00f0, 0x81c7, 0x8000, 0x0000},
                                  {0x00f0, 0x81e4, 0x9004, 0x0000},
                                  {0x00f0, 0x8001, 0xa008, 0x0000},
                                  {0x00f0, 0x8019, 0xb00c, 0xffff}};
OamAttr sMgMsgHateFrenchSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgGoalEnglishSprite0[4] = {{0x00f0, 0x81c3, 0x8000, 0x0000},
                                  {0x00f0, 0x81e1, 0x9004, 0x0000},
                                  {0x00f0, 0x81ff, 0xa008, 0x0000},
                                  {0x00f0, 0x801d, 0xb00c, 0xffff}};
OamAttr sMgMsgHateGermanSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgHateEnglishSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgHateItalianSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgHateSpanishSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgLoveEnglishSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgNoPairEnglishSprite0[4] = {{0x00f8, 0x41e3, 0xc000, 0x0000},
                                  {0x00f8, 0x41f1, 0xc002, 0x0000},
                                  {0x00f8, 0x41ff, 0xc004, 0x0000},
                                  {0x00f8, 0x400d, 0xc006, 0xffff}};
OamAttr sMgMsgQuitEnglishSprite0[4] = {{0x00f8, 0x41e3, 0xc000, 0x0000},
                                  {0x00f8, 0x41f2, 0xc002, 0x0000},
                                  {0x00f8, 0x41fe, 0xc004, 0x0000},
                                  {0x00f8, 0x4009, 0xc006, 0xffff}};
OamAttr sMgMsgQuitItalianSprite0[4] = {{0x00f8, 0x41e7, 0xc000, 0x0000},
                                  {0x00f8, 0x41f4, 0xc002, 0x0000},
                                  {0x00f8, 0x4003, 0xc004, 0x0000},
                                  {0x00f8, 0x4011, 0xc006, 0xffff}};
OamAttr sMgMsgLevelClearSpanishSprite0[4] = {{0x00f0, 0x81c8, 0x8000, 0x0000},
                                  {0x00f0, 0x81e0, 0x9004, 0x0000},
                                  {0x00f0, 0x81f7, 0xa008, 0x0000},
                                  {0x00f0, 0x8016, 0xb00c, 0xffff}};
OamAttr sMgMsgLikeFrenchSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgDislikeFrenchSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgLikeGermanSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgThreeCardSpanishSprite0[4] = {{0x00f8, 0x41e6, 0xc000, 0x0000},
                                  {0x00f8, 0x41f4, 0xc002, 0x0000},
                                  {0x00f8, 0x4002, 0xc004, 0x0000},
                                  {0x00f8, 0x400b, 0xc006, 0xffff}};
OamAttr sMgMsgLikeSpanishSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgLoveFrenchSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgLoveGermanSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgDrawEnglishSprite0[4] = {{0x00f0, 0x81c3, 0xc000, 0x0000},
                                  {0x00f0, 0x81e2, 0xc004, 0x0000},
                                  {0x00f0, 0x8001, 0xc008, 0x0000},
                                  {0x00f0, 0x801c, 0xc00c, 0xffff}};
OamAttr sMgMsgLoveItalianSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgDislikeGermanSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgLoveSpanishSprite0[4] = {{0x40f0, 0xc180, 0xa000, 0x0000},
                                  {0x40f0, 0xc1c0, 0xa008, 0x0000},
                                  {0x40f0, 0xc000, 0xa010, 0x0000},
                                  {0x40f0, 0xc040, 0xa018, 0xffff}};
OamAttr sMgMsgDislikeSpanishSprite0[4] = {{0x40f0, 0xc180, 0x9000, 0x0000},
                                  {0x40f0, 0xc1c0, 0x9008, 0x0000},
                                  {0x40f0, 0xc000, 0x9010, 0x0000},
                                  {0x40f0, 0xc040, 0x9018, 0xffff}};
OamAttr sMgMsgNoPairFrenchSprite0[4] = {{0x00f8, 0x41e7, 0xc000, 0x0000},
                                  {0x00f8, 0x41f5, 0xc002, 0x0000},
                                  {0x00f8, 0x41fe, 0xc004, 0x0000},
                                  {0x00f8, 0x400b, 0xc006, 0xffff}};
OamAttr sMgMsgStartEnglishSprite0[5] = {{0x00f0, 0x81ba, 0xa000, 0x0000},
                                  {0x00f0, 0x81d7, 0xa004, 0x0000},
                                  {0x00f0, 0x81ef, 0xa008, 0x0000},
                                  {0x00f0, 0x800b, 0xa00c, 0x0000},
                                  {0x00f0, 0x8027, 0xa004, 0xffff}};
OamAttr sMgMsgOnePairEnglishSprite0[5] = {{0x00f8, 0x41d8, 0xc000, 0x0000},
                                  {0x00f8, 0x41f0, 0xc002, 0x0000},
                                  {0x00f8, 0x41fd, 0xc004, 0x0000},
                                  {0x00f8, 0x400a, 0xc006, 0x0000},
                                  {0x00f8, 0x4017, 0xc008, 0xffff}};
OamAttr sMgMsgFiveCardEnglishSprite0[5] = {{0x00f8, 0x41dc, 0xc000, 0x0000},
                                  {0x00f8, 0x41e9, 0xc002, 0x0000},
                                  {0x00f8, 0x41f7, 0xc004, 0x0000},
                                  {0x00f8, 0x4006, 0xc006, 0x0000},
                                  {0x00f8, 0x4014, 0xc008, 0xffff}};
OamAttr sMgMsgEsperEnglishSprite0[5] = {{0x00f0, 0x81b5, 0x9000, 0x0000},
                                  {0x00f0, 0x81d2, 0x9004, 0x0000},
                                  {0x00f0, 0x81ef, 0x9008, 0x0000},
                                  {0x00f0, 0x800b, 0x900c, 0x0000},
                                  {0x00f0, 0x8029, 0x9010, 0xffff}};
OamAttr sMgMsgLevelClearEnglishSprite0[5] = {{0x00f0, 0x81b5, 0x8000, 0x0000},
                                  {0x00f0, 0x81d3, 0x9004, 0x0000},
                                  {0x00f0, 0x81ef, 0xa008, 0x0000},
                                  {0x00f0, 0x800e, 0xb00c, 0x0000},
                                  {0x00f0, 0x802b, 0xc010, 0xffff}};
OamAttr sMgMsgLevelEnglishSprite0[5] = {{0x00f8, 0x41db, 0x8000, 0x0000},
                                  {0x00f8, 0x41e9, 0x8002, 0x0000},
                                  {0x00f8, 0x41f7, 0x8004, 0x0000},
                                  {0x00f8, 0x4006, 0x8006, 0x0000},
                                  {0x00f8, 0x4013, 0x8008, 0xffff}};
OamAttr sMgMsgLevelGermanSprite0[5] = {{0x00f8, 0x41db, 0x8000, 0x0000},
                                  {0x00f8, 0x41e9, 0x8002, 0x0000},
                                  {0x00f8, 0x41f7, 0x8004, 0x0000},
                                  {0x00f8, 0x4006, 0x8006, 0x0000},
                                  {0x00f8, 0x4013, 0x8008, 0xffff}};
OamAttr sMgMsgLevelSpanishSprite0[5] = {{0x00f8, 0x41df, 0x8000, 0x0000},
                                  {0x00f8, 0x41ed, 0x8002, 0x0000},
                                  {0x00f8, 0x41f5, 0x8004, 0x0000},
                                  {0x00f8, 0x4004, 0x8006, 0x0000},
                                  {0x00f8, 0x4013, 0x8008, 0xffff}};
OamAttr sMgMsgOnePairGermanSprite0[5] = {{0x00f8, 0x41db, 0xc000, 0x0000},
                                  {0x00f8, 0x41ee, 0xc002, 0x0000},
                                  {0x00f8, 0x41fb, 0xc004, 0x0000},
                                  {0x00f8, 0x4009, 0xc006, 0x0000},
                                  {0x00f8, 0x4017, 0xc008, 0xffff}};
OamAttr sMgMsgQuitSpanishSprite0[5] = {{0x00f8, 0x41df, 0xc000, 0x0000},
                                  {0x00f8, 0x41ee, 0xc002, 0x0000},
                                  {0x00f8, 0x41fc, 0xc004, 0x0000},
                                  {0x00f8, 0x400a, 0xc006, 0x0000},
                                  {0x00f8, 0x4013, 0xc008, 0xffff}};
OamAttr sMgMsgFourCardFrenchSprite0[5] = {{0x00f8, 0x41de, 0xc000, 0x0000},
                                  {0x00f8, 0x41ec, 0xc002, 0x0000},
                                  {0x00f8, 0x41fa, 0xc004, 0x0000},
                                  {0x00f8, 0x4008, 0xc006, 0x0000},
                                  {0x00f8, 0x4016, 0xc008, 0xffff}};
OamAttr sMgMsgLikeItalianSprite0[5] = {{0x00f0, 0x81be, 0xa000, 0x0000},
                                  {0x00f0, 0x81d3, 0xa004, 0x0000},
                                  {0x00f0, 0x81e6, 0xa008, 0x0000},
                                  {0x00f0, 0x8004, 0xa00c, 0x0000},
                                  {0x00f0, 0x8023, 0xa010, 0xffff}};
OamAttr sMgMsgFiveCardFrenchSprite0[5] = {{0x00f8, 0x41dc, 0xc000, 0x0000},
                                  {0x00f8, 0x41e9, 0xc002, 0x0000},
                                  {0x00f8, 0x41f7, 0xc004, 0x0000},
                                  {0x00f8, 0x4006, 0xc006, 0x0000},
                                  {0x00f8, 0x4014, 0xc008, 0xffff}};
OamAttr sMgMsgFiveCardGermanSprite0[5] = {{0x00f8, 0x41dc, 0xc000, 0x0000},
                                  {0x00f8, 0x41e9, 0xc002, 0x0000},
                                  {0x00f8, 0x41f7, 0xc004, 0x0000},
                                  {0x00f8, 0x4006, 0xc006, 0x0000},
                                  {0x00f8, 0x4014, 0xc008, 0xffff}};
OamAttr sMgMsgResultHiScoreItalianSprite0[6] = {
    {0x00f8, 0x41d7, 0xa000, 0x0000}, {0x00f8, 0x41e5, 0xa002, 0x0000},
    {0x00f8, 0x41f2, 0xa004, 0x0000}, {0x00f8, 0x4000, 0xa006, 0x0000},
    {0x00f8, 0x400f, 0xa008, 0x0000}, {0x00f8, 0x401d, 0xa00a, 0xffff}};
OamAttr sMgMsgNoPairGermanSprite0[6] = {
    {0x00f8, 0x41d8, 0xc000, 0x0000}, {0x00f8, 0x41e6, 0xc002, 0x0000},
    {0x00f8, 0x41ef, 0xc004, 0x0000}, {0x00f8, 0x41fd, 0xc006, 0x0000},
    {0x00f8, 0x400b, 0xc008, 0x0000}, {0x00f8, 0x4019, 0xc00a, 0xffff}};
OamAttr sMgMsgStartItalianSprite0[6] = {
    {0x00f0, 0x81b2, 0xa000, 0x0000}, {0x00f0, 0x81ca, 0xa004, 0x0000},
    {0x00f0, 0x81e3, 0xa008, 0x0000}, {0x00f0, 0x81fc, 0xa00c, 0x0000},
    {0x00f0, 0x8014, 0xa010, 0x0000}, {0x00f0, 0x8028, 0xa014, 0xffff}};
OamAttr sMgMsgYouWinFrenchSprite0[6] = {
    {0x00f0, 0x81a9, 0xa000, 0x0000}, {0x00f0, 0x81c7, 0xa004, 0x0000},
    {0x00f0, 0x81e4, 0xa008, 0x0000}, {0x00f0, 0x8002, 0xa00c, 0x0000},
    {0x00f0, 0x8021, 0xa010, 0x0000}, {0x00f0, 0x803d, 0xa014, 0xffff}};
OamAttr sMgMsgTooBadGermanSprite0[6] = {
    {0x00f0, 0x81a7, 0x9000, 0x0000}, {0x00f0, 0x81c5, 0x9004, 0x0000},
    {0x00f0, 0x81e2, 0x9008, 0x0000}, {0x00f0, 0x8000, 0x900c, 0x0000},
    {0x00f0, 0x801c, 0x9010, 0x0000}, {0x00f0, 0x803b, 0x9014, 0xffff}};
OamAttr sMgMsgYouWinEnglishSprite0[6] = {
    {0x00f0, 0x81a2, 0xa000, 0x0000}, {0x00f0, 0x81bc, 0xa004, 0x0000},
    {0x00f0, 0x81da, 0xa008, 0x0000}, {0x00f0, 0x8008, 0xa00c, 0x0000},
    {0x00f0, 0x8023, 0xa010, 0x0000}, {0x00f0, 0x803e, 0xa014, 0xffff}};
OamAttr sMgMsgTwoPairEnglishSprite0[6] = {
    {0x00f8, 0x41d2, 0xc000, 0x0000}, {0x00f8, 0x41ea, 0xc002, 0x0000},
    {0x00f8, 0x41f6, 0xc004, 0x0000}, {0x00f8, 0x4002, 0xc006, 0x0000},
    {0x00f8, 0x400d, 0xc008, 0x0000}, {0x00f8, 0x401c, 0xc00a, 0xffff}};
OamAttr sMgMsgGoalItalianSprite0[6] = {
    {0x00f0, 0x81ac, 0x8000, 0x0000}, {0x00f0, 0x81ca, 0x9004, 0x0000},
    {0x00f0, 0x81e8, 0xa008, 0x0000}, {0x00f0, 0x8000, 0xb00c, 0x0000},
    {0x00f0, 0x8019, 0xc010, 0x0000}, {0x00f0, 0x8033, 0x8014, 0xffff}};
OamAttr sMgMsgGiveUpSprite0[6] = {
    {0x00f8, 0x41d1, 0xa000, 0x0000}, {0x00f8, 0x41de, 0xa002, 0x0000},
    {0x00f8, 0x41ea, 0xa004, 0x0000}, {0x00f8, 0x41f9, 0xa006, 0x0000},
    {0x00f8, 0x400e, 0xa008, 0x0000}, {0x00f8, 0x401d, 0xa00a, 0xffff}};
OamAttr sMgMsgLevelFrenchSprite0[6] = {
    {0x00f8, 0x41d9, 0x8000, 0x0000}, {0x00f8, 0x41e7, 0x8002, 0x0000},
    {0x00f8, 0x41ef, 0x8004, 0x0000}, {0x00f8, 0x41fe, 0x8006, 0x0000},
    {0x00f8, 0x400d, 0x8008, 0x0000}, {0x00f8, 0x401b, 0x800a, 0xffff}};
OamAttr sMgMsgTooBadEnglishSprite0[6] = {
    {0x00f0, 0x81a1, 0x9000, 0x0000}, {0x00f0, 0x81ba, 0x9004, 0x0000},
    {0x00f0, 0x81d7, 0x9004, 0x0000}, {0x00f0, 0x8007, 0x9008, 0x0000},
    {0x00f0, 0x8022, 0x900c, 0x0000}, {0x00f0, 0x803d, 0x9010, 0xffff}};
OamAttr sMgMsgOnePairFrenchSprite0[6] = {
    {0x00f8, 0x41d6, 0xc000, 0x0000}, {0x00f8, 0x41ec, 0xc002, 0x0000},
    {0x00f8, 0x41f9, 0xc004, 0x0000}, {0x00f8, 0x4007, 0xc006, 0x0000},
    {0x00f8, 0x4010, 0xc008, 0x0000}, {0x00f8, 0x401e, 0xc00a, 0xffff}};
OamAttr sMgMsgOnePairItalianSprite0[6] = {
    {0x00f8, 0x41d8, 0xc000, 0x0000}, {0x00f8, 0x41e6, 0xc002, 0x0000},
    {0x00f8, 0x41f5, 0xc004, 0x0000}, {0x00f8, 0x4004, 0xc006, 0x0000},
    {0x00f8, 0x4013, 0xc008, 0x0000}, {0x00f8, 0x401b, 0xc00a, 0xffff}};
OamAttr sMgMsgOnePairSpanishSprite0[6] = {
    {0x00f8, 0x41d7, 0xc000, 0x0000}, {0x00f8, 0x41e4, 0xc002, 0x0000},
    {0x00f8, 0x41f2, 0xc004, 0x0000}, {0x00f8, 0x4000, 0xc006, 0x0000},
    {0x00f8, 0x400d, 0xc008, 0x0000}, {0x00f8, 0x401c, 0xc00a, 0xffff}};
OamAttr sMgMsgLevelClearItalianSprite0[6] = {
    {0x00f0, 0x81a6, 0x8000, 0x0000}, {0x00f0, 0x81c6, 0x9004, 0x0000},
    {0x00f0, 0x81e2, 0xa008, 0x0000}, {0x00f0, 0x81ff, 0xb00c, 0x0000},
    {0x00f0, 0x801d, 0xc010, 0x0000}, {0x00f0, 0x8036, 0x8014, 0xffff}};
OamAttr sMgMsgTwoPairGermanSprite0[6] = {
    {0x00f8, 0x41d2, 0xc000, 0x0000}, {0x00f8, 0x41ea, 0xc002, 0x0000},
    {0x00f8, 0x41f7, 0xc004, 0x0000}, {0x00f8, 0x4005, 0xc006, 0x0000},
    {0x00f8, 0x4013, 0xc008, 0x0000}, {0x00f8, 0x4021, 0xc00a, 0xffff}};
OamAttr sMgMsgThreeCardFrenchSprite0[6] = {
    {0x00f8, 0x41d7, 0xc000, 0x0000}, {0x00f8, 0x41e5, 0xc002, 0x0000},
    {0x00f8, 0x41f3, 0xc004, 0x0000}, {0x00f8, 0x4000, 0xc006, 0x0000},
    {0x00f8, 0x400e, 0xc008, 0x0000}, {0x00f8, 0x401c, 0xc00a, 0xffff}};
OamAttr sMgMsgFourCardSpanishSprite0[6] = {
    {0x00f8, 0x41d5, 0xc000, 0x0000}, {0x00f8, 0x41e4, 0xc002, 0x0000},
    {0x00f8, 0x41f3, 0xc004, 0x0000}, {0x00f8, 0x4003, 0xc006, 0x0000},
    {0x00f8, 0x4011, 0xc008, 0x0000}, {0x00f8, 0x401e, 0xc00a, 0xffff}};
OamAttr sMgMsgDrawItalianSprite0[6] = {
    {0x00f0, 0x81b0, 0xc000, 0x0000}, {0x00f0, 0x81c9, 0xc004, 0x0000},
    {0x00f0, 0x81e7, 0xc008, 0x0000}, {0x00f0, 0x81ff, 0xc00c, 0x0000},
    {0x00f0, 0x8017, 0xc010, 0x0000}, {0x00f0, 0x802f, 0xc014, 0xffff}};
OamAttr sMgMsgHiScoreItalianSprite0[6] = {
    {0x00f0, 0x81a5, 0x8000, 0x0000}, {0x00f0, 0x81c3, 0x9004, 0x0000},
    {0x00f0, 0x81e1, 0xa008, 0x0000}, {0x00f0, 0x81fe, 0xb00c, 0x0000},
    {0x00f0, 0x801d, 0xc010, 0x0000}, {0x00f0, 0x803a, 0x8014, 0xffff}};
OamAttr sMgMsgHiScoreSpanishSprite0[6] = {
    {0x00f0, 0x81a6, 0x8000, 0x0000}, {0x00f0, 0x81c4, 0x9004, 0x0000},
    {0x00f0, 0x81e0, 0xa008, 0x0000}, {0x00f0, 0x81fd, 0xb00c, 0x0000},
    {0x00f0, 0x801c, 0xc010, 0x0000}, {0x00f0, 0x8039, 0x8014, 0xffff}};
OamAttr sMgMsgEsperFrenchSprite0[6] = {
    {0x00f0, 0x81a6, 0x9000, 0x0000}, {0x00f0, 0x81c3, 0x9004, 0x0000},
    {0x00f0, 0x81e1, 0x9008, 0x0000}, {0x00f0, 0x81fe, 0x900c, 0x0000},
    {0x00f0, 0x801d, 0x9010, 0x0000}, {0x00f0, 0x803a, 0x9014, 0xffff}};
OamAttr sMgMsgResultHiScoreSpanishSprite0[7] = {
    {0x00f8, 0x41cf, 0xa000, 0x0000}, {0x00f8, 0x41dd, 0xa002, 0x0000},
    {0x00f8, 0x41ea, 0xa004, 0x0000}, {0x00f8, 0x41f8, 0xa006, 0x0000},
    {0x00f8, 0x4007, 0xa008, 0x0000}, {0x00f8, 0x4015, 0xa00a, 0x0000},
    {0x00f8, 0x4022, 0xa00c, 0xffff}};
OamAttr sMgMsgYouWinSpanishSprite0[7] = {
    {0x00f0, 0x8199, 0xa000, 0x0000}, {0x00f0, 0x81b5, 0xa004, 0x0000},
    {0x00f0, 0x81d2, 0xa008, 0x0000}, {0x00f0, 0x81ef, 0xa00c, 0x0000},
    {0x00f0, 0x800c, 0xa010, 0x0000}, {0x00f0, 0x802b, 0xa014, 0x0000},
    {0x00f0, 0x8048, 0xa018, 0xffff}};
OamAttr sMgMsgGoalFrenchSprite0[7] = {
    {0x00f0, 0x819c, 0x8000, 0x0000}, {0x00f0, 0x81ba, 0x9004, 0x0000},
    {0x00f0, 0x81d8, 0xa008, 0x0000}, {0x00f0, 0x81f0, 0xb00c, 0x0000},
    {0x00f0, 0x8009, 0xc010, 0x0000}, {0x00f0, 0x8027, 0x8014, 0x0000},
    {0x00f0, 0x8045, 0x9018, 0xffff}};
OamAttr sMgMsgPerfectFrenchSprite0[7] = {
    {0x00f0, 0x81a1, 0x8000, 0x0000}, {0x00f0, 0x81ba, 0x9004, 0x0000},
    {0x00f0, 0x81d8, 0xa008, 0x0000}, {0x00f0, 0x81f5, 0xb00c, 0x0000},
    {0x00f0, 0x800e, 0xc010, 0x0000}, {0x00f0, 0x8026, 0x8014, 0x0000},
    {0x00f0, 0x803e, 0x9018, 0xffff}};
OamAttr sMgMsgLikeEnglishSprite0[7] = {
    {0x00f0, 0x818a, 0xa000, 0x0000}, {0x00f0, 0x81a6, 0xa004, 0x0000},
    {0x00f0, 0x81c1, 0xa008, 0x0000}, {0x00f0, 0x81de, 0xa00c, 0x0000},
    {0x00f0, 0x81fb, 0xa010, 0x0000}, {0x00f0, 0x8031, 0xa014, 0x0000},
    {0x00f0, 0x804e, 0xa00c, 0xffff}};
OamAttr sMgMsgQuitFrenchSprite0[7] = {
    {0x00f8, 0x41d1, 0xc000, 0x0000}, {0x00f8, 0x41e1, 0xc002, 0x0000},
    {0x00f8, 0x41ef, 0xc004, 0x0000}, {0x00f8, 0x41f8, 0xc006, 0x0000},
    {0x00f8, 0x4006, 0xc008, 0x0000}, {0x00f8, 0x4014, 0xc00a, 0x0000},
    {0x00f8, 0x4021, 0xc00c, 0xffff}};
OamAttr sMgMsgTooBadItalianSprite0[7] = {
    {0x00f0, 0x819a, 0x9000, 0x0000}, {0x00f0, 0x81b8, 0x9004, 0x0000},
    {0x00f0, 0x81d6, 0x9008, 0x0000}, {0x00f0, 0x81f4, 0x900c, 0x0000},
    {0x00f0, 0x8010, 0x9010, 0x0000}, {0x00f0, 0x802d, 0x9014, 0x0000},
    {0x00f0, 0x8046, 0x9018, 0xffff}};
OamAttr sMgMsgPerfectEnglishSprite0[7] = {
    {0x00f0, 0x819a, 0x8000, 0x0000}, {0x00f0, 0x81b7, 0x9004, 0x0000},
    {0x00f0, 0x81d4, 0xa008, 0x0000}, {0x00f0, 0x81f0, 0xb00c, 0x0000},
    {0x00f0, 0x800d, 0xc010, 0x0000}, {0x00f0, 0x802a, 0x8014, 0x0000},
    {0x00f0, 0x8046, 0x9018, 0xffff}};
OamAttr sMgMsgQuitGermanSprite0[7] = {
    {0x00f8, 0x41d1, 0xc000, 0x0000}, {0x00f8, 0x41df, 0xc002, 0x0000},
    {0x00f8, 0x41ec, 0xc004, 0x0000}, {0x00f8, 0x41f9, 0xc006, 0x0000},
    {0x00f8, 0x4007, 0xc008, 0x0000}, {0x00f8, 0x4015, 0xc00a, 0x0000},
    {0x00f8, 0x4022, 0xc00c, 0xffff}};
OamAttr sMgMsgLevelItalianSprite0[7] = {
    {0x00f8, 0x41d1, 0x8000, 0x0000}, {0x00f8, 0x41df, 0x8002, 0x0000},
    {0x00f8, 0x41e7, 0x8004, 0x0000}, {0x00f8, 0x41f6, 0x8006, 0x0000},
    {0x00f8, 0x4005, 0x8008, 0x0000}, {0x00f8, 0x4013, 0x800a, 0x0000},
    {0x00f8, 0x4021, 0x800c, 0xffff}};
OamAttr sMgMsgLevelClearFrenchSprite0[7] = {
    {0x00f0, 0x819a, 0x8000, 0x0000}, {0x00f0, 0x81b7, 0x9004, 0x0000},
    {0x00f0, 0x81d7, 0xa008, 0x0000}, {0x00f0, 0x81f5, 0xb00c, 0x0000},
    {0x00f0, 0x800e, 0xc010, 0x0000}, {0x00f0, 0x8026, 0x8014, 0x0000},
    {0x00f0, 0x8043, 0x9018, 0xffff}};
OamAttr sMgMsgTwoPairFrenchSprite0[7] = {
    {0x00f8, 0x41cf, 0xc000, 0x0000}, {0x00f8, 0x41e5, 0xc002, 0x0000},
    {0x00f8, 0x41f2, 0xc004, 0x0000}, {0x00f8, 0x4000, 0xc006, 0x0000},
    {0x00f8, 0x4009, 0xc008, 0x0000}, {0x00f8, 0x4017, 0xc00a, 0x0000},
    {0x00f8, 0x4024, 0xc00c, 0xffff}};
OamAttr sMgMsgRetryFrenchSprite0[7] = {
    {0x00f8, 0x41d0, 0xc000, 0x0000}, {0x00f8, 0x41de, 0xc002, 0x0000},
    {0x00f8, 0x41eb, 0xc004, 0x0000}, {0x00f8, 0x41fa, 0xc006, 0x0000},
    {0x00f8, 0x4009, 0xc008, 0x0000}, {0x00f8, 0x4017, 0xc00a, 0x0000},
    {0x00f8, 0x4024, 0xc00c, 0xffff}};
OamAttr sMgMsgThreeCardItalianSprite0[7] = {
    {0x00f8, 0x41cd, 0xc000, 0x0000}, {0x00f8, 0x41e4, 0xc002, 0x0000},
    {0x00f8, 0x41f2, 0xc004, 0x0000}, {0x00f8, 0x4001, 0xc006, 0x0000},
    {0x00f8, 0x400f, 0xc008, 0x0000}, {0x00f8, 0x401d, 0xc00a, 0x0000},
    {0x00f8, 0x402b, 0xc00c, 0xffff}};
OamAttr sMgMsgRetryGermanSprite0[7] = {
    {0x00f8, 0x41ce, 0xc000, 0x0000}, {0x00f8, 0x41dc, 0xc002, 0x0000},
    {0x00f8, 0x41eb, 0xc004, 0x0000}, {0x00f8, 0x41f9, 0xc006, 0x0000},
    {0x00f8, 0x4006, 0xc008, 0x0000}, {0x00f8, 0x4016, 0xc00a, 0x0000},
    {0x00f8, 0x4024, 0xc00c, 0xffff}};
OamAttr sMgMsgFourCardItalianSprite0[7] = {
    {0x00f8, 0x41cd, 0xc000, 0x0000}, {0x00f8, 0x41e4, 0xc002, 0x0000},
    {0x00f8, 0x41f2, 0xc004, 0x0000}, {0x00f8, 0x4001, 0xc006, 0x0000},
    {0x00f8, 0x400f, 0xc008, 0x0000}, {0x00f8, 0x401d, 0xc00a, 0x0000},
    {0x00f8, 0x402b, 0xc00c, 0xffff}};
OamAttr sMgMsgRetryItalianSprite0[7] = {
    {0x00f8, 0x41d3, 0xc000, 0x0000}, {0x00f8, 0x41e1, 0xc002, 0x0000},
    {0x00f8, 0x41ea, 0xc004, 0x0000}, {0x00f8, 0x41f9, 0xc006, 0x0000},
    {0x00f8, 0x4002, 0xc008, 0x0000}, {0x00f8, 0x4011, 0xc00a, 0x0000},
    {0x00f8, 0x401f, 0xc00c, 0xffff}};
OamAttr sMgMsgDrawFrenchSprite0[7] = {
    {0x00f0, 0x819c, 0xc000, 0x0000}, {0x00f0, 0x81b9, 0xc004, 0x0000},
    {0x00f0, 0x81d7, 0xc008, 0x0000}, {0x00f0, 0x81f5, 0xc00c, 0x0000},
    {0x00f0, 0x800d, 0xc010, 0x0000}, {0x00f0, 0x8025, 0xc014, 0x0000},
    {0x00f0, 0x8044, 0xc018, 0xffff}};
OamAttr sMgMsgFiveCardItalianSprite0[7] = {
    {0x00f8, 0x41cd, 0xc000, 0x0000}, {0x00f8, 0x41e4, 0xc002, 0x0000},
    {0x00f8, 0x41f2, 0xc004, 0x0000}, {0x00f8, 0x4001, 0xc006, 0x0000},
    {0x00f8, 0x400f, 0xc008, 0x0000}, {0x00f8, 0x401d, 0xc00a, 0x0000},
    {0x00f8, 0x402b, 0xc00c, 0xffff}};
OamAttr sMgMsgDrawSpanishSprite0[7] = {
    {0x00f0, 0x8196, 0xc000, 0x0000}, {0x00f0, 0x81ae, 0xc004, 0x0000},
    {0x00f0, 0x81cd, 0xc008, 0x0000}, {0x00f0, 0x81ea, 0xc00c, 0x0000},
    {0x00f0, 0x8008, 0xc010, 0x0000}, {0x00f0, 0x8026, 0xc014, 0x0000},
    {0x00f0, 0x8044, 0xc018, 0xffff}};
OamAttr sMgMsgFiveCardSpanishSprite0[7] = {
    {0x00f8, 0x41cf, 0xc000, 0x0000}, {0x00f8, 0x41dd, 0xc002, 0x0000},
    {0x00f8, 0x41ea, 0xc004, 0x0000}, {0x00f8, 0x41f9, 0xc006, 0x0000},
    {0x00f8, 0x4008, 0xc008, 0x0000}, {0x00f8, 0x4018, 0xc00c, 0x0000},
    {0x00f8, 0x4025, 0xc00e, 0xffff}};
OamAttr sMgMsgRetrySpanishSprite0[7] = {
    {0x00f8, 0x41ca, 0xc000, 0x0000}, {0x00f8, 0x41d9, 0xc002, 0x0000},
    {0x00f8, 0x41e7, 0xc004, 0x0000}, {0x00f8, 0x41f5, 0xc006, 0x0000},
    {0x00f8, 0x400b, 0xc008, 0x0000}, {0x00f8, 0x401b, 0xc00a, 0x0000},
    {0x00f8, 0x4028, 0xc00c, 0xffff}};
OamAttr sMgMsgTooBadFrenchSprite0[7] = {
    {0x00f0, 0x8195, 0x9000, 0x0000}, {0x00f0, 0x81b3, 0x9004, 0x0000},
    {0x00f0, 0x81d1, 0x9008, 0x0000}, {0x00f0, 0x81f0, 0x900c, 0x0000},
    {0x00f0, 0x800f, 0x9010, 0x0000}, {0x00f0, 0x802c, 0x9014, 0x0000},
    {0x00f0, 0x804b, 0x9018, 0xffff}};
OamAttr sMgMsgStartGermanSprite0[8] = {
    {0x00f0, 0x818c, 0xa000, 0x0000}, {0x00f0, 0x81aa, 0xa004, 0x0000},
    {0x00f0, 0x81c7, 0xa008, 0x0000}, {0x00f0, 0x81e0, 0xa00c, 0x0000},
    {0x00f0, 0x81f8, 0xa010, 0x0000}, {0x00f0, 0x8016, 0xa014, 0x0000},
    {0x00f0, 0x8035, 0xa018, 0x0000}, {0x00f0, 0x8052, 0xa01c, 0xffff}};
OamAttr sMgMsgStartSpanishSprite0[8] = {
    {0x00f0, 0x8187, 0xa000, 0x0000}, {0x00f0, 0x81a4, 0xa004, 0x0000},
    {0x00f0, 0x81c2, 0xa008, 0x0000}, {0x00f0, 0x81e0, 0xa00c, 0x0000},
    {0x00f0, 0x81fd, 0xa010, 0x0000}, {0x00f0, 0x801d, 0xa014, 0x0000},
    {0x00f0, 0x803b, 0xa018, 0x0000}, {0x00f0, 0x8059, 0xa01c, 0xffff}};
OamAttr sMgMsgYouWinItalianSprite0[8] = {
    {0x00f0, 0x818c, 0xa000, 0x0000}, {0x00f0, 0x81aa, 0xa004, 0x0000},
    {0x00f0, 0x81c2, 0xa008, 0x0000}, {0x00f0, 0x81ea, 0xa00c, 0x0000},
    {0x00f0, 0x8002, 0xa010, 0x0000}, {0x00f0, 0x801a, 0xa014, 0x0000},
    {0x00f0, 0x8038, 0xa018, 0x0000}, {0x00f0, 0x8051, 0xa01c, 0xffff}};
OamAttr sMgMsgThreeCardEnglishSprite0[8] = {
    {0x00f8, 0x400c, 0xc008, 0x0000}, {0x00f8, 0x41b8, 0xc000, 0x0000},
    {0x00f8, 0x41d0, 0xc002, 0x0000}, {0x00f8, 0x41de, 0xc004, 0x0000},
    {0x00f8, 0x41f4, 0xc006, 0x0000}, {0x00f8, 0x4018, 0xc00a, 0x0000},
    {0x00f8, 0x4023, 0xc00c, 0x0000}, {0x00f8, 0x4031, 0xc00e, 0xffff}};
OamAttr sMgMsgFourCardEnglishSprite0[8] = {
    {0x00f8, 0x41b8, 0xc000, 0x0000}, {0x00f8, 0x41d0, 0xc002, 0x0000},
    {0x00f8, 0x41de, 0xc004, 0x0000}, {0x00f8, 0x41f4, 0xc006, 0x0000},
    {0x00f8, 0x400c, 0xc008, 0x0000}, {0x00f8, 0x4018, 0xc00a, 0x0000},
    {0x00f8, 0x4023, 0xc00c, 0x0000}, {0x00f8, 0x4031, 0xc00e, 0xffff}};
OamAttr sMgMsgPerfectGermanSprite0[8] = {
    {0x00f0, 0x818f, 0x8000, 0x0000}, {0x00f0, 0x81ab, 0x9004, 0x0000},
    {0x00f0, 0x81cb, 0xa008, 0x0000}, {0x00f0, 0x81e8, 0xb00c, 0x0000},
    {0x00f0, 0x8004, 0xc010, 0x0000}, {0x00f0, 0x8023, 0x8014, 0x0000},
    {0x00f0, 0x8041, 0x9018, 0x0000}, {0x00f0, 0x8059, 0xa01c, 0xffff}};
OamAttr sMgMsgPerfectItalianSprite0[8] = {
    {0x00f0, 0x818a, 0x8000, 0x0000}, {0x00f0, 0x81a6, 0x9004, 0x0000},
    {0x00f0, 0x81c6, 0xa008, 0x0000}, {0x00f0, 0x81e3, 0xb00c, 0x0000},
    {0x00f0, 0x81ff, 0xc010, 0x0000}, {0x00f0, 0x801e, 0x8014, 0x0000},
    {0x00f0, 0x803c, 0x9018, 0x0000}, {0x00f0, 0x8055, 0xa01c, 0xffff}};
OamAttr sMgMsgPerfectSpanishSprite0[8] = {
    {0x00f0, 0x818b, 0x8000, 0x0000}, {0x00f0, 0x81a7, 0x9004, 0x0000},
    {0x00f0, 0x81c7, 0xa008, 0x0000}, {0x00f0, 0x81e4, 0xb00c, 0x0000},
    {0x00f0, 0x8000, 0xc010, 0x0000}, {0x00f0, 0x8020, 0x8014, 0x0000},
    {0x00f0, 0x803d, 0x9018, 0x0000}, {0x00f0, 0x8056, 0xa01c, 0xffff}};
OamAttr sMgMsgSuperEsperEnglishSprite0[8] = {
    {0x00f0, 0x8196, 0x9000, 0x0000}, {0x00f0, 0x81b3, 0x9004, 0x0000},
    {0x00f0, 0x81d1, 0x9008, 0x0000}, {0x00f0, 0x81ee, 0x900c, 0x0000},
    {0x00f0, 0x800a, 0x9010, 0x0000}, {0x00f0, 0x8022, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00ef, 0x8050, 0x9018, 0xffff}};
OamAttr sMgMsgTimeOverEnglishSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x819f, 0x9004, 0x0000},
    {0x00f0, 0x81b4, 0x9008, 0x0000}, {0x00f0, 0x81cf, 0x900c, 0x0000},
    {0x00f0, 0x81f7, 0x9004, 0x0000}, {0x00f0, 0x800f, 0x9010, 0x0000},
    {0x00f0, 0x8038, 0x9014, 0x0000}, {0x00f0, 0x8054, 0x9018, 0xffff}};
OamAttr sMgMsgThreeCardGermanSprite0[8] = {
    {0x00f8, 0x41c5, 0xc000, 0x0000}, {0x00f8, 0x41de, 0xc002, 0x0000},
    {0x00f8, 0x41ed, 0xc004, 0x0000}, {0x00f8, 0x41fb, 0xc006, 0x0000},
    {0x00f8, 0x4004, 0xc008, 0x0000}, {0x00f8, 0x4011, 0xc00a, 0x0000},
    {0x00f8, 0x401f, 0xc00c, 0x0000}, {0x00f8, 0x402d, 0xc00e, 0xffff}};
OamAttr sMgMsgFourCardGermanSprite0[8] = {
    {0x00f8, 0x41c5, 0xc000, 0x0000}, {0x00f8, 0x41de, 0xc002, 0x0000},
    {0x00f8, 0x41ed, 0xc004, 0x0000}, {0x00f8, 0x41fb, 0xc006, 0x0000},
    {0x00f8, 0x4004, 0xc008, 0x0000}, {0x00f8, 0x4011, 0xc00a, 0x0000},
    {0x00f8, 0x401f, 0xc00c, 0x0000}, {0x00f8, 0x402d, 0xc00e, 0xffff}};
OamAttr sMgMsgTimeOverSpanishSprite0[8] = {
    {0x00f0, 0x8190, 0x9000, 0x0000}, {0x00f0, 0x81ab, 0x9004, 0x0000},
    {0x00f0, 0x81c4, 0x9008, 0x0000}, {0x00f0, 0x81dd, 0x900c, 0x0000},
    {0x00f0, 0x81f9, 0x9010, 0x0000}, {0x00f0, 0x8015, 0x9014, 0x0000},
    {0x00f0, 0x8032, 0x9018, 0x0000}, {0x00f0, 0x804f, 0x901c, 0xffff}};
OamAttr sMgMsgGameOverFrenchSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x81a3, 0x9004, 0x0000},
    {0x00f0, 0x81bd, 0x9008, 0x0000}, {0x00f0, 0x81d6, 0x900c, 0x0000},
    {0x00f0, 0x8007, 0x9010, 0x0000}, {0x00f0, 0x8021, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00f0, 0x8058, 0x9018, 0xffff}};
OamAttr sMgMsgGameOverGermanSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x81a3, 0x9004, 0x0000},
    {0x00f0, 0x81bd, 0x9008, 0x0000}, {0x00f0, 0x81d6, 0x900c, 0x0000},
    {0x00f0, 0x8007, 0x9010, 0x0000}, {0x00f0, 0x8021, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00f0, 0x8058, 0x9018, 0xffff}};
OamAttr sMgMsgGameOverItalianSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x81a3, 0x9004, 0x0000},
    {0x00f0, 0x81bd, 0x9008, 0x0000}, {0x00f0, 0x81d6, 0x900c, 0x0000},
    {0x00f0, 0x8007, 0x9010, 0x0000}, {0x00f0, 0x8021, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00f0, 0x8058, 0x9018, 0xffff}};
OamAttr sMgMsgGameOverSpanishSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x81a3, 0x9004, 0x0000},
    {0x00f0, 0x81bd, 0x9008, 0x0000}, {0x00f0, 0x81d6, 0x900c, 0x0000},
    {0x00f0, 0x8007, 0x9010, 0x0000}, {0x00f0, 0x8021, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00f0, 0x8058, 0x9018, 0xffff}};
OamAttr sMgMsgGameOverEnglishSprite0[8] = {
    {0x00f0, 0x8187, 0x9000, 0x0000}, {0x00f0, 0x81a3, 0x9004, 0x0000},
    {0x00f0, 0x81bd, 0x9008, 0x0000}, {0x00f0, 0x81d6, 0x900c, 0x0000},
    {0x00f0, 0x8007, 0x9010, 0x0000}, {0x00f0, 0x8021, 0x9014, 0x0000},
    {0x00f0, 0x803a, 0x900c, 0x0000}, {0x00f0, 0x8058, 0x9018, 0xffff}};
OamAttr sMgMsgResultHiScoreGermanSprite0[9] = {
    {0x00f8, 0x41c1, 0xa000, 0x0000}, {0x00f8, 0x41cd, 0xa002, 0x0000},
    {0x00f8, 0x41d9, 0xa004, 0x0000}, {0x00f8, 0x41e7, 0xa000, 0x0000},
    {0x00f8, 0x41f6, 0xa006, 0x0000}, {0x00f8, 0x4004, 0xa008, 0x0000},
    {0x00f8, 0x4013, 0xa00a, 0x0000}, {0x00f8, 0x4021, 0xa00c, 0x0000},
    {0x00f8, 0x402f, 0xa00e, 0xffff}};
OamAttr sMgMsgResultHiScoreEnglishSprite0[9] = {
    {0x00f8, 0x41be, 0xa000, 0x0000}, {0x00f8, 0x41ca, 0xa002, 0x0000},
    {0x00f8, 0x41d6, 0xa004, 0x0000}, {0x00f8, 0x41e4, 0xa000, 0x0000},
    {0x00f8, 0x41fe, 0xa006, 0x0000}, {0x00f8, 0x400c, 0xa008, 0x0000},
    {0x00f8, 0x401b, 0xa00a, 0x0000}, {0x00f8, 0x4029, 0xa00c, 0x0000},
    {0x00f8, 0x4037, 0xa00e, 0xffff}};
OamAttr sMgMsgStartFrenchSprite0[9] = {
    {0x00f0, 0x81a6, 0xa000, 0x0000}, {0x00f0, 0x81b8, 0xa004, 0x0000},
    {0x00f0, 0x81ca, 0xa008, 0x0000}, {0x00f0, 0x81df, 0xa008, 0x0000},
    {0x00f0, 0x81f3, 0xa014, 0x0000}, {0x00f0, 0x8005, 0xa00c, 0x0000},
    {0x00f0, 0x8016, 0xa010, 0x0000}, {0x00f0, 0x8027, 0xa014, 0x0000},
    {0x00f0, 0x8039, 0xa018, 0xffff}};
OamAttr sMgMsgFullHouseGermanSprite0[9] = {
    {0x00f8, 0x41bb, 0xc000, 0x0000}, {0x00f8, 0x41c9, 0xc002, 0x0000},
    {0x00f8, 0x41d7, 0xc004, 0x0000}, {0x00f8, 0x41e5, 0xc006, 0x0000},
    {0x00f8, 0x41fe, 0xc008, 0x0000}, {0x00f8, 0x400d, 0xc00a, 0x0000},
    {0x00f8, 0x401b, 0xc00c, 0x0000}, {0x00f8, 0x402a, 0xc00e, 0x0000},
    {0x00f8, 0x4038, 0xc010, 0xffff}};
OamAttr sMgMsgSuperEsperSpanishSprite0[9] = {
    {0x00f0, 0x818d, 0x9000, 0x0000}, {0x00f0, 0x81ac, 0x9004, 0x0000},
    {0x00f0, 0x81c5, 0x9008, 0x0000}, {0x80f0, 0x81e4, 0x900c, 0x0000},
    {0x00f0, 0x81f0, 0x900e, 0x0000}, {0x80f0, 0x800d, 0x900c, 0x0000},
    {0x00f0, 0x801a, 0x9012, 0x0000}, {0x00f0, 0x8035, 0x9016, 0x0000},
    {0x00f0, 0x8055, 0x901a, 0xffff}};
OamAttr sMgMsgFullHouseEnglishSprite0[9] = {
    {0x00f8, 0x41bb, 0xc000, 0x0000}, {0x00f8, 0x41c9, 0xc002, 0x0000},
    {0x00f8, 0x41d7, 0xc004, 0x0000}, {0x00f8, 0x41e5, 0xc006, 0x0000},
    {0x00f8, 0x41fe, 0xc008, 0x0000}, {0x00f8, 0x400d, 0xc00a, 0x0000},
    {0x00f8, 0x401b, 0xc00c, 0x0000}, {0x00f8, 0x402a, 0xc00e, 0x0000},
    {0x00f8, 0x4038, 0xc010, 0xffff}};
OamAttr sMgMsgRetryEnglishSprite0[9] = {
    {0x00f8, 0x41c8, 0xc000, 0x0000}, {0x00f8, 0x41d2, 0xc002, 0x0000},
    {0x00f8, 0x41dd, 0xc004, 0x0000}, {0x00f8, 0x41ea, 0xc006, 0x0000},
    {0x00f8, 0x41fc, 0xc008, 0x0000}, {0x00f8, 0x4009, 0xc00a, 0x0000},
    {0x00f8, 0x4015, 0xc008, 0x0000}, {0x00f8, 0x401f, 0xc00c, 0x0000},
    {0x00f8, 0x4029, 0xc00e, 0xffff}};
OamAttr sMgMsgLevelClearGermanSprite0[9] = {
    {0x00f0, 0x81a9, 0x8000, 0x0000}, {0x00f0, 0x81be, 0x9004, 0x0000},
    {0x00f0, 0x81cd, 0xa008, 0x0000}, {0x00f0, 0x81df, 0xb00c, 0x0000},
    {0x00f0, 0x81f2, 0xc010, 0x0000}, {0x00f0, 0x8003, 0x8014, 0x0000},
    {0x00f0, 0x801b, 0x9018, 0x0000}, {0x00f0, 0x802f, 0xa018, 0x0000},
    {0x00f0, 0x8040, 0xb01c, 0xffff}};
OamAttr sMgMsgHiScoreGermanSprite0[9] = {
    {0x00f0, 0x8188, 0x8000, 0x0000}, {0x00f0, 0x819f, 0x9004, 0x0000},
    {0x00f0, 0x81b4, 0xa008, 0x0000}, {0x00f0, 0x81ce, 0xb000, 0x0000},
    {0x00f0, 0x81ea, 0xc00c, 0x0000}, {0x00f0, 0x8005, 0x9010, 0x0000},
    {0x00f0, 0x801f, 0xa014, 0x0000}, {0x00f0, 0x803b, 0xb018, 0x0000},
    {0x00f0, 0x8055, 0xc01c, 0xffff}};
OamAttr sMgMsgHiScoreEnglishSprite0[9] = {
    {0x00f0, 0x8181, 0x8000, 0x0000}, {0x00f0, 0x8198, 0x9004, 0x0000},
    {0x00f0, 0x81ad, 0xa008, 0x0000}, {0x00f0, 0x81c8, 0xb000, 0x0000},
    {0x00f0, 0x81f2, 0xc00c, 0x0000}, {0x00f0, 0x800d, 0x9010, 0x0000},
    {0x00f0, 0x8027, 0xa014, 0x0000}, {0x00f0, 0x8043, 0xb018, 0x0000},
    {0x00f0, 0x805d, 0xc01c, 0xffff}};
OamAttr sMgMsgEsperSpanishSprite0[10] = {
    {0x00f0, 0x819e, 0x9000, 0x0000}, {0x00f0, 0x81b7, 0x9004, 0x0000},
    {0x00f0, 0x81c9, 0x9008, 0x0000}, {0x80f0, 0x81e2, 0x900c, 0x0000},
    {0x00f0, 0x81e9, 0x900e, 0x0000}, {0x00f0, 0x81fa, 0x9012, 0x0000},
    {0x00f0, 0x800c, 0x9008, 0x0000}, {0x00f0, 0x801d, 0x9016, 0x0000},
    {0x80f0, 0x8035, 0x901a, 0x0000}, {0x00f0, 0x8042, 0x901c, 0xffff}};
OamAttr sMgMsgDislikeEnglishSprite0[10] = {
    {0x00f0, 0x8180, 0x9000, 0x0000}, {0x00f0, 0x8194, 0x9004, 0x0000},
    {0x00f0, 0x81a9, 0x9008, 0x0000}, {0x00f0, 0x81c1, 0x900c, 0x0000},
    {0x00f0, 0x81d7, 0x9010, 0x0000}, {0x00f0, 0x81fb, 0x9014, 0x0000},
    {0x00f0, 0x8011, 0x900c, 0x0000}, {0x00f0, 0x8034, 0x9018, 0x0000},
    {0x00f0, 0x8049, 0x9004, 0x0000}, {0x00f0, 0x8060, 0x901c, 0xffff}};
OamAttr sMgMsgTooBadSpanishSprite0[10] = {
    {0x00f0, 0x819a, 0x9000, 0x0000}, {0x00f0, 0x81ae, 0x9004, 0x0000},
    {0x00f0, 0x81c0, 0x9008, 0x0000}, {0x00f0, 0x81cf, 0x9004, 0x0000},
    {0x00f0, 0x81f2, 0x900c, 0x0000}, {0x00f0, 0x8005, 0x9010, 0x0000},
    {0x00f0, 0x8016, 0x9014, 0x0000}, {0x00f0, 0x8027, 0x9018, 0x0000},
    {0x00f0, 0x8037, 0x901c, 0x0000}, {0x00f0, 0x8049, 0x9014, 0xffff}};
OamAttr sMgMsgEsperGermanSprite0[11] = {
    {0x00f0, 0x819a, 0x9000, 0x0000}, {0x80f0, 0x81b2, 0x9004, 0x0000},
    {0x00f0, 0x81ba, 0x9006, 0x0000}, {0x80f0, 0x81d3, 0x900a, 0x0000},
    {0x80f0, 0x81e3, 0x900c, 0x0000}, {0x00f0, 0x81fb, 0x9000, 0x0000},
    {0x80f0, 0x8013, 0x900e, 0x0000}, {0x80f0, 0x8020, 0x9010, 0x0000},
    {0x00f0, 0x8028, 0x9012, 0x0000}, {0x00f0, 0x8038, 0x9016, 0x0000},
    {0x80f0, 0x8050, 0x901a, 0xffff}};
OamAttr sMgMsgEsperItalianSprite0[11] = {
    {0x80f0, 0x81a5, 0x9000, 0x0000}, {0x80f0, 0x81b3, 0x9002, 0x0000},
    {0x80f0, 0x81c1, 0x9004, 0x0000}, {0x80f0, 0x81dc, 0x9006, 0x0000},
    {0x80f0, 0x81ea, 0x9008, 0x0000}, {0x00f0, 0x81f1, 0x900a, 0x0000},
    {0x00f0, 0x8001, 0x900e, 0x0000}, {0x00f0, 0x8012, 0x9012, 0x0000},
    {0x80f0, 0x802b, 0x9016, 0x0000}, {0x00f0, 0x8034, 0x9018, 0x0000},
    {0x80f0, 0x804e, 0x901c, 0xffff}};
OamAttr sMgMsgNoPairItalianSprite0[11] = {
    {0x00f8, 0x41ae, 0xc000, 0x0000}, {0x00f8, 0x41bc, 0xc002, 0x0000},
    {0x00f8, 0x41d4, 0xc004, 0x0000}, {0x00f8, 0x41e2, 0xc006, 0x0000},
    {0x00f8, 0x41ef, 0xc008, 0x0000}, {0x00f8, 0x4007, 0xc00a, 0x0000},
    {0x00f8, 0x4015, 0xc00c, 0x0000}, {0x00f8, 0x401e, 0xc00e, 0x0000},
    {0x00f8, 0x402b, 0xc010, 0x0000}, {0x00f8, 0x4039, 0xc012, 0x0000},
    {0x00f8, 0x4047, 0xc014, 0xffff}};
OamAttr sMgMsgSuperEsperItalianSprite0[11] = {
    {0x00f0, 0x8195, 0x9000, 0x0000}, {0x00f0, 0x81a7, 0x9004, 0x0000},
    {0x80f0, 0x81c0, 0x9008, 0x0000}, {0x80f0, 0x81d7, 0x9008, 0x0000},
    {0x00f0, 0x81e7, 0x900a, 0x0000}, {0x00f0, 0x81fc, 0x900e, 0x0000},
    {0x00f0, 0x800d, 0x9012, 0x0000}, {0x00f0, 0x801d, 0x9016, 0x0000},
    {0x00f0, 0x8030, 0x901a, 0x0000}, {0x80f0, 0x805b, 0x901e, 0x0000},
    {0x80f0, 0x8046, 0x9008, 0xffff}};
OamAttr sMgMsgTimeOverFrenchSprite0[11] = {
    {0x00f0, 0x8196, 0x9000, 0x0000}, {0x80f0, 0x81af, 0x9004, 0x0000},
    {0x00f0, 0x81b8, 0x9006, 0x0000}, {0x00f0, 0x81cb, 0x900a, 0x0000},
    {0x00f0, 0x81dc, 0x900e, 0x0000}, {0x80f0, 0x8002, 0x9004, 0x0000},
    {0x00f0, 0x800a, 0x9012, 0x0000}, {0x00f0, 0x801c, 0x9016, 0x0000},
    {0x00f0, 0x802e, 0x901a, 0x0000}, {0x80f0, 0x8046, 0x901e, 0x0000},
    {0x80f0, 0x8055, 0x9004, 0xffff}};
OamAttr sMgMsgWhereGermanSprite0[11] = {
    {0x00f8, 0x41a8, 0xa000, 0x0000}, {0x00f8, 0x41b9, 0xa002, 0x0000},
    {0x00f8, 0x41cf, 0xa004, 0x0000}, {0x00f8, 0x41db, 0xa006, 0x0000},
    {0x00f8, 0x41eb, 0xa008, 0x0000}, {0x00f8, 0x4002, 0xa00a, 0x0000},
    {0x00f8, 0x4010, 0xa00c, 0x0000}, {0x00f8, 0x401f, 0xa00e, 0x0000},
    {0x00f8, 0x402d, 0xa010, 0x0000}, {0x00f8, 0x403d, 0xa012, 0x0000},
    {0x00f8, 0x4048, 0xa014, 0xffff}};
OamAttr sMgMsgTwoPairSpanishSprite0[11] = {
    {0x00f8, 0x41ae, 0xc000, 0x0000}, {0x00f8, 0x41bc, 0xc002, 0x0000},
    {0x00f8, 0x41cb, 0xc004, 0x0000}, {0x00f8, 0x41d9, 0xc006, 0x0000},
    {0x00f8, 0x41e7, 0xc008, 0x0000}, {0x00f8, 0x41ff, 0xc00a, 0x0000},
    {0x00f8, 0x400c, 0xc00c, 0x0000}, {0x00f8, 0x401a, 0xc00e, 0x0000},
    {0x00f8, 0x4028, 0xc010, 0x0000}, {0x00f8, 0x4035, 0xc012, 0x0000},
    {0x00f8, 0x4044, 0xc014, 0xffff}};
OamAttr sMgMsgWhereItalianSprite0[11] = {
    {0x00f8, 0x41b0, 0xa000, 0x0000}, {0x00f8, 0x41bd, 0xa002, 0x0000},
    {0x00f8, 0x41cd, 0xa004, 0x0000}, {0x00f8, 0x41dd, 0xa006, 0x0000},
    {0x00f8, 0x41e3, 0xa008, 0x0000}, {0x00f8, 0x41fc, 0xa00a, 0x0000},
    {0x00f8, 0x400a, 0xa00c, 0x0000}, {0x00f8, 0x4019, 0xa00e, 0x0000},
    {0x00f8, 0x4027, 0xa010, 0x0000}, {0x00f8, 0x4037, 0xa012, 0x0000},
    {0x00f8, 0x4042, 0xa014, 0xffff}};
OamAttr sMgMsgSuperEsperFrenchSprite0[11] = {
    {0x00f0, 0x819f, 0x9000, 0x0000}, {0x00f0, 0x81b2, 0x9004, 0x0000},
    {0x00f0, 0x81c4, 0x9008, 0x0000}, {0x80f0, 0x81dc, 0x900c, 0x0000},
    {0x00f0, 0x81e5, 0x900e, 0x0000}, {0x00f0, 0x81f6, 0x9012, 0x0000},
    {0x00f0, 0x8007, 0x9004, 0x0000}, {0x00f0, 0x8019, 0x9008, 0x0000},
    {0x00f0, 0x8028, 0x9016, 0x0000}, {0x80f0, 0x803e, 0x901a, 0x0000},
    {0x80f0, 0x804e, 0x901c, 0xffff}};
OamAttr sMgMsgWhereFrenchSprite0[11] = {
    {0x00f8, 0x41a8, 0xa000, 0x0000}, {0x00f8, 0x41b7, 0xa002, 0x0000},
    {0x00f8, 0x41cf, 0xa004, 0x0000}, {0x00f8, 0x41db, 0xa006, 0x0000},
    {0x00f8, 0x41eb, 0xa008, 0x0000}, {0x00f8, 0x4002, 0xa00a, 0x0000},
    {0x00f8, 0x4010, 0xa00c, 0x0000}, {0x00f8, 0x401f, 0xa00e, 0x0000},
    {0x00f8, 0x402d, 0xa010, 0x0000}, {0x00f8, 0x403d, 0xa012, 0x0000},
    {0x00f8, 0x4048, 0xa014, 0xffff}};
OamAttr sMgMsgTwoPairItalianSprite0[12] = {
    {0x00f8, 0x41aa, 0xc000, 0x0000}, {0x00f8, 0x41b8, 0xc002, 0x0000},
    {0x00f8, 0x41c7, 0xc004, 0x0000}, {0x00f8, 0x41d6, 0xc006, 0x0000},
    {0x00f8, 0x41e5, 0xc008, 0x0000}, {0x00f8, 0x41ed, 0xc00a, 0x0000},
    {0x00f8, 0x4006, 0xc00c, 0x0000}, {0x00f8, 0x4014, 0xc00e, 0x0000},
    {0x00f8, 0x4023, 0xc010, 0x0000}, {0x00f8, 0x4032, 0xc012, 0x0000},
    {0x00f8, 0x4041, 0xc014, 0x0000}, {0x00f8, 0x4049, 0xc016, 0xffff}};
OamAttr sMgMsgTimeOverItalianSprite0[12] = {
    {0x00f0, 0x8192, 0x9000, 0x0000}, {0x80f0, 0x81ab, 0x9004, 0x0000},
    {0x00f0, 0x81b3, 0x9006, 0x0000}, {0x80f0, 0x81cd, 0x900a, 0x0000},
    {0x80f0, 0x81db, 0x9014, 0x0000}, {0x00f0, 0x81f0, 0x900c, 0x0000},
    {0x00f0, 0x8001, 0x9010, 0x0000}, {0x00f0, 0x8016, 0x901a, 0x0000},
    {0x80f0, 0x802c, 0x901e, 0x0000}, {0x00f0, 0x8035, 0x9016, 0x0000},
    {0x00f0, 0x8045, 0x9000, 0x0000}, {0x80f0, 0x805c, 0x9014, 0xffff}};
OamAttr sMgMsgResultHiScoreFrenchSprite0[13] = {
    {0x00f8, 0x41a4, 0xa000, 0x0000}, {0x00f8, 0x41b3, 0xa002, 0x0000},
    {0x00f8, 0x41c0, 0xa004, 0x0000}, {0x00f8, 0x41c8, 0xa006, 0x0000},
    {0x00f8, 0x41d6, 0xa008, 0x0000}, {0x00f8, 0x41e4, 0xa00a, 0x0000},
    {0x00f8, 0x41f1, 0xa00c, 0x0000}, {0x00f8, 0x41ff, 0xa00e, 0x0000},
    {0x00f8, 0x4016, 0xa010, 0x0000}, {0x00f8, 0x4025, 0xa012, 0x0000},
    {0x00f8, 0x4033, 0xa014, 0x0000}, {0x00f8, 0x4042, 0xa016, 0x0000},
    {0x00f8, 0x4050, 0xa018, 0xffff}};
OamAttr sMgMsgWhereEnglishSprite0[13] = {
    {0x00f8, 0x41a4, 0xa000, 0x0000}, {0x00f8, 0x41b3, 0xa002, 0x0000},
    {0x00f8, 0x41c1, 0xa004, 0x0000}, {0x00f8, 0x41ce, 0xa006, 0x0000},
    {0x00f8, 0x41dc, 0xa008, 0x0000}, {0x00f8, 0x41e6, 0xa00a, 0x0000},
    {0x00f8, 0x41f1, 0xa00c, 0x0000}, {0x00f8, 0x400b, 0xa00e, 0x0000},
    {0x00f8, 0x4019, 0xa010, 0x0000}, {0x00f8, 0x4028, 0xa012, 0x0000},
    {0x00f8, 0x4036, 0xa014, 0x0000}, {0x00f8, 0x4042, 0xa016, 0x0000},
    {0x00f8, 0x404e, 0xa018, 0xffff}};
OamAttr sMgMsgDrawGermanSprite0[13] = {
    {0x00f0, 0x8197, 0xc000, 0x0000}, {0x80f0, 0x81b1, 0xc004, 0x0000},
    {0x80f0, 0x81c1, 0xc014, 0x0000}, {0x80f0, 0x81ce, 0xc004, 0x0000},
    {0x00f0, 0x81d6, 0xc006, 0x0000}, {0x00f0, 0x81e7, 0xc00a, 0x0000},
    {0x80f0, 0x81ff, 0xc00e, 0x0000}, {0x80f0, 0x800d, 0xc010, 0x0000},
    {0x80f0, 0x8019, 0xc012, 0x0000}, {0x80f0, 0x8026, 0xc014, 0x0000},
    {0x80f0, 0x8034, 0xc016, 0x0000}, {0x80f0, 0x8044, 0xc014, 0x0000},
    {0x80f0, 0x8052, 0xc004, 0xffff}};
OamAttr sMgMsgHiScoreFrenchSprite0[13] = {
    {0x00f0, 0x8192, 0x8000, 0x0000}, {0x80f0, 0x81ab, 0x9004, 0x0000},
    {0x80f0, 0x81b6, 0xa006, 0x0000}, {0x80f0, 0x81c3, 0xb008, 0x0000},
    {0x80f0, 0x81d2, 0xc008, 0x0000}, {0x80f0, 0x81e1, 0x8004, 0x0000},
    {0x00f0, 0x81e9, 0x900a, 0x0000}, {0x00f0, 0x81f9, 0xa00e, 0x0000},
    {0x00f0, 0x8017, 0xb012, 0x0000}, {0x80f0, 0x802e, 0xc016, 0x0000},
    {0x80f0, 0x803d, 0x8018, 0x0000}, {0x00f0, 0x8044, 0x900e, 0x0000},
    {0x80f0, 0x805b, 0xa004, 0xffff}};
OamAttr sMgMsgSuperEsperGermanSprite0[14] = {
    {0x00f0, 0x818e, 0x9000, 0x0000}, {0x80f0, 0x81a7, 0x9004, 0x0000},
    {0x80f0, 0x81b6, 0x9006, 0x0000}, {0x00f0, 0x81bd, 0x9008, 0x0000},
    {0x80f0, 0x81d5, 0x900c, 0x0000}, {0x00f0, 0x81dd, 0x900e, 0x0000},
    {0x00f0, 0x81ee, 0x9012, 0x0000}, {0x00f0, 0x81ff, 0x9000, 0x0000},
    {0x00f0, 0x8011, 0x9008, 0x0000}, {0x80f0, 0x8028, 0x9016, 0x0000},
    {0x80f0, 0x8035, 0x9018, 0x0000}, {0x80f0, 0x8042, 0x901a, 0x0000},
    {0x80f0, 0x8050, 0x901c, 0x0000}, {0x80f0, 0x805f, 0x901e, 0xffff}};
OamAttr sMgMsgYouWinGermanSprite0[14] = {
    {0x80f0, 0x8187, 0xa000, 0x0000}, {0x00f0, 0x8190, 0xa002, 0x0000},
    {0x80f0, 0x81b3, 0xa006, 0x0000}, {0x00f0, 0x81ba, 0xa008, 0x0000},
    {0x00f0, 0x81cc, 0xa00c, 0x0000}, {0x80f0, 0x81e5, 0xa010, 0x0000},
    {0x00f0, 0x81f8, 0xa012, 0x0000}, {0x80f0, 0x8010, 0xa016, 0x0000},
    {0x00f0, 0x8015, 0xa018, 0x0000}, {0x80f0, 0x802e, 0xa01c, 0x0000},
    {0x80f0, 0x803d, 0xa01e, 0x0000}, {0x80f0, 0x804c, 0xa01e, 0x0000},
    {0x80f0, 0x805b, 0xa016, 0x0000}, {0x80f0, 0x8068, 0xa01e, 0xffff}};
OamAttr sMgMsgTimeOverGermanSprite0[14] = {
    {0x00f0, 0x8182, 0x9000, 0x0000}, {0x80f0, 0x819c, 0x900e, 0x0000},
    {0x80f0, 0x81a8, 0x9004, 0x0000}, {0x00f0, 0x81ae, 0x9006, 0x0000},
    {0x00f0, 0x81cd, 0x9012, 0x0000}, {0x80f0, 0x81e6, 0x900a, 0x0000},
    {0x80f0, 0x81f6, 0x900c, 0x0000}, {0x80f0, 0x8006, 0x900e, 0x0000},
    {0x80f0, 0x8015, 0x9010, 0x0000}, {0x00f0, 0x801d, 0x9012, 0x0000},
    {0x00f0, 0x802f, 0x9016, 0x0000}, {0x80f0, 0x8048, 0x901a, 0x0000},
    {0x80f0, 0x8057, 0x900e, 0x0000}, {0x00f0, 0x805f, 0x901c, 0xffff}};
OamAttr sMgMsgWhereSpanishSprite0[16] = {
    {0x00f8, 0x4025, 0xa014, 0x0000}, {0x00f8, 0x4033, 0xa016, 0x0000},
    {0x00f8, 0x4042, 0xa018, 0x0000}, {0x00f8, 0x4050, 0xa01a, 0x0000},
    {0x00f8, 0x4060, 0xa01c, 0x0000}, {0x00f8, 0x406a, 0xa01e, 0x0000},
    {0x00f8, 0x4186, 0xa000, 0x0000}, {0x00f8, 0x4197, 0xa002, 0x0000},
    {0x00f8, 0x41a5, 0xa004, 0x0000}, {0x00f8, 0x41b4, 0xa006, 0x0000},
    {0x00f8, 0x41c2, 0xa008, 0x0000}, {0x00f8, 0x41d0, 0xa00a, 0x0000},
    {0x00f8, 0x41e9, 0xa00c, 0x0000}, {0x00f8, 0x41f5, 0xa00e, 0x0000},
    {0x00f8, 0x4005, 0xa010, 0x0000}, {0x00f8, 0x400f, 0xa012, 0xffff}};

OamAttr *sMgMsgThreeCardSpritesFrench = sMgMsgThreeCardFrenchSprite0;
OamAttr *sMgMsgFullHouseSpritesItalian = sMgMsgFullHouseItalianSprite0;
OamAttr *sMgMsgTwoPairSpritesGerman = sMgMsgTwoPairGermanSprite0;
OamAttr *sMgMsgDrawSpritesSpanish = sMgMsgDrawSpanishSprite0;
OamAttr *sMgMsgLikeSpritesItalian = sMgMsgLikeItalianSprite0;
OamAttr *sMgMsgFourCardSpritesSpanish = sMgMsgFourCardSpanishSprite0;
OamAttr *sMgMsgLevelClearSpritesGerman = sMgMsgLevelClearGermanSprite0;
OamAttr *sMgMsgLevelClearSpritesItalian = sMgMsgLevelClearItalianSprite0;
OamAttr *sMgMsgTwoPairSpritesItalian = sMgMsgTwoPairItalianSprite0;
OamAttr *sMgMsgTwoPairSpritesSpanish = sMgMsgTwoPairSpanishSprite0;
OamAttr *sMgMsgLikeSpritesGerman = sMgMsgLikeGermanSprite0;
OamAttr *sMgMsgFourCardSpritesFrench = sMgMsgFourCardFrenchSprite0;
OamAttr *sMgMsgFourCardSpritesItalian = sMgMsgFourCardItalianSprite0;
OamAttr *sMgMsgLikeSpritesSpanish = sMgMsgLikeSpanishSprite0;
OamAttr *sMgMsgLevelClearSpritesFrench = sMgMsgLevelClearFrenchSprite0;
OamAttr *sMgMsgOnePairSpritesItalian = sMgMsgOnePairItalianSprite0;
OamAttr *sMgMsgOnePairSpritesSpanish = sMgMsgOnePairSpanishSprite0;
OamAttr *sMgMsgTwoPairSpritesFrench = sMgMsgTwoPairFrenchSprite0;
OamAttr *sMgMsgQuitSpritesSpanish = sMgMsgQuitSpanishSprite0;
OamAttr *sMgMsgSuperEsperSpritesSpanish = sMgMsgSuperEsperSpanishSprite0;
OamAttr *sMgMsgSuperEsperSpritesEnglish = sMgMsgSuperEsperEnglishSprite0;
OamAttr *sMgMsgLevelClearSpritesSpanish = sMgMsgLevelClearSpanishSprite0;
OamAttr *sMgMsgOnePairSpritesFrench = sMgMsgOnePairFrenchSprite0;
OamAttr *sMgMsgThreeCardSpritesItalian = sMgMsgThreeCardItalianSprite0;
OamAttr *sMgMsgThreeCardSpritesSpanish = sMgMsgThreeCardSpanishSprite0;
OamAttr *sMgMsgWhereSpritesItalian = sMgMsgWhereItalianSprite0;
OamAttr *sMgMsgTooBadSpritesItalian = sMgMsgTooBadItalianSprite0;
OamAttr *sMgMsgTooBadSpritesSpanish = sMgMsgTooBadSpanishSprite0;
OamAttr *sMgMsgNoPairSpritesEnglish = sMgMsgNoPairEnglishSprite0;
OamAttr *sMgMsgDislikeSpritesSpanish = sMgMsgDislikeSpanishSprite0;
OamAttr *sMgMsgFullHouseSpritesEnglish = sMgMsgFullHouseEnglishSprite0;
OamAttr *sMgMsgTimeOverSpritesEnglish = sMgMsgTimeOverEnglishSprite0;
OamAttr *sMgMsgOnePairSpritesGerman = sMgMsgOnePairGermanSprite0;
OamAttr *sMgMsgQuitSpritesItalian = sMgMsgQuitItalianSprite0;
OamAttr *sMgMsgTooBadSpritesGerman = sMgMsgTooBadGermanSprite0;
OamAttr *sMgMsgQuitSpritesEnglish = sMgMsgQuitEnglishSprite0;
OamAttr *sMgMsgYouWinSpritesEnglish = sMgMsgYouWinEnglishSprite0;
OamAttr *sMgMsgGameOverSpritesFrench = sMgMsgGameOverFrenchSprite0;
OamAttr *sMgMsgRetrySpritesEnglish = sMgMsgRetryEnglishSprite0;
OamAttr *sMgMsgLevelSpritesItalian = sMgMsgLevelItalianSprite0;
OamAttr *sMgMsgFiveCardSpritesItalian = sMgMsgFiveCardItalianSprite0;
OamAttr *sMgMsgGoalSpritesEnglish = sMgMsgGoalEnglishSprite0;
OamAttr *sMgMsgHateSpritesEnglish = sMgMsgHateEnglishSprite0;
OamAttr *sMgMsgHateSpritesGerman = sMgMsgHateGermanSprite0;
OamAttr *sMgMsgNoPairSpritesItalian = sMgMsgNoPairItalianSprite0;
OamAttr *sMgMsgTimeOverSpritesFrench = sMgMsgTimeOverFrenchSprite0;
OamAttr *sMgMsgPerfectSpritesEnglish = sMgMsgPerfectEnglishSprite0;
OamAttr *sMgMsgWhereSpritesEnglish = sMgMsgWhereEnglishSprite0;
OamAttr *sMgMsgLikeSpritesFrench = sMgMsgLikeFrenchSprite0;
OamAttr *sMgMsgTimeOverSpritesItalian = sMgMsgTimeOverItalianSprite0;
OamAttr *sMgMsgWhereSpritesGerman = sMgMsgWhereGermanSprite0;
OamAttr *sMgMsgLevelSpritesSpanish = sMgMsgLevelSpanishSprite0;
OamAttr *sMgMsgStartSpritesGerman = sMgMsgStartGermanSprite0;
OamAttr *sMgMsgTooBadSpritesEnglish = sMgMsgTooBadEnglishSprite0;
OamAttr *sMgMsgPerfectSpritesGerman = sMgMsgPerfectGermanSprite0;
OamAttr *sMgMsgLevelSpritesFrench = sMgMsgLevelFrenchSprite0;
OamAttr *sMgMsgFourCardSpritesGerman = sMgMsgFourCardGermanSprite0;
OamAttr *sMgMsgLikeSpritesEnglish = sMgMsgLikeEnglishSprite0;
OamAttr *sMgMsgFiveCardSpritesEnglish = sMgMsgFiveCardEnglishSprite0;
OamAttr *sMgMsgGameOverSpritesSpanish = sMgMsgGameOverSpanishSprite0;
OamAttr *sMgMsgLoveSpritesEnglish = sMgMsgLoveEnglishSprite0;
OamAttr *sMgMsgGameOverSpritesItalian = sMgMsgGameOverItalianSprite0;
OamAttr *sMgMsgFullHouseSpritesSpanish = sMgMsgFullHouseSpanishSprite0;
OamAttr *sMgMsgTwoPairSpritesEnglish = sMgMsgTwoPairEnglishSprite0;
OamAttr *sMgMsgHiScoreSpritesItalian = sMgMsgHiScoreItalianSprite0;
OamAttr *sMgMsgLevelSpritesGerman = sMgMsgLevelGermanSprite0;
OamAttr *sMgMsgStartSpritesFrench = sMgMsgStartFrenchSprite0;
OamAttr *sMgMsgEsperSpritesEnglish = sMgMsgEsperEnglishSprite0;
OamAttr *sMgMsgGoalSpritesSpanish = sMgMsgGoalSpanishSprite0;
OamAttr *sMgMsgEsperSpritesFrench = sMgMsgEsperFrenchSprite0;
OamAttr *sMgMsgYouWinSpritesItalian = sMgMsgYouWinItalianSprite0;
OamAttr *sMgMsgResultHiScoreSpritesItalian = sMgMsgResultHiScoreItalianSprite0;
OamAttr *sMgMsgResultHiScoreSpritesSpanish = sMgMsgResultHiScoreSpanishSprite0;
OamAttr *sMgMsgRetrySpritesGerman = sMgMsgRetryGermanSprite0;
OamAttr *sMgMsgWhereSpritesFrench = sMgMsgWhereFrenchSprite0;
OamAttr *sMgMsgLevelClearSpritesEnglish = sMgMsgLevelClearEnglishSprite0;
OamAttr *sMgMsgYouWinSpritesGerman = sMgMsgYouWinGermanSprite0;
OamAttr *sMgMsgRetrySpritesFrench = sMgMsgRetryFrenchSprite0;
OamAttr *sMgMsgPerfectSpritesFrench = sMgMsgPerfectFrenchSprite0;
OamAttr *sMgMsgRetrySpritesItalian = sMgMsgRetryItalianSprite0;
OamAttr *sMgMsgYouWinSpritesSpanish = sMgMsgYouWinSpanishSprite0;
OamAttr *sMgMsgDrawSpritesItalian = sMgMsgDrawItalianSprite0;
OamAttr *sMgMsgHateSpritesFrench = sMgMsgHateFrenchSprite0;
OamAttr *sMgMsgNoPairSpritesGerman = sMgMsgNoPairGermanSprite0;
OamAttr *sMgMsgTimeOverSpritesGerman = sMgMsgTimeOverGermanSprite0;
OamAttr *sMgMsgGiveUpSprites = sMgMsgGiveUpSprite0;
OamAttr *sMgMsgHiScoreSpritesGerman = sMgMsgHiScoreGermanSprite0;
OamAttr *sMgMsgResultHiScoreSpritesEnglish = sMgMsgResultHiScoreEnglishSprite0;
OamAttr *sMgMsgOnePairSpritesEnglish = sMgMsgOnePairEnglishSprite0;
OamAttr *sMgMsgQuitSpritesGerman = sMgMsgQuitGermanSprite0;
OamAttr *sMgMsgWhereSpritesSpanish = sMgMsgWhereSpanishSprite0;
OamAttr *sMgMsgDrawSpritesGerman = sMgMsgDrawGermanSprite0;
OamAttr *sMgMsgGoalSpritesFrench = sMgMsgGoalFrenchSprite0;
OamAttr *sMgMsgQuitSpritesFrench = sMgMsgQuitFrenchSprite0;
OamAttr *sMgMsgStartSpritesEnglish = sMgMsgStartEnglishSprite0;
OamAttr *sMgMsgDislikeSpritesEnglish = sMgMsgDislikeEnglishSprite0;
OamAttr *sMgMsgGoalSpritesGerman = sMgMsgGoalGermanSprite0;
OamAttr *sMgMsgStartSpritesItalian = sMgMsgStartItalianSprite0;
OamAttr *sMgMsgThreeCardSpritesEnglish = sMgMsgThreeCardEnglishSprite0;
OamAttr *sMgMsgPerfectSpritesSpanish = sMgMsgPerfectSpanishSprite0;
OamAttr *sMgMsgThreeCardSpritesGerman = sMgMsgThreeCardGermanSprite0;
OamAttr *sMgMsgPerfectSpritesItalian = sMgMsgPerfectItalianSprite0;
OamAttr *sMgMsgHiScoreSpritesFrench = sMgMsgHiScoreFrenchSprite0;
OamAttr *sMgMsgDislikeSpritesGerman = sMgMsgDislikeGermanSprite0;
OamAttr *sMgMsgLevelSpritesEnglish = sMgMsgLevelEnglishSprite0;
OamAttr *sMgMsgGameOverSpritesGerman = sMgMsgGameOverGermanSprite0;
OamAttr *sMgMsgEsperSpritesSpanish = sMgMsgEsperSpanishSprite0;
OamAttr *sMgMsgResultHiScoreSpritesFrench = sMgMsgResultHiScoreFrenchSprite0;
OamAttr *sMgMsgHateSpritesItalian = sMgMsgHateItalianSprite0;
OamAttr *sMgMsgHiScoreSpritesSpanish = sMgMsgHiScoreSpanishSprite0;
OamAttr *sMgMsgSuperEsperSpritesItalian = sMgMsgSuperEsperItalianSprite0;
OamAttr *sMgMsgFullHouseSpritesFrench = sMgMsgFullHouseFrenchSprite0;
OamAttr *sMgMsgGoalSpritesItalian = sMgMsgGoalItalianSprite0;
OamAttr *sMgMsgNoPairSpritesSpanish = sMgMsgNoPairSpanishSprite0;
OamAttr *sMgMsgFourCardSpritesEnglish = sMgMsgFourCardEnglishSprite0;
OamAttr *sMgMsgHateSpritesSpanish = sMgMsgHateSpanishSprite0;
OamAttr *sMgMsgFiveCardSpritesGerman = sMgMsgFiveCardGermanSprite0;
OamAttr *sMgMsgSuperEsperSpritesGerman = sMgMsgSuperEsperGermanSprite0;
OamAttr *sMgMsgHiScoreSpritesEnglish = sMgMsgHiScoreEnglishSprite0;
OamAttr *sMgMsgTooBadSpritesFrench = sMgMsgTooBadFrenchSprite0;
OamAttr *sMgMsgDrawSpritesFrench = sMgMsgDrawFrenchSprite0;
OamAttr *sMgMsgLoveSpritesItalian = sMgMsgLoveItalianSprite0;
OamAttr *sMgMsgLoveSpritesFrench = sMgMsgLoveFrenchSprite0;
OamAttr *sMgMsgStartSpritesSpanish = sMgMsgStartSpanishSprite0;
OamAttr *sMgMsgDislikeSpritesFrench = sMgMsgDislikeFrenchSprite0;
OamAttr *sMgMsgNoPairSpritesFrench = sMgMsgNoPairFrenchSprite0;
OamAttr *sMgMsgEsperSpritesGerman = sMgMsgEsperGermanSprite0;
OamAttr *sMgMsgDrawSpritesEnglish = sMgMsgDrawEnglishSprite0;
OamAttr *sMgMsgYouWinSpritesFrench = sMgMsgYouWinFrenchSprite0;
OamAttr *sMgMsgLoveSpritesSpanish = sMgMsgLoveSpanishSprite0;
OamAttr *sMgMsgDislikeSpritesItalian = sMgMsgDislikeItalianSprite0;
OamAttr *sMgMsgRetrySpritesSpanish = sMgMsgRetrySpanishSprite0;
OamAttr *sMgMsgGameOverSpritesEnglish = sMgMsgGameOverEnglishSprite0;
OamAttr *sMgMsgFiveCardSpritesSpanish = sMgMsgFiveCardSpanishSprite0;
OamAttr *sMgMsgSuperEsperSpritesFrench = sMgMsgSuperEsperFrenchSprite0;
OamAttr *sMgMsgLoveSpritesGerman = sMgMsgLoveGermanSprite0;
OamAttr *sMgMsgEsperSpritesItalian = sMgMsgEsperItalianSprite0;
OamAttr *sMgMsgResultHiScoreSpritesGerman = sMgMsgResultHiScoreGermanSprite0;
OamAttr *sMgMsgTimeOverSpritesSpanish = sMgMsgTimeOverSpanishSprite0;
OamAttr *sMgMsgFullHouseSpritesGerman = sMgMsgFullHouseGermanSprite0;
OamAttr *sMgMsgFiveCardSpritesFrench = sMgMsgFiveCardFrenchSprite0;
}
static EntryTable sMgBannerFileTemplate = {{{0, 0}, {0x140, &sMgMsgGiveUpSprites}}};
extern OamAttr *sMgButtonFrameSprites;
extern int sMgTopScreenYOffset;
extern int sMgBannerButtonsArmed;
extern unsigned char sMgBannerGfxSlotUsed[];
/* Where Banner_Init decompresses a banner for each graphics slot: the byte
   offset into the OBJ character VRAM of each screen it draws on. */
enum MgBannerCharOffset {
    MG_BANNER_SLOT0_CHARS = 0x7000,
    MG_BANNER_SLOT1_CHARS = 0x6000,
    MG_BANNER_SLOT2_CHARS = 0x6800
};
extern ElemFn sBannerUpdateTable[];
extern ElemFn sBannerSetupTable[];
extern ElemFn sBannerDrawTable[];
extern void *sMgBannerFiles[];
extern OamAttr *sMgBannerSprites[];

OamAttr **sMgMsgWhereSpritesByLanguage[] = {&sMgMsgWhereSpritesEnglish, &sMgMsgWhereSpritesSpanish,
                                            &sMgMsgWhereSpritesFrench, &sMgMsgWhereSpritesGerman,
                                            &sMgMsgWhereSpritesItalian};
OamAttr **sMgMsgLikeSpritesByLanguage[] = {&sMgMsgLikeSpritesEnglish, &sMgMsgLikeSpritesSpanish,
                                           &sMgMsgLikeSpritesFrench, &sMgMsgLikeSpritesGerman,
                                           &sMgMsgLikeSpritesItalian};
OamAttr **sMgMsgLoveSpritesByLanguage[] = {&sMgMsgLoveSpritesEnglish, &sMgMsgLoveSpritesSpanish,
                                           &sMgMsgLoveSpritesFrench, &sMgMsgLoveSpritesGerman,
                                           &sMgMsgLoveSpritesItalian};
OamAttr **sMgMsgDislikeSpritesByLanguage[] = {&sMgMsgDislikeSpritesEnglish, &sMgMsgDislikeSpritesSpanish,
                                              &sMgMsgDislikeSpritesFrench, &sMgMsgDislikeSpritesGerman,
                                              &sMgMsgDislikeSpritesItalian};
OamAttr **sMgMsgEsperSpritesByLanguage[] = {&sMgMsgEsperSpritesEnglish, &sMgMsgEsperSpritesSpanish,
                                            &sMgMsgEsperSpritesFrench, &sMgMsgEsperSpritesGerman,
                                            &sMgMsgEsperSpritesItalian};
OamAttr **sMgMsgSuperEsperSpritesByLanguage[] = {&sMgMsgSuperEsperSpritesEnglish,
                                                 &sMgMsgSuperEsperSpritesSpanish, &sMgMsgSuperEsperSpritesFrench,
                                                 &sMgMsgSuperEsperSpritesGerman, &sMgMsgSuperEsperSpritesItalian};
OamAttr **sMgMsgGoalSpritesByLanguage[] = {&sMgMsgGoalSpritesEnglish, &sMgMsgGoalSpritesSpanish,
                                           &sMgMsgGoalSpritesFrench, &sMgMsgGoalSpritesGerman,
                                           &sMgMsgGoalSpritesItalian};
int sMgMsgOnePairNcgByLanguage[] = {273, 274, 270, 271, 272};
int sMgMsgTwoPairNcgByLanguage[] = {278, 279, 275, 276, 277};
int sMgMsgFourCardNcgByLanguage[] = {288, 289, 285, 286, 287};
OamAttr **sMgMsgHateSpritesByLanguage[] = {&sMgMsgHateSpritesEnglish, &sMgMsgHateSpritesSpanish,
                                           &sMgMsgHateSpritesFrench, &sMgMsgHateSpritesGerman,
                                           &sMgMsgHateSpritesItalian};
int sMgMsgFiveCardNcgByLanguage[] = {293, 294, 290, 291, 292};
int sMgMsgDrawNcgByLanguage[] = {303, 304, 300, 301, 302};
int sMgMsgNoPairNcgByLanguage[] = {359, 360, 356, 357, 358};
OamAttr **sMgMsgTimeOverSpritesByLanguage[] = {&sMgMsgTimeOverSpritesEnglish, &sMgMsgTimeOverSpritesSpanish,
                                               &sMgMsgTimeOverSpritesFrench, &sMgMsgTimeOverSpritesGerman,
                                               &sMgMsgTimeOverSpritesItalian};
int sMgMsgGameOverNcgByLanguage[] = {318, 319, 315, 316, 317};
int sMgMsgLevelClearNcgByLanguage[] = {339, 340, 336, 337, 338};
int sMgMsgHiScoreNcgByLanguage[] = {334, 335, 331, 332, 333};
int sMgMsgPerfectNcgByLanguage[] = {364, 365, 361, 362, 363};
int sMgMsgResultHiScoreNcgByLanguage[] = {374, 375, 371, 372, 373};
int sMgMsgQuitNcgByLanguage[] = {369, 370, 366, 367, 368};
int sMgMsgRetryNcgByLanguage[] = {379, 380, 376, 377, 378};
int sMgMsgLevelNcgByLanguage[] = {344, 345, 341, 342, 343};
int sMgMsgTooBadNcgByLanguage[] = {399, 400, 396, 397, 398};
int sMgMsgYouWinNcgByLanguage[] = {410, 411, 407, 408, 409};
int sMgMsgWhereNcgByLanguage[] = {404, 405, 401, 402, 403};
int sMgMsgLikeNcgByLanguage[] = {349, 350, 346, 347, 348};
int sMgMsgLoveNcgByLanguage[] = {354, 355, 351, 352, 353};
int sMgMsgDislikeNcgByLanguage[] = {298, 299, 295, 296, 297};
int sMgMsgEsperNcgByLanguage[] = {308, 309, 305, 306, 307};
int sMgMsgSuperEsperNcgByLanguage[] = {389, 390, 386, 387, 388};
int sMgMsgGoalNcgByLanguage[] = {324, 325, 321, 322, 323};
OamAttr **sMgMsgNoPairSpritesByLanguage[] = {&sMgMsgNoPairSpritesEnglish, &sMgMsgNoPairSpritesSpanish,
                                             &sMgMsgNoPairSpritesFrench, &sMgMsgNoPairSpritesGerman,
                                             &sMgMsgNoPairSpritesItalian};
OamAttr **sMgMsgOnePairSpritesByLanguage[] = {&sMgMsgOnePairSpritesEnglish, &sMgMsgOnePairSpritesSpanish,
                                              &sMgMsgOnePairSpritesFrench, &sMgMsgOnePairSpritesGerman,
                                              &sMgMsgOnePairSpritesItalian};
OamAttr **sMgMsgTwoPairSpritesByLanguage[] = {&sMgMsgTwoPairSpritesEnglish, &sMgMsgTwoPairSpritesSpanish,
                                              &sMgMsgTwoPairSpritesFrench, &sMgMsgTwoPairSpritesGerman,
                                              &sMgMsgTwoPairSpritesItalian};
OamAttr **sMgMsgThreeCardSpritesByLanguage[] = {&sMgMsgThreeCardSpritesEnglish,
                                                &sMgMsgThreeCardSpritesSpanish, &sMgMsgThreeCardSpritesFrench,
                                                &sMgMsgThreeCardSpritesGerman, &sMgMsgThreeCardSpritesItalian};
OamAttr **sMgMsgFourCardSpritesByLanguage[] = {&sMgMsgFourCardSpritesEnglish, &sMgMsgFourCardSpritesSpanish,
                                               &sMgMsgFourCardSpritesFrench, &sMgMsgFourCardSpritesGerman,
                                               &sMgMsgFourCardSpritesItalian};
OamAttr **sMgMsgFiveCardSpritesByLanguage[] = {&sMgMsgFiveCardSpritesEnglish, &sMgMsgFiveCardSpritesSpanish,
                                               &sMgMsgFiveCardSpritesFrench, &sMgMsgFiveCardSpritesGerman,
                                               &sMgMsgFiveCardSpritesItalian};
int sMgMsgHateNcgByLanguage[] = {329, 330, 326, 327, 328};
OamAttr **sMgMsgDrawSpritesByLanguage[] = {&sMgMsgDrawSpritesEnglish, &sMgMsgDrawSpritesSpanish,
                                           &sMgMsgDrawSpritesFrench, &sMgMsgDrawSpritesGerman,
                                           &sMgMsgDrawSpritesItalian};
OamAttr **sMgMsgFullHouseSpritesByLanguage[] = {&sMgMsgFullHouseSpritesEnglish,
                                                &sMgMsgFullHouseSpritesSpanish, &sMgMsgFullHouseSpritesFrench,
                                                &sMgMsgFullHouseSpritesGerman, &sMgMsgFullHouseSpritesItalian};
OamAttr **sMgMsgGameOverSpritesByLanguage[] = {&sMgMsgGameOverSpritesEnglish, &sMgMsgGameOverSpritesSpanish,
                                               &sMgMsgGameOverSpritesFrench, &sMgMsgGameOverSpritesGerman,
                                               &sMgMsgGameOverSpritesItalian};
int sMgMsgTimeOverNcgByLanguage[] = {394, 395, 391, 392, 393};
OamAttr **sMgMsgLevelClearSpritesByLanguage[] = {&sMgMsgLevelClearSpritesEnglish,
                                                 &sMgMsgLevelClearSpritesSpanish, &sMgMsgLevelClearSpritesFrench,
                                                 &sMgMsgLevelClearSpritesGerman, &sMgMsgLevelClearSpritesItalian};
OamAttr **sMgMsgHiScoreSpritesByLanguage[] = {&sMgMsgHiScoreSpritesEnglish, &sMgMsgHiScoreSpritesSpanish,
                                              &sMgMsgHiScoreSpritesFrench, &sMgMsgHiScoreSpritesGerman,
                                              &sMgMsgHiScoreSpritesItalian};
OamAttr **sMgMsgPerfectSpritesByLanguage[] = {&sMgMsgPerfectSpritesEnglish, &sMgMsgPerfectSpritesSpanish,
                                              &sMgMsgPerfectSpritesFrench, &sMgMsgPerfectSpritesGerman,
                                              &sMgMsgPerfectSpritesItalian};
int sMgMsgStartNcgByLanguage[] = {384, 385, 381, 382, 383};
OamAttr **sMgMsgResultHiScoreSpritesByLanguage[] = {&sMgMsgResultHiScoreSpritesEnglish,
                                                    &sMgMsgResultHiScoreSpritesSpanish, &sMgMsgResultHiScoreSpritesFrench,
                                                    &sMgMsgResultHiScoreSpritesGerman, &sMgMsgResultHiScoreSpritesItalian};
OamAttr **sMgMsgQuitSpritesByLanguage[] = {&sMgMsgQuitSpritesEnglish, &sMgMsgQuitSpritesSpanish,
                                           &sMgMsgQuitSpritesFrench, &sMgMsgQuitSpritesGerman,
                                           &sMgMsgQuitSpritesItalian};
OamAttr **sMgMsgRetrySpritesByLanguage[] = {&sMgMsgRetrySpritesEnglish, &sMgMsgRetrySpritesSpanish,
                                            &sMgMsgRetrySpritesFrench, &sMgMsgRetrySpritesGerman,
                                            &sMgMsgRetrySpritesItalian};
OamAttr **sMgMsgStartSpritesByLanguage[] = {&sMgMsgStartSpritesEnglish, &sMgMsgStartSpritesSpanish,
                                            &sMgMsgStartSpritesFrench, &sMgMsgStartSpritesGerman,
                                            &sMgMsgStartSpritesItalian};
OamAttr **sMgMsgLevelSpritesByLanguage[] = {&sMgMsgLevelSpritesEnglish, &sMgMsgLevelSpritesSpanish,
                                            &sMgMsgLevelSpritesFrench, &sMgMsgLevelSpritesGerman,
                                            &sMgMsgLevelSpritesItalian};
OamAttr **sMgMsgTooBadSpritesByLanguage[] = {&sMgMsgTooBadSpritesEnglish, &sMgMsgTooBadSpritesSpanish,
                                             &sMgMsgTooBadSpritesFrench, &sMgMsgTooBadSpritesGerman,
                                             &sMgMsgTooBadSpritesItalian};
OamAttr **sMgMsgYouWinSpritesByLanguage[] = {&sMgMsgYouWinSpritesEnglish, &sMgMsgYouWinSpritesSpanish,
                                             &sMgMsgYouWinSpritesFrench, &sMgMsgYouWinSpritesGerman,
                                             &sMgMsgYouWinSpritesItalian};
int sMgMsgFullHouseNcgByLanguage[] = {313, 314, 310, 311, 312};
int sMgMsgThreeCardNcgByLanguage[] = {283, 284, 280, 281, 282};

void Mg_FreeBannerFiles(void) {
    int i;
    for (i = 0; i < MG_BANNER_FILE_NUM; i++) {
        Deallocate(sMgBannerFiles[i]);
        sMgBannerFiles[i] = 0;
    }
}

void Mg_LoadBannerFiles(void) {
    int i;
    /*       It matters for exactly one entry. Every index except 1 is overwritten below
       before the loop reads it -- entry 1 is not, so its initial value is live, and
       it was wrong. Entry 1 is GIVE UP (handle 0x140, msg_give_up_ncg): the one
       banner with no per-language files. */
    EntryTable entries = sMgBannerFileTemplate;

    entries.e[MG_BANNER_RETRY].file = sMgMsgRetryNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_RETRY].sprites = sMgMsgRetrySpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_QUIT].file = sMgMsgQuitNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_QUIT].sprites = sMgMsgQuitSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LEVEL_CLEAR].file = sMgMsgLevelClearNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LEVEL_CLEAR].sprites = sMgMsgLevelClearSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_GOAL].file = sMgMsgGoalNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_GOAL].sprites = sMgMsgGoalSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_HI_SCORE].file = sMgMsgHiScoreNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_HI_SCORE].sprites = sMgMsgHiScoreSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_PERFECT].file = sMgMsgPerfectNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_PERFECT].sprites = sMgMsgPerfectSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_RESULT_HI_SCORE].file = sMgMsgResultHiScoreNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_RESULT_HI_SCORE].sprites = sMgMsgResultHiScoreSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_GAME_OVER].file = sMgMsgGameOverNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_GAME_OVER].sprites = sMgMsgGameOverSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_YOU_WIN].file = sMgMsgYouWinNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_YOU_WIN].sprites = sMgMsgYouWinSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TOO_BAD].file = sMgMsgTooBadNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TOO_BAD].sprites = sMgMsgTooBadSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_DRAW].file = sMgMsgDrawNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_DRAW].sprites = sMgMsgDrawSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_START].file = sMgMsgStartNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_START].sprites = sMgMsgStartSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LEVEL].file = sMgMsgLevelNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LEVEL].sprites = sMgMsgLevelSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TIME_OVER].file = sMgMsgTimeOverNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TIME_OVER].sprites = sMgMsgTimeOverSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_WHERE].file = sMgMsgWhereNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_WHERE].sprites = sMgMsgWhereSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LIKE].file = sMgMsgLikeNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LIKE].sprites = sMgMsgLikeSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_HATE].file = sMgMsgHateNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_HATE].sprites = sMgMsgHateSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LOVE].file = sMgMsgLoveNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_LOVE].sprites = sMgMsgLoveSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_DISLIKE].file = sMgMsgDislikeNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_DISLIKE].sprites = sMgMsgDislikeSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_ESPER].file = sMgMsgEsperNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_ESPER].sprites = sMgMsgEsperSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_SUPER_ESPER].file = sMgMsgSuperEsperNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_SUPER_ESPER].sprites = sMgMsgSuperEsperSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_NO_PAIR].file = sMgMsgNoPairNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_NO_PAIR].sprites = sMgMsgNoPairSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_ONE_PAIR].file = sMgMsgOnePairNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_ONE_PAIR].sprites = sMgMsgOnePairSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TWO_PAIR].file = sMgMsgTwoPairNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_TWO_PAIR].sprites = sMgMsgTwoPairSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_THREE_CARD].file = sMgMsgThreeCardNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_THREE_CARD].sprites = sMgMsgThreeCardSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FULL_HOUSE].file = sMgMsgFullHouseNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FULL_HOUSE].sprites = sMgMsgFullHouseSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FOUR_CARD].file = sMgMsgFourCardNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FOUR_CARD].sprites = sMgMsgFourCardSpritesByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FIVE_CARD].file = sMgMsgFiveCardNcgByLanguage[GetGameLanguage()];
    entries.e[MG_BANNER_FIVE_CARD].sprites = sMgMsgFiveCardSpritesByLanguage[GetGameLanguage()];

    for (i = 0; i < MG_BANNER_FILE_NUM; i++) {
        sMgBannerFiles[i] = LoadFile(entries.e[i].file);
        sMgBannerSprites[i] = *entries.e[i].sprites;
    }
}

void Banner_Free(MgBanner *e) {
    e->mFileIndex = MG_BANNER_FILE_NUM;
    sMgBannerGfxSlotUsed[e->mGfxSlot] = 0;
}

void Banner_Draw(MgBanner *e) {
    if (e->mFileIndex == MG_BANNER_FILE_NUM)
        return;
    if (e->mRender != 0) {
        (e->*(e->mRender))();
        return;
    }
    e->DrawPlain();
}

void Banner_Update(MgBanner *e) {
    if (e->mFileIndex == MG_BANNER_FILE_NUM)
        return;
    if (e->mBehavior == 0) return;
    (e->*(e->mBehavior))();
}

extern "C" void Banner_Init(MgBanner *e, int file, short x, short y, int screen, int priority,
                            short style) {
    /* Where the graphic is decompressed: in display mode 2 into the main
       engine's OBJ VRAM only, otherwise into the sub engine's with a copy in
       the main engine's. */
    u8 *chars, *mirrorChars;

    if (gMgScene->GetDisplayMode() == MG_DISPLAY_D3D) {
        chars = (u8 *)HW_OBJ_VRAM;
        mirrorChars = 0;
    } else {
        chars = (u8 *)HW_DB_OBJ_VRAM;
        mirrorChars = (u8 *)HW_OBJ_VRAM;
    }

    switch (file) {
    case MG_BANNER_LEVEL_CLEAR: case MG_BANNER_GOAL: case MG_BANNER_HI_SCORE:
    case MG_BANNER_PERFECT:
    case MG_BANNER_GAME_OVER: case MG_BANNER_YOU_WIN: case MG_BANNER_TOO_BAD: case MG_BANNER_DRAW:
    case MG_BANNER_START:
    case MG_BANNER_TIME_OVER: case MG_BANNER_LIKE: case MG_BANNER_HATE: case MG_BANNER_LOVE:
    case MG_BANNER_DISLIKE: case MG_BANNER_ESPER: case MG_BANNER_SUPER_ESPER:
        if (sMgBannerGfxSlotUsed[0] != 0)
            return;
        DecompressLZ16(sMgBannerFiles[file], chars + MG_BANNER_SLOT0_CHARS);
        if (mirrorChars != 0)
            DecompressLZ16(sMgBannerFiles[file], mirrorChars + MG_BANNER_SLOT0_CHARS);
        e->mGfxSlot = 0;
        sMgBannerGfxSlotUsed[0] = 1;
        break;
    default:
        if (sMgBannerGfxSlotUsed[1] == 0) {
            DecompressLZ16(sMgBannerFiles[file], chars + MG_BANNER_SLOT1_CHARS);
            if (mirrorChars != 0)
                DecompressLZ16(sMgBannerFiles[file], mirrorChars + MG_BANNER_SLOT1_CHARS);
            e->mGfxSlot = 1;
            sMgBannerGfxSlotUsed[1] = 1;
            break;
        }
        if (sMgBannerGfxSlotUsed[2] == 0) {
            DecompressLZ16(sMgBannerFiles[file], chars + MG_BANNER_SLOT2_CHARS);
            if (mirrorChars != 0)
                DecompressLZ16(sMgBannerFiles[file], mirrorChars + MG_BANNER_SLOT2_CHARS);
            e->mGfxSlot = 2; // the third banner graphics slot, loaded at MG_BANNER_SLOT2_CHARS
            sMgBannerGfxSlotUsed[2] = 1;
            break;
        }
        return;
    }

    e->mFileIndex = file;
    e->mX = x;
    e->mY = y;
    e->mTargetX = e->mX;
    e->mTargetY = e->mY;
    e->mScreen = screen;
    e->mPriority = priority;
    e->mArrived = 0;

    if (style != MG_BANNER_STYLE_AUTO) {
        e->mStyle = style;
    } else {
        switch (file) {
        case MG_BANNER_DRAW:
            e->mStyle = MG_BANNER_STYLE_ZOOM_B;
            break;
        case MG_BANNER_LEVEL_CLEAR: case MG_BANNER_GOAL: case MG_BANNER_HI_SCORE:
        case MG_BANNER_PERFECT: case MG_BANNER_ESPER: case MG_BANNER_SUPER_ESPER:
            e->mStyle = MG_BANNER_STYLE_ZOOM_BURST_A;
            break;
        case MG_BANNER_GAME_OVER: case MG_BANNER_TIME_OVER:
            e->mStyle = MG_BANNER_STYLE_POP_SPIN_A;
            break;
        case MG_BANNER_RETRY:
            e->mStyle = MG_BANNER_STYLE_SLIDE_LEFT;
            break;
        case MG_BANNER_GIVE_UP: case MG_BANNER_QUIT:
            e->mStyle = MG_BANNER_STYLE_SLIDE_RIGHT;
            break;
        case MG_BANNER_LEVEL:
            e->mStyle = MG_BANNER_STYLE_LEVEL_NUMBER;
            break;
        default:
            e->mStyle = MG_BANNER_STYLE_NONE;
            break;
        }
    }

    {
        SlotCharNos charNo = sMgBannerGfxSlotCharNo;
        e->mOamCount =
            Mg_CopySpriteList(sMgBannerSprites[e->mFileIndex], e->mOam, charNo.v[e->mGfxSlot]);
    }

    if (sBannerSetupTable[e->mStyle])
        (e->*sBannerSetupTable[e->mStyle])();

    e->mBehavior = sBannerUpdateTable[e->mStyle];
    e->mRender = sBannerDrawTable[e->mStyle];
}

void MgBanner::DrawLevelNumber() {
    int x;
    int originX = mX;
    int n;
    /* the first OAM record's 9-bit signed x, made positive */
    int oamX = mOam->x;
    int w;
    unsigned long left;
    n = Mg_GetLevel() + 1;
    if (oamX > MG_BANNER_OAM_X_SIGN) {
        oamX -= MG_BANNER_OAM_X_WRAP;
    }
    if (oamX < 0) {
        oamX = -oamX;
    }
    x = mX + oamX + MG_BANNER_DIGIT_W;
    w = MG_BANNER_DIGIT_W;
    {
        int p = 1;
        while (p < n) {
            p *= MG_BANNER_RADIX;
            w += MG_BANNER_DIGIT_W;
        }
    }
    /* both draws shift left by w/2; w grows 0x10 per power of ten below n */
    x = x - (w >> 1);
    /* The two-step `left` is load-bearing: `left = originX - (w >> 1)`, an int
       `left` and a shared `half` all evaluate it after the OAM pointer, 4 words
       off (measured). */
    left = w >> 1;
    left = originX - left;
    Mg_RenderSpriteOn((OamAttr *)mOam, left, mY, mScreen, mPriority);
    Mg_DrawBigNumber(x, mY, n, mScreen, mPriority, MG_BIGNUM_START, 0);
}

void MgBanner::SetupNone() {}

void MgBanner::DrawSpin() {
    GXOamAttr *oam = mOam;
    int angle = (u16)mTimer;
    Matrix2x2 m;
    u16 flag;
    do {
        int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
        int cos1 = FX_CosIdx((u16)mm >> 4);
        int sin1 = FX_SinIdx((u16)mm >> 4);
        int fc = FX_MUL(cos1, FX32_ONE);
        int fs = FX_MUL(sin1, FX32_ONE);
        m.m00 = fc;
        m.m11 = fc;
        m.m01 = fs;
        m.m10 = -fs;
        Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m);
        angle = (u16)(angle + DEG(90));
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);
}

void MgBanner::UpdateSpin() {
    if (ApproachLinear(mTimer, mTimerEnd, FX32_ONE)) {
        mTimer = 0;
    }
}

void MgBanner::StartSpin() {
    mTimer = 0;
    mTimerEnd = FX32_CONST(39);
    mBehavior = &MgBanner::UpdateSpin;
    mRender = &MgBanner::DrawSpin;
}

void MgBanner::UpdateDrop() {
    if (mTimer < MG_BANNER_DROP_DELAY) {
        mTimer++;
        return;
    }
    if (ApproachLinear2(mY, mTargetY, MG_BANNER_DROP_SPEED)) {
        StartSpin();
    }
}

void MgBanner::SetupDrop() {
    mTimer = 0;
    mY = -(sMgTopScreenYOffset + MG_BANNER_DROP_START_DY);
}

void MgBanner::DrawWave() {
    GXOamAttr *oam = mOam;
    int x = mTimer >> 2;
    int t = FX32_ONE;
    u16 flag;
    do {
        int v = FX32_ONE;
        int d = x - t;
        if (d < 0) d = -d;
        if (d < FX32_ONE)
            v += FX_MUL((FX32_ONE - d), FX32_CONST(0.25));
        v = FX_Inv(v);
        {
            Matrix2x2 m = {0};
            m.m00 = v;
            m.m11 = v;
            Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m);
        }
        t += FX32_ONE;
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);
}

void MgBanner::UpdateWave() {
    if (ApproachLinear(mTimer, mTimerEnd, FX32_ONE)) {
        mTimer = 0;
    }
}

void MgBanner::StartWaveBurst() {
    int i;

    mTimer = 0;
    mTimerEnd = (mOamCount + 1) << 14;

    mBehavior = &MgBanner::UpdateWave;
    mRender = &MgBanner::DrawWave;

    Vector2 burstVel(0, -FX32_CONST(2));
    Vector2 liftVel(0, -FX32_CONST(1.5));
    Vector2 ringOffset(0, -FX32_CONST(4));

    Vector2 center(mX << 12, mY << 12);
    Vector2 spawnPos, spawnVel;

    /* The particles' acceleration, which MgFx::UpdateDrift adds to their
       velocity every frame: built once, on the first burst, then registered
       for destruction at exit. */
    static Vector2 sBannerWaveFxGravity(0, FX32_CONST(0.046875));

    for (i = 0; i < MG_BANNER_BURST_PARTICLES; i++) {
        spawnPos.SetSum(&center, &ringOffset);
        burstVel.Rotate(DEG(11.25));
        ringOffset.Rotate(DEG(11.25));
        spawnVel.SetSum(&liftVel, &burstVel);

        Mg_SpawnFx(0, RAND_FX_SCALE(MG_BANNER_BURST_LIFE_RAND) + MG_BANNER_BURST_LIFE_MIN, &spawnPos, &spawnVel, &sBannerWaveFxGravity);
    }
}

void MgBanner::DrawSqueeze() {
    int m, t, v;
    unsigned short term;
    if (mTimer == 0)
        return;
    m = FX_MUL(mTimer, MG_BANNER_SQUEEZE_RATE);
    {
        GXOamAttr *oam = mOam;
        t = FX_MUL(FX_Div(m, FX32_ONE), FX32_ONE);
        v = FX_Inv(m);
        {
            Matrix2x2 buf = {0};
            buf.m00 = v;
            buf.m11 = v;
            t = FX32_ONE - t;
            do {
                s16 x = oam->x;
                if (x > MG_BANNER_OAM_X_SIGN)
                    x -= MG_BANNER_OAM_X_WRAP;
                x = x * t >> 12;
                Mg_RenderSpriteOnMtx(oam, mX - x, mY, mScreen, mPriority, &buf);
                term = oam->attr3;
                oam++;
            } while (term != MG_BANNER_OAM_END);
        }
    }
}

void MgBanner::UpdateFall() {
    ApproachLinear(mTimer, mTimerEnd, FX32_ONE);
    if (ApproachLinear2(mY, mTargetY, MG_BANNER_SLIDE_X_SPEED) == 0)
        return;
    StartWaveBurst();
}

void MgBanner::SetupFall() {
    mTimer = 0;
    mTimerEnd = FX32_CONST(20);
    mY = MG_BANNER_FALL_START_Y;
}

void MgBanner::DrawPopSpinA() {
    u16 flag;
    if (mTimer == 0)
        return;
    {
        GXOamAttr *oam = mOam;
        if (mTimer < FX32_CONST(24)) {
            int v = FX32_CONST(2);
            if (mTimer >= FX32_CONST(20)) {
                v = FX32_ONE;
            } else {
                int t = FX_Div(FX32_ONE, FX32_CONST(24));
                v -= FX_MUL(mTimer, t);
                v = FX_Inv(v);
            }
            {
                Matrix2x2 m = {0};
                m.m00 = v;
                m.m11 = v;
                do {
                    Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int angle = (u16)(mTimer - FX32_CONST(24));
            Matrix2x2 m2;
            do {
                int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
                int cos1 = FX_CosIdx((u16)mm >> 4);
                int sin1 = FX_SinIdx((u16)mm >> 4);
                int fc = FX_MUL(cos1, FX32_ONE);
                int fs = FX_MUL(sin1, FX32_ONE);
                m2.m00 = fc;
                m2.m11 = fc;
                m2.m01 = fs;
                m2.m10 = -fs;
                Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m2);
                angle = (u16)(angle + DEG(90));
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MgBanner::DrawPopSpinB() {
    u16 flag;
    if (mTimer == 0)
        return;
    {
        GXOamAttr *oam = mOam;
        if (mTimer < FX32_CONST(24)) {
            int v = FX32_CONST(2);
            if (mTimer >= FX32_CONST(20)) {
                v = FX32_ONE;
            } else {
                int t = FX_Div(FX32_ONE, FX32_CONST(24));
                v -= FX_MUL(mTimer, t);
                v = FX_Inv(v);
            }
            {
                Matrix2x2 m = {0};
                m.m00 = v;
                m.m11 = v;
                do {
                    Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int angle = (u16)(mTimer - FX32_CONST(24));
            Matrix2x2 m2;
            do {
                int mm = FX_MUL(FX_SinIdx(angle >> 4), FX32_CONST(0.5));
                int cos1 = FX_CosIdx((u16)mm >> 4);
                int sin1 = FX_SinIdx((u16)mm >> 4);
                int fc = FX_MUL(cos1, FX32_ONE);
                int fs = FX_MUL(sin1, FX32_ONE);
                m2.m00 = fc;
                m2.m11 = fc;
                m2.m01 = fs;
                m2.m10 = -fs;
                Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m2);
                angle = (u16)(angle + DEG(90));
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MgBanner::UpdatePopSpin() {
    if (ApproachLinear(mTimer, mTimerEnd, FX32_ONE)) {
        mTimer = FX32_CONST(24);
    }
}

void MgBanner::SetupPopSpin() {
    mTimer = 0;
    mTimerEnd = FX32_CONST(39);
}

int Banner_IsPressFinished(MgBanner *e) {
    if (e->mBehavior == &MgBanner::UpdatePressed && e->mTimer == e->mTimerEnd)
        return 1;
    return 0;
}

void MgBanner::DrawPressed() {
    GXOamAttr *oam = mOam;
    int x = mTimer;
    u16 ang = (unsigned int)x >> 1;
    fx16 s = FX_SinIdx(ang >> 4);
    int v = FX_Inv(FX_MUL(s, FX32_CONST(0.5)) + FX32_CONST(1.0));
    Matrix2x2 m = {0};
    u16 flag;
    m.m00 = v;
    m.m11 = v;
    do {
        Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m);
        flag = oam->attr3;
        oam++;
    } while (flag != MG_BANNER_OAM_END);

    x = mFileIndex;
    if (x != MG_BANNER_RETRY && x != MG_BANNER_GIVE_UP && x != MG_BANNER_QUIT)
        return;
    Mg_RenderSpriteOn(sMgButtonFrameSprites, mX, mY, mScreen, mPriority);
}

void MgBanner::UpdatePressed() {
    ApproachLinear(mTimer, mTimerEnd, FX32_ONE);
}

void Banner_Press(MgBanner *e) {
    sMgBannerButtonsArmed = 0;
    switch (e->mFileIndex) {
    case MG_BANNER_RETRY:
        Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
        break;
    case MG_BANNER_GIVE_UP:
    case MG_BANNER_QUIT:
        Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_RETBUTTON);
        break;
    }
    e->mTimer = 0;
    e->mTimerEnd = FX32_CONST(16);
    e->mBehavior = &MgBanner::UpdatePressed;
    e->mRender = &MgBanner::DrawPressed;
}

void MgBanner::DrawPlain() {
    Mg_RenderSpriteOn((OamAttr *)mOam, mX, mY, mScreen, mPriority);
    if (mFileIndex != MG_BANNER_RETRY && mFileIndex != MG_BANNER_GIVE_UP && mFileIndex != MG_BANNER_QUIT)
        return;
    Mg_RenderSpriteOn(sMgButtonFrameSprites, mX, mY, mScreen, mPriority);
}

void MgBanner::SetupZoom() {
    mTimer = 0;
    mTimerEnd = ((mOamCount + 1) << 2) + MG_BANNER_ZOOM_HOLD << 0xc;
}

void MgBanner::DrawZoomA() {
    u16 flag;
    int val = mTimer;
    if (val == 0) return;
    {
        GXOamAttr *oam = mOam;
        if (val < FX32_CONST(30)) {
            int d;
            int scale;
            if (val < FX32_CONST(20)) {
                int t;
                d = FX_MUL(val, FX32_CONST(0.0625));
                t = FX_Div(d, FX32_CONST(1.25));
                scale = FX_MUL(t, FX32_CONST(1.25));
            } else {
                int a = FX_MUL((val - FX32_CONST(20)), FX32_CONST(0.0249));
                int b = FX32_CONST(1.25) - a;
                int t = FX_Div(b - FX32_ONE, FX32_CONST(0.25));
                scale = (FX32_ONE - t) + FX_MUL(t, FX32_CONST(1.25));
                d = b;
            }
            d = FX_Inv(d);
            {
                Matrix2x2 m = {0};
                m.m00 = d;
                m.m11 = d;
                scale = FX32_CONST(1.0) - scale;
                do {
                    s16 x = oam->x;
                    if (x > MG_BANNER_OAM_X_SIGN)
                        x -= MG_BANNER_OAM_X_WRAP;
                    x = x * scale >> 12;
                    Mg_RenderSpriteOnMtx(oam, mX - x, mY, mScreen, mPriority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int idx = (val - FX32_CONST(30)) >> 2;
            int i = FX32_ONE;
            do {
                int diff = idx - i;
                int r = FX32_ONE;
                if (diff < 0) diff = -diff;
                if (diff < FX32_ONE) {
                    r += FX_MUL((FX32_ONE - diff), FX32_CONST(0.25));
                }
                r = FX_Inv(r);
                {
                    Matrix2x2 m2 = {0};
                    m2.m00 = r;
                    m2.m11 = r;
                    Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m2);
                }
                i += FX32_ONE;
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MgBanner::DrawZoomB() {
    u16 flag;
    int val = mTimer;
    if (val == 0) return;
    {
        GXOamAttr *oam = mOam;
        if (val < FX32_CONST(30)) {
            int d;
            int scale;
            if (val < FX32_CONST(20)) {
                int t;
                d = FX_MUL(val, FX32_CONST(0.0625));
                t = FX_Div(d, FX32_CONST(1.25));
                scale = FX_MUL(t, FX32_CONST(1.25));
            } else {
                int a = FX_MUL((val - FX32_CONST(20)), FX32_CONST(0.0249));
                int b = FX32_CONST(1.25) - a;
                int t = FX_Div(b - FX32_ONE, FX32_CONST(0.25));
                scale = (FX32_ONE - t) + FX_MUL(t, FX32_CONST(1.25));
                d = b;
            }
            d = FX_Inv(d);
            {
                Matrix2x2 m = {0};
                m.m00 = d;
                m.m11 = d;
                scale = FX32_CONST(1.0) - scale;
                do {
                    s16 x = oam->x;
                    if (x > MG_BANNER_OAM_X_SIGN)
                        x -= MG_BANNER_OAM_X_WRAP;
                    x = x * scale >> 12;
                    Mg_RenderSpriteOnMtx(oam, mX - x, mY, mScreen, mPriority, &m);
                    flag = oam->attr3;
                    oam++;
                } while (flag != MG_BANNER_OAM_END);
            }
        } else {
            int idx = (val - FX32_CONST(30)) >> 2;
            int i = FX32_ONE;
            do {
                int diff = idx - i;
                int r = FX32_ONE;
                if (diff < 0) diff = -diff;
                if (diff < FX32_ONE) {
                    r += FX_MUL((FX32_ONE - diff), FX32_CONST(0.25));
                }
                r = FX_Inv(r);
                {
                    Matrix2x2 m2 = {0};
                    m2.m00 = r;
                    m2.m11 = r;
                    Mg_RenderSpriteOnMtx(oam, mX, mY, mScreen, mPriority, &m2);
                }
                i += FX32_ONE;
                flag = oam->attr3;
                oam++;
            } while (flag != MG_BANNER_OAM_END);
        }
    }
}

void MgBanner::UpdateZoom() {
    if (ApproachLinear(mTimer, mTimerEnd, FX32_ONE)) {
        mTimer = FX32_CONST(30);
    }
}

void MgBanner::SetupZoomBurst() {
    int i;

    mTimer = 0;
    mTimerEnd = (((mOamCount + 1) << 2) + MG_BANNER_ZOOM_HOLD) << 0xc;

    Vector2 burstVel(0, -FX32_CONST(2));
    Vector2 liftVel(0, -FX32_CONST(1.5));
    Vector2 ringOffset(0, -FX32_CONST(4));

    Vector2 center(mX << 12, mY << 12);
    Vector2 spawnPos, spawnVel;

    static Vector2 sBannerZoomFxGravity(0, FX32_CONST(0.046875));

    for (i = 0; i < MG_BANNER_BURST_PARTICLES; i++) {
        spawnPos.SetSum(&center, &ringOffset);
        burstVel.Rotate(DEG(11.25));
        ringOffset.Rotate(DEG(11.25));
        spawnVel.SetSum(&liftVel, &burstVel);

        Mg_SpawnFx(0, RAND_FX_SCALE(MG_BANNER_BURST_LIFE_RAND) + MG_BANNER_BURST_LIFE_MIN, &spawnPos, &spawnVel, &sBannerZoomFxGravity);
    }
}

void MgBanner::UpdateSlideFromRight() {
    if (ApproachLinear2(mX, mTargetX, MG_BANNER_SLIDE_X_SPEED))
        mArrived = 1;
}

void MgBanner::SetupSlideFromRight() {
    mX = MG_BANNER_OFFSCREEN_RIGHT;
}

void MgBanner::UpdateSlideFromLeft() {
    if (ApproachLinear2(mX, mTargetX, MG_BANNER_SLIDE_X_SPEED))
        mArrived = 1;
}

void MgBanner::SetupSlideFromLeft() {
    mX = MG_BANNER_OFFSCREEN_LEFT;
}

void MgBanner::UpdateSlideFromBottom() {
    ApproachLinear2(mY, mTargetY, MG_BANNER_SLIDE_Y_SPEED);
}

void MgBanner::SetupSlideFromBottom() {
    mY = MG_BANNER_OFFSCREEN_BOTTOM;
}

void MgBanner::UpdateSlideFromTop() {
    ApproachLinear2(mY, mTargetY, MG_BANNER_SLIDE_Y_SPEED);
}

void MgBanner::SetupSlideFromTop() {
    mY = MG_BANNER_OFFSCREEN_TOP;
}

MgBanner::MgBanner() {
    mFileIndex = MG_BANNER_FILE_NUM;
}

/* __sinit_ov004_020b955c sources: the null member pointer the three
   per-style tables copy (setup sBannerSetupTable, behavior
   sBannerUpdateTable, render sBannerDrawTable), and the words the
   29-entry file-id table copies. */
extern "C" {
extern ElemFn __ptmf_null; /* the null member pointer */
}

namespace StaticInitExterns {
extern "C" {
MgBanner gMgBanners[3];
}
}

extern "C" {
OamAttr *sMgBannerSprites[MG_BANNER_FILE_NUM] = {
    sMgMsgRetrySpritesEnglish,     sMgMsgGiveUpSprites,
    sMgMsgQuitSpritesEnglish,      sMgMsgLevelClearSpritesEnglish,
    sMgMsgGoalSpritesEnglish,      sMgMsgHiScoreSpritesEnglish,
    sMgMsgPerfectSpritesEnglish,   sMgMsgResultHiScoreSpritesEnglish,
    sMgMsgGameOverSpritesEnglish,  sMgMsgYouWinSpritesEnglish,
    sMgMsgTooBadSpritesEnglish,    sMgMsgDrawSpritesEnglish,
    sMgMsgStartSpritesEnglish,     sMgMsgLevelSpritesEnglish,
    sMgMsgTimeOverSpritesEnglish,  sMgMsgWhereSpritesEnglish,
    sMgMsgLikeSpritesEnglish,      sMgMsgHateSpritesEnglish,
    sMgMsgLoveSpritesEnglish,      sMgMsgDislikeSpritesEnglish,
    sMgMsgEsperSpritesEnglish,     sMgMsgSuperEsperSpritesEnglish,
    sMgMsgNoPairSpritesEnglish,    sMgMsgOnePairSpritesEnglish,
    sMgMsgTwoPairSpritesEnglish,   sMgMsgThreeCardSpritesEnglish,
    sMgMsgFullHouseSpritesEnglish, sMgMsgFourCardSpritesEnglish,
    sMgMsgFiveCardSpritesEnglish};
ElemFn sBannerSetupTable[13] = {__ptmf_null,
                                &MgBanner::SetupSlideFromTop,
                                &MgBanner::SetupSlideFromBottom,
                                &MgBanner::SetupSlideFromLeft,
                                &MgBanner::SetupSlideFromRight,
                                &MgBanner::SetupZoomBurst,
                                &MgBanner::SetupPopSpin,
                                &MgBanner::SetupZoom,
                                &MgBanner::SetupZoomBurst,
                                &MgBanner::SetupPopSpin,
                                &MgBanner::SetupFall,
                                &MgBanner::SetupDrop,
                                &MgBanner::SetupNone};
ElemFn sBannerUpdateTable[13] = {__ptmf_null,
                                 &MgBanner::UpdateSlideFromTop,
                                 &MgBanner::UpdateSlideFromBottom,
                                 &MgBanner::UpdateSlideFromLeft,
                                 &MgBanner::UpdateSlideFromRight,
                                 &MgBanner::UpdateZoom,
                                 &MgBanner::UpdatePopSpin,
                                 &MgBanner::UpdateZoom,
                                 &MgBanner::UpdateZoom,
                                 &MgBanner::UpdatePopSpin,
                                 &MgBanner::UpdateFall,
                                 &MgBanner::UpdateDrop,
                                 __ptmf_null};
ElemFn sBannerDrawTable[13] = {__ptmf_null,
                               __ptmf_null,
                               __ptmf_null,
                               __ptmf_null,
                               __ptmf_null,
                               &MgBanner::DrawZoomB,
                               &MgBanner::DrawPopSpinB,
                               &MgBanner::DrawZoomB,
                               &MgBanner::DrawZoomA,
                               &MgBanner::DrawPopSpinA,
                               &MgBanner::DrawSqueeze,
                               __ptmf_null,
                               &MgBanner::DrawLevelNumber};
void *sMgBannerFiles[MG_BANNER_FILE_NUM];
}
