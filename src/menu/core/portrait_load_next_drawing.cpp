#include "base_types.h"
#include "menu/core/menu_work.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle_stage_view.h"
#include "menu/core/menu.h"

static const int s_portrait_stroke_counts[6] = {30, 34, 36, 20, 32, 32};
extern const unsigned char g_mario_drawing2_stroke31_x[1] = {172};

extern const unsigned char g_mario_drawing2_stroke32_x[1] = {167};

extern const unsigned char g_yoshi_drawing2_stroke24_x[1] = {207};

extern const unsigned char g_mario_drawing2_stroke31_y[1] = {141};

extern const unsigned char g_yoshi_drawing2_stroke24_y[1] = {12};

extern const unsigned char g_mario_drawing3_stroke36_y[1] = {99};

extern const unsigned char g_mario_drawing2_stroke08_x[1] = {99};

extern const unsigned char g_mario_drawing2_stroke32_y[1] = {143};

extern const unsigned char g_mario_drawing3_stroke36_x[1] = {40};

extern const unsigned char g_mario_drawing2_stroke08_y[1] = {99};

extern const unsigned char g_mario_drawing1_stroke25_x[2] = {116, 115};

extern const unsigned char g_mario_drawing1_stroke26_y[4] = {103, 101, 0, 0};

extern const unsigned char g_mario_drawing1_stroke26_x[2] = {113, 117};

extern const unsigned char g_mario_drawing1_stroke16_y[2] = {115, 112};

extern const unsigned char g_mario_drawing2_stroke04_y[4] = {106, 110, 0, 0};

extern const unsigned char g_mario_drawing2_stroke33_y[4] = {145, 140, 0, 0};

extern const unsigned char g_mario_drawing1_stroke25_y[4] = {103, 107, 0, 0};

extern const unsigned char g_mario_drawing2_stroke04_x[2] = {127, 128};

extern const unsigned char g_mario_drawing1_stroke16_x[2] = {175, 180};

extern const unsigned char g_mario_drawing2_stroke33_x[2] = {166, 167};

extern const unsigned char g_mario_drawing1_stroke19_x[3] = {81, 81, 79};

extern const unsigned char g_mario_drawing1_stroke15_y[3] = {106, 110, 119};

extern const unsigned char g_yoshi_drawing1_stroke05_x[3] = {128, 130, 126};

extern const unsigned char g_mario_drawing2_stroke13_y[3] = {142, 146, 148};

extern const unsigned char g_yoshi_drawing2_stroke23_x[3] = {234, 236, 233};

extern const unsigned char g_mario_drawing1_stroke29_x[3] = {86, 88, 87};

extern const unsigned char g_mario_drawing3_stroke19_x[3] = {89, 89, 89};

extern const unsigned char g_yoshi_drawing2_stroke31_y[3] = {28, 25, 26};

extern const unsigned char g_yoshi_drawing2_stroke23_y[3] = {16, 12, 16};

extern const unsigned char g_mario_drawing2_stroke13_x[3] = {88, 90, 94};

extern const unsigned char g_mario_drawing3_stroke14_x[3] = {165, 169, 166};

extern const unsigned char g_mario_drawing3_stroke05_y[3] = {97, 101, 105};

extern const unsigned char g_mario_drawing3_stroke19_y[3] = {83, 79, 74};

extern const unsigned char g_mario_drawing1_stroke19_y[3] = {115, 111, 107};

extern const unsigned char g_yoshi_drawing2_stroke31_x[3] = {245, 250, 245};

extern const unsigned char g_mario_drawing1_stroke29_y[3] = {92, 97, 102};

extern const unsigned char g_yoshi_drawing1_stroke05_y[3] = {60, 56, 58};

extern const unsigned char g_mario_drawing3_stroke14_y[3] = {120, 118, 121};

extern const unsigned char g_mario_drawing3_stroke05_x[3] = {101, 100, 100};

extern const unsigned char g_mario_drawing1_stroke15_x[4] = {178, 177, 173, 0};

extern const int g_mario_drawing2_stroke08_progress[1] = {1};

extern const unsigned char g_yoshi_drawing1_stroke19_y[4] = {64, 60, 62, 64};

extern const int g_yoshi_drawing2_stroke24_progress[1] = {1};

extern const unsigned char g_yoshi_drawing1_stroke04_x[4] = {131, 127, 124, 123};

extern const unsigned char g_yoshi_drawing1_stroke19_x[4] = {74, 73, 69, 73};

extern const unsigned char g_mario_drawing2_stroke07_y[4] = {91, 93, 97, 101};

extern const unsigned char g_yoshi_drawing2_stroke30_x[4] = {244, 248, 251, 247};

extern const unsigned char g_mario_drawing2_stroke19_y[4] = {113, 113, 116, 120};

extern const unsigned char g_yoshi_drawing2_stroke25_y[4] = {21, 23, 19, 24};

extern const unsigned char g_mario_drawing2_stroke19_x[4] = {179, 175, 171, 171};

extern const int g_mario_drawing3_stroke36_progress[1] = {1};

extern const unsigned char g_yoshi_drawing2_stroke30_y[4] = {45, 45, 42, 42};

extern const int g_mario_drawing2_stroke32_progress[1] = {1};

extern const int g_mario_drawing2_stroke31_progress[1] = {1};

extern const unsigned char g_yoshi_drawing2_stroke25_x[4] = {190, 195, 192, 192};

extern const unsigned char g_mario_drawing2_stroke07_x[4] = {99, 96, 95, 96};

extern const unsigned char g_yoshi_drawing1_stroke04_y[4] = {54, 52, 56, 60};

extern const unsigned char g_yoshi_drawing3_stroke30_y[5] = {48, 46, 45, 45, 45};

extern const unsigned char g_yoshi_drawing1_stroke16_y[5] = {60, 64, 63, 66, 62};

extern const unsigned char g_mario_drawing2_stroke16_y[5] = {147, 148, 148, 151, 148};

extern const unsigned char g_mario_drawing3_stroke29_y[5] = {36, 39, 45, 49, 53};

extern const unsigned char g_yoshi_drawing1_stroke02_y[5] = {57, 61, 62, 58, 55};

extern const unsigned char g_mario_drawing2_stroke03_y[5] = {101, 105, 104, 108, 105};

extern const unsigned char g_mario_drawing3_stroke29_x[5] = {108, 108, 107, 106, 106};

extern const unsigned char g_yoshi_drawing3_stroke30_x[5] = {245, 251, 247, 243, 248};

extern const unsigned char g_yoshi_drawing3_stroke26_x[5] = {189, 193, 189, 186, 191};

extern const unsigned char g_yoshi_drawing2_stroke28_y[5] = {75, 71, 67, 72, 75};

extern const unsigned char g_yoshi_drawing2_stroke29_x[5] = {237, 242, 242, 238, 242};

extern const unsigned char g_mario_drawing3_stroke02_x[5] = {129, 126, 125, 125, 128};

extern const unsigned char g_mario_drawing2_stroke02_x[5] = {132, 127, 125, 125, 128};

extern const unsigned char g_yoshi_drawing1_stroke18_x[5] = {100, 96, 92, 96, 100};

extern const unsigned char g_yoshi_drawing2_stroke28_x[5] = {222, 223, 223, 221, 225};

extern const unsigned char g_yoshi_drawing3_stroke22_x[5] = {213, 214, 215, 216, 214};

extern const unsigned char g_yoshi_drawing2_stroke29_y[5] = {64, 65, 60, 60, 63};

extern const unsigned char g_yoshi_drawing3_stroke21_y[5] = {52, 56, 61, 57, 53};

extern const unsigned char g_yoshi_drawing1_stroke18_y[5] = {60, 60, 63, 62, 62};

extern const unsigned char g_yoshi_drawing3_stroke26_y[5] = {74, 69, 69, 72, 72};

extern const unsigned char g_yoshi_drawing3_stroke21_x[5] = {222, 223, 221, 223, 223};

extern const unsigned char g_yoshi_drawing1_stroke16_x[5] = {131, 131, 127, 130, 132};

extern const unsigned char g_mario_drawing2_stroke03_x[5] = {131, 129, 125, 126, 129};

extern const unsigned char g_mario_drawing2_stroke16_x[5] = {113, 109, 105, 108, 112};

extern const unsigned char g_yoshi_drawing1_stroke02_x[5] = {143, 143, 147, 149, 146};

extern const unsigned char g_mario_drawing2_stroke02_y[5] = {96, 97, 101, 105, 108};

extern const unsigned char g_yoshi_drawing3_stroke22_y[5] = {52, 57, 52, 48, 53};

extern const unsigned char g_mario_drawing3_stroke02_y[5] = {96, 99, 103, 107, 104};

extern const unsigned char g_mario_drawing1_stroke23_x[6] = {171, 171, 170, 168, 168, 164};

extern const unsigned char g_mario_drawing3_stroke13_x[6] = {175, 171, 168, 165, 163, 162};

extern const unsigned char g_yoshi_drawing2_stroke27_y[6] = {72, 70, 66, 69, 73, 69};

extern const unsigned char g_mario_drawing1_stroke23_y[6] = {105, 110, 106, 102, 111, 112};

extern const unsigned char g_yoshi_drawing2_stroke26_x[6] = {189, 193, 197, 191, 191, 195};

extern const unsigned char g_mario_drawing3_stroke13_y[6] = {108, 111, 114, 118, 122, 126};

extern const unsigned char g_yoshi_drawing2_stroke26_y[6] = {43, 44, 43, 41, 45, 45};

extern const unsigned char g_mario_drawing3_stroke33_x[6] = {105, 105, 104, 103, 102, 103};

extern const unsigned char g_mario_drawing3_stroke30_x[6] = {107, 104, 104, 103, 102, 102};

extern const unsigned char g_mario_drawing3_stroke30_y[6] = {36, 39, 44, 49, 53, 57};

extern const unsigned char g_mario_drawing2_stroke10_y[6] = {79, 83, 88, 92, 96, 100};

extern const unsigned char g_mario_drawing3_stroke33_y[6] = {38, 43, 48, 53, 58, 54};

extern const unsigned char g_mario_drawing2_stroke10_x[6] = {90, 91, 90, 90, 90, 90};

extern const unsigned char g_mario_drawing3_stroke04_x[6] = {101, 97, 96, 96, 96, 100};

extern const unsigned char g_mario_drawing3_stroke04_y[6] = {94, 96, 100, 104, 108, 109};

extern const unsigned char g_yoshi_drawing2_stroke27_x[6] = {197, 200, 203, 200, 198, 201};

extern const unsigned char g_yoshi_drawing3_stroke31_y[7] = {33, 29, 25, 26, 30, 28, 31};

extern const unsigned char g_mario_drawing3_stroke01_y[7] = {93, 92, 96, 100, 104, 108, 111};

extern const unsigned char g_yoshi_drawing3_stroke31_x[7] = {242, 246, 248, 244, 240, 246, 242};

extern const unsigned char g_mario_drawing1_stroke28_x[7] = {171, 171, 171, 168, 169, 169, 170};

extern const unsigned char g_mario_drawing3_stroke24_y[7] = {148, 152, 148, 151, 147, 150, 146};

extern const unsigned char g_mario_drawing3_stroke07_x[7] = {99, 99, 96, 93, 91, 95, 99};

extern const unsigned char g_mario_drawing3_stroke07_y[7] = {83, 79, 76, 79, 83, 80, 81};

extern const unsigned char g_mario_drawing3_stroke01_x[7] = {129, 125, 123, 122, 121, 121, 124};

extern const unsigned char g_mario_drawing1_stroke27_y[7] = {104, 100, 105, 95, 91, 96, 92};

extern const unsigned char g_mario_drawing1_stroke27_x[7] = {89, 88, 87, 87, 87, 85, 86};

extern const unsigned char g_yoshi_drawing3_stroke25_x[7] = {187, 187, 183, 182, 185, 190, 187};

extern const unsigned char g_yoshi_drawing3_stroke29_x[7] = {243, 246, 243, 243, 247, 243, 248};

extern const unsigned char g_mario_drawing3_stroke32_y[7] = {56, 57, 57, 57, 55, 54, 53};

extern const unsigned char g_mario_drawing3_stroke32_x[7] = {114, 110, 106, 111, 107, 103, 99};

extern const unsigned char g_mario_drawing1_stroke04_y[7] = {97, 95, 98, 102, 110, 114, 116};

extern const unsigned char g_mario_drawing1_stroke04_x[7] = {119, 115, 111, 109, 109, 110, 114};

extern const unsigned char g_yoshi_drawing3_stroke29_y[7] = {75, 72, 69, 73, 74, 70, 70};

extern const unsigned char g_mario_drawing3_stroke24_x[7] = {116, 115, 115, 111, 113, 109, 109};

extern const unsigned char g_yoshi_drawing3_stroke25_y[7] = {39, 35, 35, 39, 42, 43, 40};

extern const unsigned char g_mario_drawing1_stroke28_y[7] = {94, 104, 110, 113, 107, 102, 106};

extern const unsigned char g_mario_drawing2_stroke09_x[8] = {100, 99, 97, 93, 90, 90, 93, 97};

extern const unsigned char g_yoshi_drawing3_stroke28_y[8] = {96, 90, 86, 90, 95, 95, 89, 94};

extern const unsigned char g_mario_drawing1_stroke24_x[8] = {85, 90, 91, 90, 90, 88, 85, 89};

extern const unsigned char g_mario_drawing2_stroke09_y[8] = {83, 79, 75, 74, 78, 82, 79, 79};

extern const int g_mario_drawing1_stroke25_progress[2] = {0, 19};

extern const unsigned char g_mario_drawing1_stroke24_y[8] = {113, 110, 106, 102, 96, 89, 92, 89};

extern const int g_mario_drawing1_stroke26_progress[2] = {0, 12};

extern const unsigned char g_mario_drawing3_stroke16_x[8] = {169, 170, 173, 176, 171, 166, 162, 159};

extern const int g_mario_drawing1_stroke16_progress[2] = {0, 7};

extern const int g_mario_drawing2_stroke33_progress[2] = {1, 22};

extern const unsigned char g_mario_drawing3_stroke08_y[8] = {80, 85, 89, 94, 98, 102, 106, 110};

extern const unsigned char g_mario_drawing3_stroke16_y[8] = {133, 138, 142, 145, 146, 146, 144, 141};

extern const unsigned char g_mario_drawing3_stroke35_y[8] = {74, 77, 81, 82, 79, 75, 74, 74};

extern const unsigned char g_yoshi_drawing3_stroke28_x[8] = {231, 232, 230, 229, 230, 234, 233, 233};

extern const unsigned char g_yoshi_drawing3_stroke23_y[8] = {21, 16, 12, 8, 8, 13, 17, 14};

extern const unsigned char g_mario_drawing3_stroke08_x[8] = {90, 91, 90, 90, 90, 89, 89, 89};

extern const unsigned char g_mario_drawing3_stroke35_x[8] = {51, 48, 48, 53, 56, 56, 51, 47};

extern const unsigned char g_mario_drawing1_stroke05_x[8] = {121, 117, 113, 112, 113, 117, 120, 116};

extern const unsigned char g_mario_drawing1_stroke05_y[8] = {100, 99, 102, 106, 110, 112, 108, 109};

extern const unsigned char g_yoshi_drawing3_stroke23_x[8] = {232, 234, 235, 237, 233, 231, 230, 234};

extern const int g_mario_drawing2_stroke04_progress[2] = {1, 7};

extern const unsigned char g_yoshi_drawing1_stroke03_y[8] = {50, 46, 43, 42, 45, 49, 53, 57};

extern const unsigned char g_yoshi_drawing1_stroke03_x[8] = {134, 132, 129, 125, 122, 120, 119, 118};

extern const unsigned char g_yoshi_drawing3_stroke24_x[9] = {208, 209, 207, 205, 204, 205, 208, 209, 206};

extern const unsigned char g_mario_drawing3_stroke23_x[9] = {105, 109, 113, 117, 118, 116, 112, 109, 108};

extern const unsigned char g_yoshi_drawing3_stroke24_y[9] = {24, 20, 16, 12, 16, 21, 25, 21, 18};

extern const unsigned char g_mario_drawing3_stroke31_y[9] = {55, 54, 53, 53, 57, 59, 58, 58, 59};

extern const unsigned char g_yoshi_drawing1_stroke10_x[9] = {113, 117, 121, 125, 128, 131, 133, 135, 135};

extern const unsigned char g_yoshi_drawing1_stroke10_y[9] = {139, 140, 140, 138, 135, 132, 128, 124, 120};

extern const unsigned char g_mario_drawing3_stroke23_y[9] = {146, 143, 143, 146, 150, 154, 153, 149, 145};

extern const unsigned char g_mario_drawing3_stroke26_y[9] = {136, 140, 140, 144, 140, 143, 139, 141, 137};

extern const unsigned char g_mario_drawing3_stroke26_x[9] = {97, 95, 91, 89, 90, 86, 88, 84, 87};

extern const unsigned char g_mario_drawing3_stroke31_x[9] = {104, 108, 113, 117, 116, 112, 108, 104, 100};

extern const unsigned char g_mario_drawing2_stroke01_y[9] = {94, 92, 93, 97, 101, 105, 109, 112, 111};

extern const unsigned char g_mario_drawing2_stroke01_x[9] = {131, 127, 123, 120, 119, 119, 121, 124, 128};

extern const unsigned char g_mario_drawing2_stroke18_y[10] = {107, 104, 105, 108, 112, 116, 120, 124, 128, 127};

extern const unsigned char g_mario_drawing2_stroke18_x[10] = {184, 181, 177, 174, 172, 171, 170, 170, 172, 176};

extern const unsigned char g_mario_drawing3_stroke06_x[10] = {133, 133, 131, 127, 122, 120, 119, 122, 126, 130};

extern const unsigned char g_mario_drawing3_stroke06_y[10] = {87, 83, 79, 76, 77, 81, 85, 81, 79, 81};

extern const unsigned char g_yoshi_drawing1_stroke07_x[10] = {136, 134, 130, 126, 123, 121, 119, 118, 118, 118};

extern const unsigned char g_yoshi_drawing1_stroke07_y[10] = {37, 33, 33, 35, 38, 42, 46, 50, 54, 58};

extern const unsigned char g_mario_drawing1_stroke02_x[10] = {141, 145, 147, 146, 142, 139, 139, 140, 144, 140};

extern const unsigned char g_mario_drawing1_stroke02_y[10] = {111, 108, 104, 100, 99, 102, 106, 110, 109, 108};

extern const unsigned char g_yoshi_drawing3_stroke27_y[10] = {95, 91, 95, 99, 95, 90, 95, 99, 98, 94};

extern const unsigned char g_mario_drawing1_stroke09_x[10] = {141, 138, 129, 125, 117, 119, 123, 127, 135, 141};

extern const unsigned char g_mario_drawing1_stroke09_y[10] = {145, 148, 150, 150, 148, 152, 154, 153, 153, 147};

extern const unsigned char g_yoshi_drawing3_stroke27_x[10] = {207, 210, 205, 204, 208, 210, 206, 205, 210, 210};

extern const unsigned char g_mario_drawing2_stroke27_x[11] = {174, 176, 180, 179, 175, 171,
                                               170, 171, 167, 163, 159};

extern const unsigned char g_mario_drawing2_stroke27_y[11] = {134, 138, 138, 142, 143, 141,
                                               145, 149, 148, 146, 145};

extern const unsigned char g_mario_drawing2_stroke06_y[11] = {105, 101, 96, 92, 88, 85, 88, 92, 96, 100, 104};

extern const unsigned char g_mario_drawing2_stroke06_x[11] = {100, 102, 101, 100, 100, 97, 94, 92, 92, 92, 93};

extern const unsigned char g_yoshi_drawing1_stroke09_x[11] = {106, 108, 111, 115, 119, 123,
                                               127, 131, 135, 138, 141};

extern const unsigned char g_yoshi_drawing1_stroke09_y[11] = {142, 143, 147, 149, 151, 151,
                                               150, 148, 145, 142, 139};

extern const unsigned char g_yoshi_drawing1_stroke13_x[11] = {174, 176, 178, 179, 179, 178,
                                               177, 178, 182, 186, 187};

extern const unsigned char g_yoshi_drawing1_stroke13_y[11] = {60, 64, 68, 72, 76, 80, 84, 88, 89, 91, 95};

extern const unsigned char g_mario_drawing2_stroke15_y[12] = {142, 143, 142, 140, 138, 142,
                                               146, 150, 152, 151, 148, 144};

extern const unsigned char g_mario_drawing2_stroke25_x[12] = {118, 117, 115, 114, 112, 109,
                                               108, 104, 102, 101, 100, 99};

extern const int g_yoshi_drawing1_stroke05_progress[3] = {1, 13, 20};

extern const int g_mario_drawing1_stroke29_progress[3] = {0, 19, 22};

extern const int g_mario_drawing1_stroke19_progress[3] = {0, 7, 11};

extern const int g_mario_drawing3_stroke05_progress[3] = {1, 6, 9};

extern const int g_yoshi_drawing2_stroke23_progress[3] = {1, 7, 15};

extern const int g_mario_drawing3_stroke14_progress[3] = {1, 11, 37};

extern const int g_mario_drawing3_stroke19_progress[3] = {1, 12, 18};

extern const unsigned char g_mario_drawing1_stroke01_x[12] = {142, 146, 149, 150, 149, 147,
                                               143, 139, 136, 136, 137, 140};

extern const unsigned char g_mario_drawing1_stroke01_y[12] = {113, 112, 109, 105, 101, 97,
                                               96,  99,  102, 106, 110, 113};

extern const int g_yoshi_drawing2_stroke31_progress[3] = {1, 8, 14};

extern const unsigned char g_mario_drawing2_stroke25_y[12] = {56, 52, 48, 44, 40, 43, 47, 44, 40, 44, 48, 52};

extern const unsigned char g_mario_drawing2_stroke15_x[12] = {96,  100, 104, 108, 112, 114,
                                               115, 114, 110, 106, 103, 101};

extern const int g_mario_drawing2_stroke13_progress[3] = {1, 18, 24};

extern const unsigned char g_mario_drawing1_stroke11_x[12] = {118, 114, 110, 106, 102, 99,
                                               99,  103, 107, 111, 115, 117};

extern const unsigned char g_mario_drawing1_stroke11_y[12] = {87, 79, 77, 76, 77, 80, 84, 83, 81, 81, 82, 86};

extern const unsigned char g_mario_drawing1_stroke13_x[12] = {167, 168, 168, 165, 169, 169,
                                               173, 173, 173, 172, 172, 171};

extern const unsigned char g_mario_drawing1_stroke13_y[12] = {88,  92,  101, 110, 113, 118,
                                               116, 108, 103, 99,  95,  91};

extern const int g_mario_drawing1_stroke15_progress[3] = {0, 9, 14};

extern const unsigned char g_mario_drawing1_stroke17_x[12] = {90, 90, 92, 91, 88, 87, 84, 84, 85, 85, 86, 86};

extern const unsigned char g_mario_drawing1_stroke17_y[12] = {88,  98,  106, 110, 114, 118,
                                               115, 111, 106, 102, 98,  94};

extern const unsigned char g_mario_drawing2_stroke26_y[13] = {54, 55, 51, 46, 43, 47, 51, 47, 43, 47, 52, 56, 52};

extern const unsigned char g_mario_drawing1_stroke18_y[13] = {105, 101, 97,  95,  96,  99, 103,
                                               112, 117, 121, 129, 130, 128};

extern const unsigned char g_mario_drawing2_stroke26_x[13] = {118, 114, 113, 112, 109, 108, 105,
                                               102, 101, 100, 99,  97,  97};

extern const unsigned char g_mario_drawing1_stroke10_x[13] = {138, 144, 147, 151, 155, 158, 159,
                                               155, 151, 146, 142, 139, 137};

extern const unsigned char g_mario_drawing1_stroke10_y[13] = {88, 80, 77, 77, 79, 82, 86, 83, 81, 80, 82, 86, 90};

extern const unsigned char g_mario_drawing1_stroke14_x[13] = {172, 174, 177, 181, 184, 185, 184,
                                               184, 182, 180, 177, 173, 169};

extern const unsigned char g_mario_drawing1_stroke14_y[13] = {106, 102, 98,  97,  100, 104, 108,
                                               112, 120, 124, 127, 128, 127};

extern const unsigned char g_mario_drawing1_stroke18_x[13] = {84, 84, 83, 79, 75, 72, 71, 71, 72, 74, 80, 84, 88};

extern const unsigned char g_mario_drawing2_stroke20_y[14] = {91,  95,  99,  103, 106, 107, 110,
                                               114, 116, 120, 124, 124, 121, 117};

extern const unsigned char g_yoshi_drawing1_stroke01_x[14] = {153, 150, 146, 142, 139, 139, 138,
                                               140, 144, 148, 152, 155, 156, 156};

extern const unsigned char g_yoshi_drawing1_stroke01_y[14] = {58, 54, 53, 54, 57, 61, 65,
                                               69, 70, 69, 67, 63, 59, 55};

extern const unsigned char g_mario_drawing3_stroke03_y[14] = {108, 103, 99, 95,  91,  87,  88,
                                               91,  95,  99, 103, 107, 109, 109};

extern const unsigned char g_mario_drawing3_stroke15_y[14] = {88,  91,  95,  99,  103, 107, 111,
                                               115, 115, 115, 116, 113, 110, 106};

extern const unsigned char g_mario_drawing3_stroke21_y[14] = {103, 102, 98, 94, 90, 86, 82,
                                               77,  72,  69, 65, 62, 60, 58};

extern const unsigned char g_mario_drawing3_stroke21_x[14] = {180, 185, 187, 189, 189, 189, 187,
                                               186, 182, 179, 176, 172, 168, 164};

extern const unsigned char g_mario_drawing3_stroke34_x[14] = {51, 53, 54, 56, 56, 56, 56,
                                               55, 51, 49, 49, 49, 50, 51};

extern const unsigned char g_mario_drawing3_stroke34_y[14] = {65, 60, 55, 50, 45, 41, 37,
                                               33, 33, 38, 45, 51, 57, 63};

extern const unsigned char g_mario_drawing3_stroke15_x[14] = {154, 156, 156, 156, 155, 154, 152,
                                               150, 146, 150, 154, 157, 161, 164};

extern const unsigned char g_mario_drawing3_stroke03_x[14] = {102, 102, 103, 102, 102, 100, 96,
                                               93,  92,  91,  92,  93,  97,  101};

extern const unsigned char g_mario_drawing2_stroke20_x[14] = {157, 160, 160, 158, 155, 151, 148,
                                               149, 153, 155, 156, 160, 163, 163};

extern const unsigned char g_mario_drawing2_stroke05_y[15] = {85, 81, 78, 77, 77, 78, 82, 86,
                                               90, 86, 82, 79, 79, 81, 84};

extern const unsigned char g_yoshi_drawing1_stroke12_y[15] = {102, 100, 98, 96,  95,  94,  94, 94,
                                               94,  96,  99, 102, 106, 110, 117};

extern const unsigned char g_yoshi_drawing1_stroke12_x[15] = {143, 147, 151, 155, 159, 163, 167, 171,
                                               175, 179, 182, 185, 186, 187, 187};

extern const unsigned char g_mario_drawing2_stroke05_x[15] = {136, 134, 131, 127, 123, 119, 117, 115,
                                               114, 115, 117, 120, 124, 128, 131};

extern const int g_yoshi_drawing1_stroke04_progress[4] = {1, 14, 21, 31};

extern const int g_yoshi_drawing2_stroke25_progress[4] = {1, 8, 14, 20};

extern const int g_mario_drawing2_stroke19_progress[4] = {1, 9, 14, 18};

extern const int g_yoshi_drawing1_stroke19_progress[4] = {1, 14, 25, 40};

extern const int g_yoshi_drawing2_stroke30_progress[4] = {1, 7, 10, 12};

extern const unsigned char g_mario_drawing1_stroke00_x[16] = {147, 151, 154, 155, 155, 153, 149, 145,
                                               141, 138, 136, 136, 137, 139, 143, 147};

extern const unsigned char g_mario_drawing1_stroke00_y[16] = {118, 116, 112, 108, 100, 92,  89,  89,
                                               91,  94,  98,  106, 110, 114, 116, 117};

extern const unsigned char g_mario_drawing1_stroke08_x[16] = {111, 108, 108, 104, 106, 103, 103, 105,
                                               99,  101, 104, 100, 100, 97,  98,  94};

extern const unsigned char g_mario_drawing1_stroke08_y[16] = {140, 143, 139, 141, 133, 137, 133, 129,
                                               135, 130, 126, 129, 124, 127, 123, 124};

extern const int g_mario_drawing2_stroke07_progress[4] = {1, 20, 28, 35};

extern const unsigned char g_mario_drawing1_stroke21_y[17] = {62, 60, 56, 52, 48, 44, 40, 37, 35,
                                               34, 34, 35, 41, 49, 57, 63, 63};

extern const unsigned char g_mario_drawing1_stroke21_x[17] = {141, 145, 148, 149, 149, 147, 144, 141, 137,
                                               133, 125, 121, 113, 109, 109, 117, 121};

extern const unsigned char g_mario_drawing3_stroke27_x[17] = {161, 158, 162, 166, 163, 159, 164, 168, 165,
                                               162, 158, 162, 167, 165, 170, 167, 172};

extern const unsigned char g_mario_drawing3_stroke27_y[17] = {135, 139, 136, 135, 139, 142, 138, 137, 141,
                                               144, 146, 143, 139, 144, 141, 145, 142};

extern const unsigned char g_mario_drawing1_stroke03_x[17] = {120, 121, 119, 117, 113, 109, 103, 101, 102,
                                               102, 104, 107, 111, 115, 118, 120, 120};

extern const unsigned char g_mario_drawing1_stroke03_y[17] = {107, 103, 95,  91,  89,  88,  94,  102, 106,
                                               110, 114, 117, 118, 116, 113, 109, 105};

extern const unsigned char g_mario_drawing2_stroke30_y[18] = {
    140, 137, 137, 141, 136, 141, 137, 141, 145, 141, 137, 141, 145, 141, 144, 145, 143, 139,
};

extern const unsigned char g_mario_drawing3_stroke00_x[18] = {
    121, 125, 128, 129, 130, 131, 131, 129, 126, 122, 119, 117, 116, 116, 116, 117, 120, 124,
};

extern const unsigned char g_mario_drawing3_stroke00_y[18] = {113, 114, 111, 107, 103, 99,  94,  90,  87,
                                               87,  90,  94,  99,  103, 107, 111, 114, 113};

extern const unsigned char g_mario_drawing2_stroke30_x[18] = {
    174, 174, 170, 170, 168, 167, 164, 164, 165, 163, 162, 162, 163, 160, 157, 161, 165, 167,
};

extern const unsigned char g_yoshi_drawing1_stroke06_x[19] = {
    168, 171, 172, 174, 174, 173, 173, 171, 169, 166, 161, 157, 153, 148, 144, 140, 137, 136, 135,
};

extern const unsigned char g_yoshi_drawing1_stroke06_y[19] = {71, 66, 62, 58, 54, 50, 46, 42, 38, 34,
                                               31, 29, 28, 28, 30, 32, 35, 39, 43};

extern const unsigned char g_mario_drawing3_stroke22_x[19] = {
    118, 121, 123, 123, 124, 123, 122, 119, 115, 111, 107, 103, 101, 99, 97, 96, 96, 96, 98,
};

extern const unsigned char g_mario_drawing3_stroke22_y[19] = {64, 60, 56, 52, 48, 43, 38, 35, 33, 32,
                                               33, 35, 39, 43, 47, 51, 55, 59, 63};

extern const unsigned char g_mario_drawing3_stroke28_x[19] = {
    169, 165, 161, 158, 161, 164, 161, 158, 158, 161, 158, 155, 157, 158, 159, 157, 155, 152, 150,
};

extern const unsigned char g_mario_drawing3_stroke28_y[19] = {101, 99, 97,  93,  99,  103, 99,  96,  101, 106,
                                               102, 98, 103, 107, 111, 107, 112, 117, 113};

extern const unsigned char g_mario_drawing1_stroke07_x[19] = {
    147, 151, 150, 148, 150, 153, 152, 150, 152, 154, 154, 153, 154, 155, 158, 159, 155, 153, 156,
};

extern const unsigned char g_mario_drawing1_stroke07_y[19] = {
    138, 140, 136, 132, 137, 134, 130, 126, 135, 131, 127, 123, 127, 122, 119, 123, 126, 130, 126,
};

extern const unsigned char g_mario_drawing1_stroke22_y[20] = {56, 47, 42, 41, 45, 42, 39, 47, 51, 55,
                                               53, 49, 45, 47, 50, 47, 43, 52, 56, 56};

extern const int g_mario_drawing2_stroke16_progress[5] = {1, 15, 21, 35, 47};

extern const int g_yoshi_drawing3_stroke30_progress[5] = {1, 7, 11, 13, 17};

extern const unsigned char g_mario_drawing2_stroke24_x[20] = {
    114, 118, 121, 123, 124, 124, 123, 121, 118, 114, 110, 106, 102, 99, 96, 95, 94, 94, 96, 99,
};

extern const unsigned char g_mario_drawing2_stroke24_y[20] = {64, 61, 58, 54, 50, 46, 42, 38, 35, 34,
                                               34, 34, 36, 39, 43, 47, 51, 55, 59, 62};

extern const int g_mario_drawing3_stroke02_progress[5] = {1, 10, 14, 19, 43};

extern const int g_yoshi_drawing1_stroke02_progress[5] = {1, 14, 21, 28, 37};

extern const unsigned char g_mario_drawing3_stroke09_x[20] = {104, 100, 96, 92, 88, 84,  81,  78,  77,  77,
                                               80,  84,  88, 92, 97, 101, 106, 109, 113, 116};

extern const unsigned char g_mario_drawing3_stroke09_y[20] = {
    114, 111, 111, 110, 110, 113, 116, 120, 124, 128,
    131, 134, 135, 135, 135, 134, 132, 129, 127, 123,
};

extern const unsigned char g_mario_drawing3_stroke11_y[20] = {
    144, 147, 149, 152, 156, 159, 161, 164, 164, 165,
    164, 162, 160, 156, 153, 150, 147, 144, 142, 138,
};

extern const unsigned char g_mario_drawing3_stroke17_x[20] = {
    171, 166, 162, 159, 155, 151, 147, 143, 139, 134,
    130, 126, 122, 118, 114, 110, 106, 102, 98,  94,
};

extern const unsigned char g_mario_drawing3_stroke17_y[20] = {95, 95, 94, 91, 89, 86, 84, 81, 78, 76,
                                               74, 72, 71, 70, 69, 69, 69, 69, 70, 71};

extern const int g_yoshi_drawing2_stroke28_progress[5] = {1, 6, 9, 12, 15};

extern const int g_mario_drawing3_stroke29_progress[5] = {1, 12, 15, 17, 20};

extern const int g_yoshi_drawing1_stroke16_progress[5] = {1, 10, 13, 27, 31};

extern const unsigned char g_yoshi_drawing1_stroke17_x[20] = {
    133, 130, 127, 124, 128, 130, 132, 129, 125, 122,
    118, 124, 128, 131, 132, 132, 133, 132, 132, 133,
};

extern const unsigned char g_yoshi_drawing1_stroke17_y[20] = {
    125, 130, 133, 136, 133, 129, 125, 129, 133, 136,
    139, 136, 133, 129, 125, 126, 122, 126, 130, 126,
};

extern const int g_yoshi_drawing2_stroke29_progress[5] = {1, 7, 12, 14, 18};

extern const int g_yoshi_drawing1_stroke18_progress[5] = {1, 13, 18, 29, 34};

extern const int g_yoshi_drawing3_stroke21_progress[5] = {1, 8, 11, 21, 26};

extern const int g_yoshi_drawing3_stroke22_progress[5] = {1, 15, 27, 31, 46};

extern const unsigned char g_mario_drawing3_stroke11_x[20] = {
    92, 95, 99, 102, 104, 107, 111, 115, 119, 124, 128, 132, 136, 139, 142, 145, 148, 152, 156, 159,
};

extern const int g_yoshi_drawing3_stroke26_progress[5] = {1, 8, 13, 17, 20};

extern const int g_mario_drawing2_stroke02_progress[5] = {1, 24, 38, 57, 79};

extern const int g_mario_drawing2_stroke03_progress[5] = {1, 12, 23, 29, 39};

extern const unsigned char g_mario_drawing1_stroke22_x[20] = {
    142, 138, 137, 133, 130, 126, 123, 119, 117, 116,
    120, 122, 123, 127, 130, 133, 134, 138, 139, 143,
};

extern const unsigned char g_mario_drawing2_stroke14_y[21] = {
    149, 153, 156, 158, 160, 162, 162, 162, 162, 161, 158,
    155, 153, 152, 150, 148, 145, 142, 139, 136, 132,
};

extern const unsigned char g_mario_drawing2_stroke14_x[21] = {
    96,  98,  101, 105, 109, 113, 117, 121, 125, 129, 133,
    136, 140, 144, 148, 152, 155, 159, 162, 165, 166,
};

extern const unsigned char g_mario_drawing3_stroke12_x[22] = {
    156, 157, 159, 161, 164, 166, 170, 174, 178, 182, 183,
    184, 183, 182, 181, 179, 176, 173, 169, 165, 161, 159,
};

extern const unsigned char g_mario_drawing3_stroke12_y[22] = {
    122, 118, 114, 110, 107, 103, 100, 98,  98,  99,  103,
    107, 111, 115, 119, 123, 127, 131, 134, 135, 135, 131,
};

extern const unsigned char g_yoshi_drawing1_stroke14_x[22] = {
    173, 175, 177, 178, 176, 175, 175, 176, 177, 175, 173,
    172, 173, 174, 175, 173, 171, 170, 170, 168, 172, 174,
};

extern const unsigned char g_yoshi_drawing1_stroke14_y[22] = {62, 66, 71, 75, 69, 65, 69, 75, 79, 74, 69,
                                               65, 69, 73, 78, 74, 68, 64, 69, 74, 77, 81};

extern const unsigned char g_mario_drawing2_stroke00_x[22] = {
    132, 132, 131, 130, 127, 123, 119, 116, 115, 114, 114,
    114, 115, 118, 122, 126, 129, 131, 132, 132, 133, 132,
};

extern const unsigned char g_mario_drawing2_stroke00_y[22] = {
    101, 97,  93,  89,  86,  87,  90,  93,  97,  101, 105,
    109, 113, 116, 118, 117, 114, 110, 106, 102, 98,  94,
};

extern const unsigned char g_mario_drawing2_stroke17_x[23] = {
    163, 165, 166, 168, 170, 172, 176, 180, 184, 188, 190, 191,
    191, 191, 190, 188, 186, 183, 180, 176, 172, 168, 165,
};

extern const unsigned char g_mario_drawing2_stroke17_y[23] = {
    119, 115, 111, 107, 103, 99,  96,  96,  96,  99,  103, 107,
    111, 115, 119, 123, 127, 130, 133, 135, 136, 133, 128,
};

extern const unsigned char g_mario_drawing2_stroke21_y[24] = {
    99, 96, 93, 90, 87, 86, 86, 85, 83, 81, 79, 78, 76, 74, 73, 72, 70, 71, 71, 69, 69, 69, 70, 72,
};

extern const int g_mario_drawing1_stroke23_progress[6] = {0, 15, 22, 24, 32, 38};

extern const unsigned char g_mario_drawing2_stroke21_x[24] = {
    172, 168, 165, 161, 157, 153, 149, 145, 141, 137, 132, 128,
    124, 120, 116, 112, 108, 104, 100, 96,  92,  88,  84,  80,
};

extern const int g_mario_drawing3_stroke04_progress[6] = {1, 12, 17, 21, 25, 31};

extern const int g_mario_drawing3_stroke13_progress[6] = {1, 10, 12, 15, 20, 26};

extern const int g_yoshi_drawing2_stroke26_progress[6] = {1, 5, 8, 11, 16, 18};

extern const int g_yoshi_drawing2_stroke27_progress[6] = {1, 5, 7, 12, 14, 17};

extern const int g_mario_drawing3_stroke30_progress[6] = {1, 15, 22, 25, 28, 33};

extern const int g_mario_drawing3_stroke33_progress[6] = {1, 11, 12, 13, 14, 822};

extern const int g_mario_drawing2_stroke10_progress[6] = {1, 8, 11, 15, 18, 23};

extern const unsigned char g_mario_drawing1_stroke12_x[24] = {
    87,  86,  86,  87,  90,  96,  100, 104, 110, 118, 122, 126,
    130, 138, 146, 149, 152, 156, 160, 166, 169, 171, 171, 170,
};

extern const unsigned char g_mario_drawing1_stroke12_y[24] = {
    121, 125, 133, 137, 141, 147, 150, 152, 158, 164, 164, 166,
    166, 164, 160, 156, 153, 151, 148, 142, 139, 131, 123, 119,
};

extern const unsigned char g_mario_drawing2_stroke11_x[25] = {
    104, 100, 96, 92, 88, 84, 80,  76,  73,  72,  71,  71,  73,
    75,  79,  83, 87, 92, 96, 100, 104, 108, 111, 114, 114,
};

extern const unsigned char g_mario_drawing2_stroke11_y[25] = {
    109, 106, 104, 103, 103, 104, 105, 107, 111, 115, 119, 123, 127,
    131, 134, 136, 136, 137, 137, 136, 134, 132, 129, 125, 121,
};

extern const unsigned char g_mario_drawing2_stroke12_x[25] = {
    115, 119, 123, 127, 131, 134, 138, 138, 138, 135, 132, 127, 123,
    120, 116, 112, 108, 104, 100, 97,  94,  90,  86,  84,  80,
};

extern const unsigned char g_mario_drawing2_stroke12_y[25] = {
    123, 125, 124, 124, 123, 119, 117, 121, 125, 129, 132, 133, 135,
    138, 139, 136, 139, 140, 139, 136, 139, 141, 140, 136, 137,
};

extern const unsigned char g_yoshi_drawing2_stroke22_x[26] = {
    216, 219, 216, 216, 216, 214, 212, 213, 213, 210, 209, 210, 211,
    211, 210, 210, 209, 210, 213, 213, 214, 216, 219, 217, 213, 211,
};

extern const unsigned char g_yoshi_drawing2_stroke22_y[26] = {
    28, 34, 30, 35, 40, 36, 31, 36, 40, 35, 29, 34, 40,
    45, 41, 35, 40, 46, 43, 36, 40, 46, 43, 47, 41, 45,
};

extern const unsigned char g_mario_drawing3_stroke10_x[26] = {
    114, 117, 121, 125, 129, 133, 136, 137, 136, 134, 131, 127, 123,
    119, 115, 111, 107, 103, 100, 97,  93,  89,  85,  82,  86,  90,
};

extern const unsigned char g_mario_drawing3_stroke10_y[26] = {
    124, 125, 126, 126, 125, 123, 120, 124, 128, 132, 135, 138, 139,
    139, 138, 137, 135, 134, 138, 141, 142, 142, 142, 139, 138, 137,
};

extern const unsigned char g_mario_drawing3_stroke20_x[26] = {
    163, 163, 161, 159, 156, 154, 150, 146, 143, 139, 135, 131, 127,
    122, 118, 114, 110, 106, 103, 100, 98,  96,  94,  93,  92,  91,
};

extern const unsigned char g_mario_drawing3_stroke20_y[26] = {
    59, 55, 51, 47, 44, 40, 36, 33, 30, 27, 25, 24, 24,
    23, 24, 25, 27, 29, 33, 37, 41, 45, 49, 53, 57, 61,
};

extern const unsigned char g_yoshi_drawing1_stroke15_x[26] = {
    152, 153, 150, 152, 153, 150, 148, 144, 147, 142, 147, 143, 140,
    143, 147, 150, 150, 150, 147, 143, 140, 142, 139, 139, 140, 144,
};

extern const unsigned char g_yoshi_drawing1_stroke15_y[26] = {
    59, 64, 67, 63, 59, 63, 67, 69, 65, 67, 63, 66, 63,
    66, 66, 63, 58, 63, 66, 64, 61, 57, 60, 64, 68, 68,
};

extern const unsigned char g_yoshi_drawing1_stroke00_x[27] = {
    157, 158, 159, 158, 157, 155, 154, 153, 151, 148, 144, 140, 137, 134,
    133, 132, 131, 132, 132, 133, 135, 139, 143, 147, 151, 155, 158,
};

extern const unsigned char g_yoshi_drawing1_stroke00_y[27] = {
    78, 73, 69, 65, 61, 57, 53, 49, 45, 42, 41, 41, 44, 48,
    52, 56, 60, 64, 68, 72, 76, 77, 79, 79, 77, 75, 72,
};

extern const int g_yoshi_drawing3_stroke29_progress[7] = {1, 6, 8, 13, 16, 21, 26};

extern const int g_yoshi_drawing3_stroke31_progress[7] = {1, 6, 8, 11, 13, 18, 26};

extern const int g_mario_drawing1_stroke27_progress[7] = {0, 16, 21, 28, 31, 35, 41};

extern const int g_mario_drawing1_stroke28_progress[7] = {0, 8, 10, 13, 17, 19, 25};

extern const unsigned char g_yoshi_drawing2_stroke20_x[28] = {
    207, 207, 208, 207, 207, 207, 209, 211, 215, 219, 222, 221, 220, 218,
    220, 224, 229, 233, 234, 234, 232, 229, 225, 221, 217, 213, 209, 205,
};

extern const unsigned char g_yoshi_drawing2_stroke20_y[28] = {
    53, 48, 44, 40, 36, 31, 26, 22, 21, 22, 25, 30, 34, 38,
    34, 32, 31, 34, 38, 42, 46, 49, 51, 52, 52, 52, 54, 56,
};

extern const int g_mario_drawing3_stroke01_progress[7] = {1, 12, 17, 21, 26, 32, 42};

extern const int g_mario_drawing3_stroke07_progress[7] = {1, 9, 16, 21, 26, 40, 45};

extern const int g_mario_drawing3_stroke24_progress[7] = {1, 17, 29, 38, 47, 55, 63};

extern const int g_mario_drawing3_stroke32_progress[7] = {1, 9, 11, 18, 23, 24, 25};

extern const int g_mario_drawing1_stroke04_progress[7] = {0, 14, 21, 27, 40, 48, 59};

extern const int g_yoshi_drawing3_stroke25_progress[7] = {1, 7, 10, 14, 16, 18, 23};

extern const unsigned char g_mario_drawing2_stroke22_x[30] = {
    159, 155, 152, 148, 144, 140, 136, 132, 128, 124, 120, 116, 111, 107, 102,
    98,  94,  90,  86,  82,  78,  74,  71,  69,  70,  73,  77,  81,  85,  89,
};

extern const unsigned char g_mario_drawing2_stroke22_y[30] = {
    86, 85, 82, 79, 77, 76, 74, 73, 72, 70, 68, 67, 66, 64, 64,
    63, 63, 63, 62, 62, 63, 65, 68, 72, 76, 79, 81, 82, 83, 84,
};

extern const unsigned char g_mario_drawing2_stroke29_x[31] = {
    166, 166, 162, 158, 159, 162, 164, 165, 164, 162, 159, 160, 162, 163, 161, 158,
    155, 157, 158, 159, 160, 157, 155, 155, 157, 154, 152, 148, 150, 152, 149,
};

extern const unsigned char g_mario_drawing2_stroke29_y[31] = {
    104, 99,  93,  91,  96,  101, 106, 110, 106, 102, 97,  104, 110, 114, 109, 104,
    101, 107, 111, 115, 119, 115, 109, 115, 121, 117, 113, 108, 113, 118, 115,
};

extern const unsigned char g_mario_drawing3_stroke18_x[31] = {
    171, 167, 162, 159, 155, 152, 147, 142, 138, 133, 129, 125, 121, 117, 113, 109,
    104, 100, 96,  91,  86,  82,  78,  74,  70,  68,  68,  72,  76,  80,  84,
};

extern const unsigned char g_mario_drawing3_stroke18_y[31] = {
    94, 93, 89, 86, 83, 80, 77, 74, 71, 68, 67, 65, 64, 63, 62, 62,
    61, 61, 61, 62, 63, 64, 65, 68, 71, 75, 79, 81, 81, 82, 81,
};

extern const unsigned char g_yoshi_drawing1_stroke11_x[31] = {
    168, 171, 173, 175, 177, 180, 184, 187, 189, 190, 191, 191, 191, 190, 189, 188,
    186, 183, 180, 177, 173, 169, 165, 160, 155, 151, 147, 143, 139, 135, 131,
};

extern const unsigned char g_yoshi_drawing1_stroke11_y[31] = {
    71,  74,  78,  82,  86,  89,  92,  96,  100, 104, 109, 113, 117, 121, 125, 129,
    133, 137, 140, 143, 145, 148, 149, 151, 152, 152, 153, 152, 150, 149, 148,
};

extern const int g_mario_drawing2_stroke09_progress[8] = {1, 14, 24, 33, 46, 50, 61, 71};

extern const int g_yoshi_drawing3_stroke28_progress[8] = {1, 7, 9, 12, 14, 19, 21, 27};

extern const int g_mario_drawing1_stroke24_progress[8] = {0, 9, 21, 24, 35, 49, 56, 63};

extern const int g_yoshi_drawing1_stroke03_progress[8] = {1, 16, 26, 36, 45, 53, 59, 63};

extern const int g_mario_drawing3_stroke08_progress[8] = {1, 9, 12, 15, 20, 25, 30, 38};

extern const int g_mario_drawing3_stroke16_progress[8] = {1, 11, 16, 24, 30, 33, 38, 64};

extern const int g_mario_drawing3_stroke35_progress[8] = {1, 9, 12, 15, 18, 20, 23, 25};

extern const int g_mario_drawing1_stroke05_progress[8] = {0, 9, 16, 22, 30, 44, 50, 66};

extern const int g_yoshi_drawing3_stroke23_progress[8] = {1, 9, 11, 13, 25, 29, 31, 41};

extern const unsigned char g_mario_drawing2_stroke28_x[33] = {
    135, 135, 131, 131, 132, 129, 125, 127, 127, 125, 122, 123, 123, 120, 118, 118, 120,
    120, 116, 114, 115, 115, 112, 111, 111, 111, 108, 108, 104, 102, 99,  95,  91,
};

extern const unsigned char g_mario_drawing2_stroke28_y[33] = {
    119, 125, 122, 126, 130, 125, 123, 128, 132, 128, 125, 130, 134, 129, 124, 128, 132,
    137, 131, 126, 132, 136, 132, 128, 133, 137, 132, 137, 136, 140, 137, 141, 140,
};

extern const unsigned char g_mario_drawing3_stroke25_x[35] = {
    134, 133, 132, 131, 131, 131, 128, 127, 125, 125, 126, 127, 124, 123, 122, 123, 123, 120,
    119, 117, 118, 118, 118, 118, 116, 115, 114, 114, 115, 115, 113, 111, 109, 110, 106,
};

extern const unsigned char g_mario_drawing3_stroke25_y[35] = {
    123, 127, 131, 135, 130, 126, 130, 135, 139, 135, 131, 127, 133, 138, 134, 130, 126, 131,
    136, 140, 136, 132, 128, 124, 128, 133, 138, 133, 128, 124, 128, 133, 138, 133, 135,
};

extern const int g_yoshi_drawing1_stroke10_progress[9] = {1, 19, 24, 29, 34, 40, 47, 57, 62};

extern const int g_mario_drawing3_stroke23_progress[9] = {1, 27, 33, 42, 47, 56, 63, 71, 81};

extern const int g_mario_drawing3_stroke26_progress[9] = {1, 11, 41, 45, 52, 77, 87, 96, 101};

extern const int g_mario_drawing3_stroke31_progress[9] = {1, 10, 13, 29, 37, 48, 50, 52, 54};

extern const int g_yoshi_drawing3_stroke24_progress[9] = {1, 10, 12, 15, 24, 27, 30, 33, 37};

extern const int g_mario_drawing2_stroke01_progress[9] = {1, 14, 25, 36, 45, 54, 63, 76, 85};

extern const unsigned char g_yoshi_drawing3_stroke20_x[37] = {
    226, 228, 228, 227, 223, 221, 217, 215, 210, 205, 201, 199, 201, 204, 206, 207, 205, 203, 202,
    206, 210, 214, 218, 221, 225, 227, 227, 227, 226, 230, 234, 238, 241, 239, 235, 231, 227,
};

extern const unsigned char g_yoshi_drawing3_stroke20_y[37] = {
    47, 41, 36, 31, 30, 34, 38, 42, 41, 40, 40, 44, 48, 52, 56, 60, 64, 68, 72,
    72, 69, 68, 71, 76, 78, 74, 69, 65, 61, 62, 61, 60, 57, 53, 52, 49, 47,
};

extern const unsigned char g_mario_drawing2_stroke23_x[38] = {
    186, 188, 189, 189, 189, 187, 185, 183, 180, 177, 174, 171, 167, 163, 160, 157, 154, 150, 147,
    143, 139, 135, 131, 126, 122, 118, 114, 110, 106, 102, 99,  95,  93,  91,  90,  88,  88,  88,
};

extern const unsigned char g_mario_drawing2_stroke23_y[38] = {
    97, 93, 88, 84, 80, 76, 72, 67, 63, 60, 57, 54, 51, 48, 45, 42, 39, 36, 33,
    31, 29, 28, 28, 28, 28, 28, 28, 28, 30, 31, 34, 37, 41, 45, 49, 53, 57, 61,
};

extern const int g_mario_drawing2_stroke18_progress[10] = {1, 9, 14, 18, 23, 28, 33, 38, 45, 49};

extern const int g_mario_drawing3_stroke06_progress[10] = {1, 7, 12, 18, 23, 26, 30, 37, 41, 45};

extern const int g_yoshi_drawing1_stroke07_progress[10] = {1, 20, 31, 38, 46, 53, 61, 68, 76, 83};

extern const int g_mario_drawing1_stroke02_progress[10] = {0, 8, 14, 20, 27, 36, 42, 48, 59, 69};

extern const int g_mario_drawing1_stroke09_progress[10] = {0, 17, 28, 34, 47, 66, 70, 74, 84, 93};

extern const int g_yoshi_drawing3_stroke27_progress[10] = {1, 10, 16, 18, 23, 25, 28, 29, 34, 36};

extern const unsigned char g_yoshi_drawing2_stroke21_x[42] = {
    227, 230, 230, 230, 229, 228, 226, 230, 232, 233, 232, 229, 226, 225,
    226, 227, 227, 226, 224, 224, 225, 225, 223, 222, 221, 219, 220, 221,
    221, 219, 217, 217, 217, 215, 214, 213, 214, 214, 212, 211, 210, 206,
};

extern const unsigned char g_yoshi_drawing2_stroke21_y[42] = {
    35, 38, 42, 47, 43, 38, 34, 35, 39, 43, 47, 44, 40, 35, 41, 47, 51, 45, 39, 44, 49,
    53, 48, 44, 40, 36, 42, 48, 52, 47, 42, 49, 53, 47, 43, 47, 52, 57, 51, 46, 50, 53,
};

extern const int g_mario_drawing2_stroke27_progress[11] = {1, 15, 18, 27, 32, 36, 49, 60, 65, 69, 88};

extern const int g_yoshi_drawing1_stroke09_progress[11] = {1, 23, 27, 31, 35, 38, 41, 46, 50, 54, 57};

extern const int g_yoshi_drawing1_stroke13_progress[11] = {1, 11, 16, 20, 24, 30, 37, 56, 65, 78, 86};

extern const int g_mario_drawing2_stroke06_progress[11] = {1, 13, 19, 24, 29, 40, 50, 58, 63, 69, 76};

extern const int g_mario_drawing2_stroke15_progress[12] = {1, 13, 17, 21, 34, 41, 45, 49, 54, 59, 66, 75};

extern const int g_mario_drawing2_stroke25_progress[12] = {1, 8, 11, 14, 18, 35, 37, 49, 55, 69, 72, 76};

extern const int g_mario_drawing1_stroke01_progress[12] = {0, 10, 16, 22, 29, 37, 46, 52, 60, 65, 70, 76};

extern const int g_mario_drawing1_stroke11_progress[12] = {0, 15, 20, 26, 32, 38, 41, 59, 63, 67, 71, 77};

extern const int g_mario_drawing1_stroke13_progress[12] = {0, 6, 12, 17, 34, 37, 50, 56, 59, 62, 65, 72};

extern const int g_mario_drawing1_stroke17_progress[12] = {0, 13, 24, 31, 37, 41, 57, 60, 64, 67, 70, 74};

extern const int g_mario_drawing2_stroke26_progress[13] = {1, 13, 18, 21, 34, 38, 42, 55, 58, 73, 76, 80, 88};

extern const unsigned char g_mario_drawing1_stroke06_x[52] = {
    148, 150, 149, 146, 143, 135, 127, 123, 115, 111, 107, 109, 112, 116, 120, 124, 132, 136,
    140, 144, 147, 152, 155, 159, 162, 161, 159, 156, 155, 155, 151, 147, 143, 135, 131, 128,
    124, 120, 116, 114, 110, 106, 102, 100, 100, 96,  94,  93,  94,  97,  101, 105,
};

extern const unsigned char g_mario_drawing1_stroke06_y[52] = {
    123, 127, 131, 135, 138, 142, 142, 142, 138, 136, 128, 120, 117, 116, 114, 113, 113, 114,
    116, 117, 120, 121, 118, 116, 119, 123, 127, 130, 134, 138, 141, 141, 140, 144, 144, 141,
    142, 145, 144, 140, 142, 142, 140, 136, 132, 130, 126, 122, 118, 121, 123, 124,
};

extern const int g_mario_drawing1_stroke10_progress[13] = {0, 22, 27, 33, 41, 45, 48, 61, 64, 69, 75, 80, 85};

extern const int g_mario_drawing1_stroke14_progress[13] = {0, 12, 18, 25, 33, 38, 42, 46, 55, 60, 64, 69, 80};

extern const int g_mario_drawing1_stroke18_progress[13] = {0, 10, 15, 21, 28, 33, 37, 45, 49, 54, 65, 71, 76};

extern const int g_mario_drawing2_stroke20_progress[14] = {1, 10, 14, 17, 22, 30, 42, 51, 60, 75, 82, 89, 93, 95};

extern const int g_yoshi_drawing1_stroke01_progress[14] = {1, 10, 17, 24, 29, 34, 41, 49, 56, 61, 70, 77, 82, 87};

extern const int g_mario_drawing3_stroke03_progress[14] = {1, 9, 12, 15, 18, 24, 31, 36, 40, 44, 48, 53, 61, 64};

extern const int g_mario_drawing3_stroke15_progress[14] = {1, 10, 14, 17, 21, 24, 28, 33, 37, 55, 61, 66, 71, 77};

extern const int g_mario_drawing3_stroke21_progress[14] = {1, 19, 23, 27, 31, 34, 38, 42, 47, 49, 53, 59, 62, 69};

extern const int g_mario_drawing3_stroke34_progress[14] = {1, 10, 12, 14, 16, 18, 20, 24, 30, 33, 35, 37, 39, 41};

extern const int g_yoshi_drawing1_stroke12_progress[15] = {1, 15, 21, 27, 33, 39, 45, 52, 58, 66, 73, 80, 86, 90, 93};

extern const int g_mario_drawing2_stroke05_progress[15] = {1, 16, 21, 26, 32, 40, 49, 57, 64, 74, 80, 86, 92, 101, 110};

extern const unsigned char g_yoshi_drawing1_stroke08_x[63] = {
    138, 137, 135, 134, 130, 127, 123, 119, 115, 111, 106, 102, 98,  94,  90,  86,
    82,  78,  74,  70,  66,  63,  59,  57,  54,  52,  50,  48,  47,  46,  47,  46,
    47,  48,  49,  51,  54,  57,  60,  64,  68,  73,  77,  81,  85,  89,  93,  97,
    101, 105, 109, 113, 117, 121, 124, 127, 130, 132, 136, 138, 139, 140, 141,
};

extern const unsigned char g_yoshi_drawing1_stroke08_y[63] = {
    81,  77,  73,  69,  67,  63,  61,  58,  57,  55,  53,  52,  51,  51,  51,  51,
    52,  54,  56,  59,  61,  64,  67,  71,  75,  79,  83,  87,  91,  95,  99,  103,
    107, 111, 115, 120, 124, 127, 130, 133, 135, 136, 138, 139, 140, 141, 142, 143,
    142, 141, 140, 140, 137, 135, 132, 129, 126, 122, 119, 115, 111, 106, 102,
};

extern const int g_mario_drawing1_stroke00_progress[16] = {0,  14, 23,  33,  49,  64,  75,  83,
                                     91, 98, 105, 118, 127, 137, 146, 156};

extern const int g_mario_drawing1_stroke08_progress[16] = {0,  16, 21, 33, 43,  55,  63,  65,
                                     81, 85, 88, 98, 108, 118, 125, 139};

extern const int g_mario_drawing1_stroke21_progress[17] = {0,  15, 19, 23, 27, 31, 35, 39, 43,
                                     47, 55, 59, 69, 78, 88, 99, 103};

extern const int g_mario_drawing3_stroke27_progress[17] = {1,  15, 25, 29, 32, 34, 40, 43, 47,
                                     48, 51, 53, 55, 64, 71, 77, 83};

extern const int g_mario_drawing1_stroke03_progress[17] = {0,  10, 19, 25, 31, 38,  48,  57, 61,
                                     66, 72, 79, 88, 94, 103, 111, 119};

extern const int g_mario_drawing2_stroke30_progress[18] = {1,  13, 15, 20, 25, 31, 39, 42, 45,
                                     51, 53, 56, 58, 68, 72, 76, 85, 97};

extern const int g_mario_drawing3_stroke00_progress[18] = {1,  17, 23, 28, 33, 38, 42, 48,  54,
                                     60, 68, 72, 76, 81, 85, 92, 100, 106};

extern const int g_yoshi_drawing1_stroke06_progress[19] = {1,  9,  12, 15, 18, 22, 25, 28, 32, 35,
                                     40, 44, 47, 52, 58, 66, 73, 79, 87};

extern const int g_mario_drawing3_stroke22_progress[19] = {1,  7,  10, 12, 15, 18, 21, 25, 28, 32,
                                     36, 41, 44, 48, 51, 55, 58, 62, 69};

extern const int g_mario_drawing3_stroke28_progress[19] = {1,  11, 14, 17, 27, 29, 42, 44,  54, 56,
                                     64, 67, 73, 75, 77, 85, 97, 110, 115};

extern const int g_mario_drawing1_stroke07_progress[19] = {0,  22, 26, 29, 36, 43,  45,  51,  58, 63,
                                     65, 67, 76, 83, 98, 104, 116, 118, 121};

extern const unsigned char g_mario_drawing1_stroke20_x[77] = {
    173, 170, 166, 163, 159, 151, 147, 139, 131, 123, 115, 111, 107, 103, 95,  92,
    88,  85,  83,  80,  77,  79,  85,  91,  94,  102, 106, 110, 114, 122, 130, 134,
    142, 151, 155, 159, 162, 166, 169, 172, 174, 175, 174, 178, 182, 182, 182, 178,
    176, 173, 172, 169, 162, 154, 146, 137, 133, 129, 125, 117, 109, 106, 102, 99,
    95,  93,  90,  88,  85,  83,  80,  76,  74,  74,  76,  79,  83,
};

extern const unsigned char g_mario_drawing1_stroke20_y[77] = {
    93, 90, 88, 84, 81, 77, 75, 73, 71, 73, 73, 74, 76, 77, 81, 84, 86, 89, 93, 96,
    93, 89, 81, 75, 72, 68, 67, 65, 65, 63, 63, 64, 64, 66, 68, 69, 72, 75, 78, 82,
    86, 90, 94, 91, 83, 75, 71, 63, 59, 55, 51, 47, 40, 34, 30, 27, 26, 26, 25, 27,
    29, 32, 33, 36, 39, 43, 46, 50, 53, 57, 61, 69, 77, 85, 89, 92, 93,
};

extern const int g_mario_drawing1_stroke22_progress[20] = {0,  13,  16,  30,  35,  52,  62,  73,  75,  79,
                                     99, 102, 105, 117, 122, 129, 134, 149, 153, 170};

extern const int g_mario_drawing2_stroke24_progress[20] = {1,  16, 19, 24, 28, 33, 39, 44, 48, 53,
                                     57, 60, 64, 69, 74, 79, 83, 87, 92, 99};

extern const int g_mario_drawing3_stroke09_progress[20] = {1,  12, 16, 21, 27, 33, 39, 45, 52,  58,
                                     65, 72, 76, 79, 84, 88, 93, 98, 102, 108};

extern const int g_mario_drawing3_stroke11_progress[20] = {1,  15,  23,  37,  49,  58,  65,  72,  79,  87,
                                     94, 100, 108, 114, 120, 126, 133, 140, 148, 154};

extern const int g_mario_drawing3_stroke17_progress[20] = {1,  14, 20, 25, 30, 36, 42, 48,  54,  60,
                                     66, 71, 77, 82, 87, 92, 98, 102, 108, 113};

extern const int g_yoshi_drawing1_stroke17_progress[20] = {1,  15, 18, 21, 36, 38, 40, 50, 53,  56,
                                     59, 73, 74, 75, 77, 78, 89, 98, 100, 103};

extern const int g_mario_drawing2_stroke14_progress[21] = {1,  11, 17, 22, 28, 32, 37, 41,  45,  51, 57,
                                     62, 70, 78, 84, 89, 93, 99, 105, 111, 120};

extern const int g_mario_drawing3_stroke12_progress[22] = {
    1, 14, 20, 25, 30, 35, 40, 46, 53, 61, 68, 75, 80, 84, 89, 93, 97, 102, 107, 112, 117, 123,
};

extern const int g_yoshi_drawing1_stroke14_progress[22] = {
    1, 10, 14, 17, 29, 31, 42, 44, 46, 55, 57, 61, 68, 69, 71, 80, 82, 85, 92, 95, 105, 108,
};

extern const int g_mario_drawing2_stroke00_progress[22] = {
    1,   12,  20,  30,  41,  58,  69,  80,  89,  97,  107,
    114, 123, 132, 144, 153, 162, 169, 174, 180, 186, 192,
};

extern const int g_mario_drawing2_stroke17_progress[23] = {
    1,  19, 23,  28,  33,  40,  47,  54,  60,  70,  77,  84,
    89, 95, 102, 109, 114, 120, 125, 131, 136, 145, 156,
};

extern const int g_mario_drawing2_stroke21_progress[24] = {
    1,  14, 17, 24, 30,  44,  51,  57,  63,  69,  74,  78,
    83, 87, 92, 97, 101, 105, 110, 116, 121, 126, 132, 140,
};

extern const int g_mario_drawing1_stroke12_progress[24] = {
    0,   15,  30,  40,  49,  65,  75,  84,  104, 115, 120, 125,
    130, 138, 151, 157, 165, 179, 187, 200, 207, 220, 234, 240,
};

extern const int g_mario_drawing2_stroke11_progress[25] = {
    1,  8,  13, 17, 21,  25,  30,  36,  41,  48,  53,  60,  68,
    75, 82, 89, 95, 100, 106, 111, 115, 120, 126, 131, 139,
};

extern const int g_mario_drawing2_stroke12_progress[25] = {
    1,   15,  21,  24,  29,  35,  48,  61,  64,  69,  73,  77,  99,
    105, 112, 117, 135, 143, 150, 156, 167, 179, 188, 194, 213,
};

extern const int g_yoshi_drawing2_stroke22_progress[26] = {
    1,  13, 20, 26, 28, 34, 36, 42, 43, 51, 53,  57,  59,
    61, 67, 69, 77, 79, 85, 87, 91, 93, 97, 107, 111, 118,
};

extern const int g_mario_drawing3_stroke10_progress[26] = {
    1,   16,  24,  30,  36,  43,  49,  75,  81,  88,  95,  102, 108,
    116, 125, 137, 156, 168, 179, 187, 193, 200, 206, 212, 231, 234,
};

extern const int g_mario_drawing3_stroke20_progress[26] = {
    1,  8,  11, 14, 16, 19, 22, 25, 28, 31, 35, 38,  42,
    46, 50, 54, 59, 65, 70, 76, 81, 85, 91, 97, 102, 110,
};

extern const int g_yoshi_drawing1_stroke15_progress[26] = {
    1,  11, 14,  27,  35,  41,  43,  48,  53,  63,  68,  76,  82,
    94, 97, 100, 103, 120, 122, 127, 133, 140, 148, 152, 156, 159,
};

extern const int g_yoshi_drawing1_stroke00_progress[27] = {
    1,   16,  21,  25,  30,  35,  41,  46,  51,  59,  68,  79,  90,  101,
    110, 116, 121, 126, 136, 147, 157, 166, 174, 182, 188, 198, 202,
};

extern const int g_yoshi_drawing2_stroke20_progress[28] = {
    1,  10, 14, 17, 20, 24, 29,  34,  39,  44,  51,  56,  58,  62,
    74, 79, 84, 89, 93, 98, 102, 107, 113, 118, 124, 131, 139, 147,
};

extern const int g_mario_drawing2_stroke22_progress[30] = {
    1,  14, 18, 23, 29, 34,  39,  44,  48,  53,  58,  62,  66,  71,  75,
    79, 84, 88, 93, 98, 103, 111, 117, 125, 135, 142, 148, 152, 157, 162,
};

extern const int g_mario_drawing2_stroke29_progress[31] = {
    1,  6,  8,  11, 14, 16, 18, 20, 23, 25, 27, 33, 35, 39, 43, 45,
    47, 51, 52, 53, 55, 60, 62, 69, 71, 78, 79, 81, 85, 87, 94,
};

extern const int g_mario_drawing3_stroke18_progress[31] = {
    1,  8,  11, 14, 16, 18, 21, 24, 27, 30,  32,  36,  39,  42,  45,  48,
    52, 56, 61, 65, 70, 75, 79, 86, 94, 101, 106, 115, 121, 126, 131,
};

extern const int g_yoshi_drawing1_stroke11_progress[31] = {
    1,  7,  12, 16, 21, 28, 34,  41,  48,  52,  57,  61,  65,  68,  71,  76,
    79, 84, 86, 90, 93, 97, 101, 105, 109, 113, 118, 122, 127, 135, 146,
};

extern const int g_mario_drawing2_stroke28_progress[33] = {
    1,  16, 22, 29, 34,  38,  42,  46,  49,  56,  60,  66,  70,  74,  76,  80,  82,
    84, 89, 92, 98, 100, 107, 109, 114, 116, 123, 128, 136, 141, 146, 150, 153,
};

extern const int g_mario_drawing3_stroke25_progress[35] = {
    1,   20,  22,  24,  35,  38,  51,  53,  55,  67,  69,  71,  85,  87,  96,  98,  100, 109,
    111, 114, 119, 122, 124, 127, 132, 134, 136, 144, 146, 150, 155, 157, 159, 168, 177,
};

extern const int g_yoshi_drawing3_stroke20_progress[37] = {
    1,   13,  15,  18,  35,  37,  39,  43,  60,  63,  66,  78,  82,  85,  88,  100, 103, 105, 109,
    118, 121, 124, 140, 143, 148, 157, 160, 162, 171, 183, 188, 191, 196, 204, 208, 212, 218,
};

extern const int g_mario_drawing2_stroke23_progress[38] = {
    1,  12, 16, 19, 23,  27,  30,  35,  39,  42,  46,  50,  55,  59,  63,  67,  70,  75,  79,
    84, 88, 92, 97, 100, 104, 109, 116, 122, 129, 135, 143, 150, 156, 161, 168, 173, 177, 183,
};

extern const int g_yoshi_drawing2_stroke21_progress[42] = {
    1,   16,  18,  20,  29,  31,  33,  53,  56,  58,  60,  66,  68,  70,
    75,  77,  79,  85,  87,  96,  98,  100, 105, 106, 107, 109, 118, 120,
    123, 129, 132, 143, 145, 150, 152, 160, 161, 163, 167, 169, 179, 187,
};

extern const int g_mario_drawing1_stroke06_progress[52] = {
    0,   15,  20,  27,  33,  43,  53,  58,  69,  77,  92,  108, 114, 120, 124, 129, 140, 147,
    153, 161, 171, 202, 206, 210, 231, 237, 242, 246, 282, 293, 304, 311, 319, 345, 352, 357,
    372, 379, 388, 395, 408, 414, 421, 428, 436, 457, 468, 477, 484, 517, 524, 530,
};

extern const int g_yoshi_drawing1_stroke08_progress[63] = {
    1,   11,  15,  19,  23,  27,  31,  35,  38,  42,  45,  48,  53,  56,  59,  62,
    65,  69,  72,  75,  78,  83,  87,  90,  94,  98,  102, 107, 110, 113, 116, 120,
    124, 127, 132, 137, 143, 146, 149, 152, 155, 159, 163, 166, 170, 174, 178, 182,
    185, 188, 192, 196, 200, 205, 209, 212, 215, 219, 223, 228, 232, 237, 245,
};

extern const int g_mario_drawing1_stroke20_progress[77] = {
    0,   20,  27,  33,  38,  48,  55,  63,  73,  84,  92,  98,  104, 110, 123, 130,
    137, 143, 149, 157, 174, 182, 190, 196, 201, 210, 215, 219, 222, 232, 241, 246,
    256, 267, 271, 276, 280, 284, 288, 294, 300, 305, 313, 362, 370, 378, 381, 388,
    392, 395, 398, 401, 408, 418, 429, 437, 441, 445, 448, 455, 465, 470, 474, 478,
    482, 485, 489, 493, 497, 501, 505, 514, 524, 535, 542, 548, 558,
};

static const int *s_portrait_stroke_point_counts[6] = {
    g_mario_drawing1_point_counts, g_mario_drawing2_point_counts, g_mario_drawing3_point_counts,
    g_yoshi_drawing1_point_counts, g_yoshi_drawing2_point_counts, g_yoshi_drawing3_point_counts,
};
static const unsigned char *const *s_portrait_stroke_x_coords[6] = {
    g_mario_drawing1_stroke_xs, g_mario_drawing2_stroke_xs, g_mario_drawing3_stroke_xs,
    g_yoshi_drawing1_stroke_xs, g_yoshi_drawing2_stroke_xs, g_yoshi_drawing3_stroke_xs,
};
static const unsigned char *const *s_portrait_stroke_y_coords[6] = {
    g_mario_drawing1_stroke_ys, g_mario_drawing2_stroke_ys, g_mario_drawing3_stroke_ys,
    g_yoshi_drawing1_stroke_ys, g_yoshi_drawing2_stroke_ys, g_yoshi_drawing3_stroke_ys,
};
static const int *const *s_portrait_stroke_progress_thresholds[6] = {
    g_mario_drawing1_stroke_progress, g_mario_drawing2_stroke_progress, g_mario_drawing3_stroke_progress,
    g_yoshi_drawing1_stroke_progress, g_yoshi_drawing2_stroke_progress, g_yoshi_drawing3_stroke_progress,
};

#define PORTRAIT_DRAWINGS_PER_FIGURE 3
#define PORTRAIT_REPLAY_FRAMES 120

static inline u8 *stroke_stages(void) {
    return g_menu_work->strokeStage;
}

void portrait_load_next_drawing(int idx) {
    int drawing = idx * PORTRAIT_DRAWINGS_PER_FIGURE + stroke_stages()[idx];
    picker_load_drawing(s_picker_scene->picker, s_portrait_stroke_counts[drawing],
                        s_portrait_stroke_point_counts[drawing], s_portrait_stroke_x_coords[drawing],
                        s_portrait_stroke_y_coords[drawing], s_portrait_stroke_progress_thresholds[drawing],
                        1);
    s_picker_scene->replay_frames = PORTRAIT_REPLAY_FRAMES;
    if (idx == 0 && stroke_stages()[idx] == PORTRAIT_DRAWINGS_PER_FIGURE - 1) {
        int frames = FX_MUL(s_picker_scene->replay_frames << 12, FX32_CONST(1.5));
        s_picker_scene->replay_frames = frames >> 12;
    }
    stroke_stages()[idx]++;
    if (stroke_stages()[idx] >= PORTRAIT_DRAWINGS_PER_FIGURE)
        stroke_stages()[idx] = 0;
}

extern const int g_yoshi_drawing1_point_counts[20] = {27, 14, 5,  8,  4,  3,  19, 10, 63, 11,
                                     9,  31, 15, 11, 22, 26, 5,  20, 5,  4};
extern const int g_mario_drawing1_point_counts[30] = {
    16, 12, 10, 17, 7, 8,  52, 19, 16, 10, 13, 12, 24, 12, 13,
    3,  2,  12, 13, 3, 77, 17, 20, 6,  8,  2,  2,  7,  7,  3,
};
extern const int g_yoshi_drawing3_point_counts[32] = {
    27, 14, 5, 8, 4,  3, 19, 10, 63, 11, 9, 31, 15, 11, 22, 26,
    5,  20, 5, 4, 37, 5, 5,  8,  9,  7,  5, 10, 8,  7,  5,  7,
};
extern const int g_yoshi_drawing2_point_counts[32] = {
    27, 14, 5, 8, 4,  3,  19, 10, 63, 11, 9, 31, 15, 11, 22, 26,
    5,  20, 5, 4, 28, 42, 26, 3,  1,  4,  6, 6,  5,  5,  4,  3,
};
extern const int g_mario_drawing2_point_counts[34] = {
    22, 9,  5, 5,  2,  15, 11, 4,  1,  8,  6,  25, 25, 3,  21, 12, 5,
    23, 10, 4, 14, 24, 30, 38, 20, 12, 13, 11, 33, 31, 18, 1,  1,  2,
};
extern const int g_mario_drawing3_point_counts[37] = {
    18, 7,  5,  14, 6, 3, 10, 7, 8,  20, 26, 20, 22, 6, 3, 14, 8, 20, 31,
    3,  26, 14, 19, 9, 7, 35, 9, 17, 19, 5,  6,  9,  7, 6, 14, 8, 1,
};

const unsigned char *g_yoshi_drawing1_stroke_xs[20] = {
    g_yoshi_drawing1_stroke00_x, g_yoshi_drawing1_stroke01_x, g_yoshi_drawing1_stroke02_x, g_yoshi_drawing1_stroke03_x,
    g_yoshi_drawing1_stroke04_x, g_yoshi_drawing1_stroke05_x, g_yoshi_drawing1_stroke06_x, g_yoshi_drawing1_stroke07_x,
    g_yoshi_drawing1_stroke08_x, g_yoshi_drawing1_stroke09_x, g_yoshi_drawing1_stroke10_x, g_yoshi_drawing1_stroke11_x,
    g_yoshi_drawing1_stroke12_x, g_yoshi_drawing1_stroke13_x, g_yoshi_drawing1_stroke14_x, g_yoshi_drawing1_stroke15_x,
    g_yoshi_drawing1_stroke16_x, g_yoshi_drawing1_stroke17_x, g_yoshi_drawing1_stroke18_x, g_yoshi_drawing1_stroke19_x,
};
const unsigned char *g_yoshi_drawing1_stroke_ys[20] = {
    g_yoshi_drawing1_stroke00_y, g_yoshi_drawing1_stroke01_y, g_yoshi_drawing1_stroke02_y, g_yoshi_drawing1_stroke03_y,
    g_yoshi_drawing1_stroke04_y, g_yoshi_drawing1_stroke05_y, g_yoshi_drawing1_stroke06_y, g_yoshi_drawing1_stroke07_y,
    g_yoshi_drawing1_stroke08_y, g_yoshi_drawing1_stroke09_y, g_yoshi_drawing1_stroke10_y, g_yoshi_drawing1_stroke11_y,
    g_yoshi_drawing1_stroke12_y, g_yoshi_drawing1_stroke13_y, g_yoshi_drawing1_stroke14_y, g_yoshi_drawing1_stroke15_y,
    g_yoshi_drawing1_stroke16_y, g_yoshi_drawing1_stroke17_y, g_yoshi_drawing1_stroke18_y, g_yoshi_drawing1_stroke19_y,
};
const int *g_yoshi_drawing1_stroke_progress[20] = {
    g_yoshi_drawing1_stroke00_progress, g_yoshi_drawing1_stroke01_progress, g_yoshi_drawing1_stroke02_progress, g_yoshi_drawing1_stroke03_progress,
    g_yoshi_drawing1_stroke04_progress, g_yoshi_drawing1_stroke05_progress, g_yoshi_drawing1_stroke06_progress, g_yoshi_drawing1_stroke07_progress,
    g_yoshi_drawing1_stroke08_progress, g_yoshi_drawing1_stroke09_progress, g_yoshi_drawing1_stroke10_progress, g_yoshi_drawing1_stroke11_progress,
    g_yoshi_drawing1_stroke12_progress, g_yoshi_drawing1_stroke13_progress, g_yoshi_drawing1_stroke14_progress, g_yoshi_drawing1_stroke15_progress,
    g_yoshi_drawing1_stroke16_progress, g_yoshi_drawing1_stroke17_progress, g_yoshi_drawing1_stroke18_progress, g_yoshi_drawing1_stroke19_progress,
};
const unsigned char *g_mario_drawing1_stroke_xs[30] = {
    g_mario_drawing1_stroke00_x, g_mario_drawing1_stroke01_x, g_mario_drawing1_stroke02_x, g_mario_drawing1_stroke03_x,
    g_mario_drawing1_stroke04_x, g_mario_drawing1_stroke05_x, g_mario_drawing1_stroke06_x, g_mario_drawing1_stroke07_x,
    g_mario_drawing1_stroke08_x, g_mario_drawing1_stroke09_x, g_mario_drawing1_stroke10_x, g_mario_drawing1_stroke11_x,
    g_mario_drawing1_stroke12_x, g_mario_drawing1_stroke13_x, g_mario_drawing1_stroke14_x, g_mario_drawing1_stroke15_x,
    g_mario_drawing1_stroke16_x, g_mario_drawing1_stroke17_x, g_mario_drawing1_stroke18_x, g_mario_drawing1_stroke19_x,
    g_mario_drawing1_stroke20_x, g_mario_drawing1_stroke21_x, g_mario_drawing1_stroke22_x, g_mario_drawing1_stroke23_x,
    g_mario_drawing1_stroke24_x, g_mario_drawing1_stroke25_x, g_mario_drawing1_stroke26_x, g_mario_drawing1_stroke27_x,
    g_mario_drawing1_stroke28_x, g_mario_drawing1_stroke29_x,
};
const unsigned char *g_mario_drawing1_stroke_ys[30] = {
    g_mario_drawing1_stroke00_y, g_mario_drawing1_stroke01_y, g_mario_drawing1_stroke02_y, g_mario_drawing1_stroke03_y,
    g_mario_drawing1_stroke04_y, g_mario_drawing1_stroke05_y, g_mario_drawing1_stroke06_y, g_mario_drawing1_stroke07_y,
    g_mario_drawing1_stroke08_y, g_mario_drawing1_stroke09_y, g_mario_drawing1_stroke10_y, g_mario_drawing1_stroke11_y,
    g_mario_drawing1_stroke12_y, g_mario_drawing1_stroke13_y, g_mario_drawing1_stroke14_y, g_mario_drawing1_stroke15_y,
    g_mario_drawing1_stroke16_y, g_mario_drawing1_stroke17_y, g_mario_drawing1_stroke18_y, g_mario_drawing1_stroke19_y,
    g_mario_drawing1_stroke20_y, g_mario_drawing1_stroke21_y, g_mario_drawing1_stroke22_y, g_mario_drawing1_stroke23_y,
    g_mario_drawing1_stroke24_y, g_mario_drawing1_stroke25_y, g_mario_drawing1_stroke26_y, g_mario_drawing1_stroke27_y,
    g_mario_drawing1_stroke28_y, g_mario_drawing1_stroke29_y,
};
const int *g_mario_drawing1_stroke_progress[30] = {
    g_mario_drawing1_stroke00_progress, g_mario_drawing1_stroke01_progress, g_mario_drawing1_stroke02_progress, g_mario_drawing1_stroke03_progress,
    g_mario_drawing1_stroke04_progress, g_mario_drawing1_stroke05_progress, g_mario_drawing1_stroke06_progress, g_mario_drawing1_stroke07_progress,
    g_mario_drawing1_stroke08_progress, g_mario_drawing1_stroke09_progress, g_mario_drawing1_stroke10_progress, g_mario_drawing1_stroke11_progress,
    g_mario_drawing1_stroke12_progress, g_mario_drawing1_stroke13_progress, g_mario_drawing1_stroke14_progress, g_mario_drawing1_stroke15_progress,
    g_mario_drawing1_stroke16_progress, g_mario_drawing1_stroke17_progress, g_mario_drawing1_stroke18_progress, g_mario_drawing1_stroke19_progress,
    g_mario_drawing1_stroke20_progress, g_mario_drawing1_stroke21_progress, g_mario_drawing1_stroke22_progress, g_mario_drawing1_stroke23_progress,
    g_mario_drawing1_stroke24_progress, g_mario_drawing1_stroke25_progress, g_mario_drawing1_stroke26_progress, g_mario_drawing1_stroke27_progress,
    g_mario_drawing1_stroke28_progress, g_mario_drawing1_stroke29_progress,
};
const unsigned char *g_yoshi_drawing3_stroke_xs[32] = {
    g_yoshi_drawing1_stroke00_x, g_yoshi_drawing1_stroke01_x, g_yoshi_drawing1_stroke02_x, g_yoshi_drawing1_stroke03_x,
    g_yoshi_drawing1_stroke04_x, g_yoshi_drawing1_stroke05_x, g_yoshi_drawing1_stroke06_x, g_yoshi_drawing1_stroke07_x,
    g_yoshi_drawing1_stroke08_x, g_yoshi_drawing1_stroke09_x, g_yoshi_drawing1_stroke10_x, g_yoshi_drawing1_stroke11_x,
    g_yoshi_drawing1_stroke12_x, g_yoshi_drawing1_stroke13_x, g_yoshi_drawing1_stroke14_x, g_yoshi_drawing1_stroke15_x,
    g_yoshi_drawing1_stroke16_x, g_yoshi_drawing1_stroke17_x, g_yoshi_drawing1_stroke18_x, g_yoshi_drawing1_stroke19_x,
    g_yoshi_drawing3_stroke20_x, g_yoshi_drawing3_stroke21_x, g_yoshi_drawing3_stroke22_x, g_yoshi_drawing3_stroke23_x,
    g_yoshi_drawing3_stroke24_x, g_yoshi_drawing3_stroke25_x, g_yoshi_drawing3_stroke26_x, g_yoshi_drawing3_stroke27_x,
    g_yoshi_drawing3_stroke28_x, g_yoshi_drawing3_stroke29_x, g_yoshi_drawing3_stroke30_x, g_yoshi_drawing3_stroke31_x,
};
const unsigned char *g_yoshi_drawing3_stroke_ys[32] = {
    g_yoshi_drawing1_stroke00_y, g_yoshi_drawing1_stroke01_y, g_yoshi_drawing1_stroke02_y, g_yoshi_drawing1_stroke03_y,
    g_yoshi_drawing1_stroke04_y, g_yoshi_drawing1_stroke05_y, g_yoshi_drawing1_stroke06_y, g_yoshi_drawing1_stroke07_y,
    g_yoshi_drawing1_stroke08_y, g_yoshi_drawing1_stroke09_y, g_yoshi_drawing1_stroke10_y, g_yoshi_drawing1_stroke11_y,
    g_yoshi_drawing1_stroke12_y, g_yoshi_drawing1_stroke13_y, g_yoshi_drawing1_stroke14_y, g_yoshi_drawing1_stroke15_y,
    g_yoshi_drawing1_stroke16_y, g_yoshi_drawing1_stroke17_y, g_yoshi_drawing1_stroke18_y, g_yoshi_drawing1_stroke19_y,
    g_yoshi_drawing3_stroke20_y, g_yoshi_drawing3_stroke21_y, g_yoshi_drawing3_stroke22_y, g_yoshi_drawing3_stroke23_y,
    g_yoshi_drawing3_stroke24_y, g_yoshi_drawing3_stroke25_y, g_yoshi_drawing3_stroke26_y, g_yoshi_drawing3_stroke27_y,
    g_yoshi_drawing3_stroke28_y, g_yoshi_drawing3_stroke29_y, g_yoshi_drawing3_stroke30_y, g_yoshi_drawing3_stroke31_y,
};
const int *g_yoshi_drawing3_stroke_progress[32] = {
    g_yoshi_drawing1_stroke00_progress, g_yoshi_drawing1_stroke01_progress, g_yoshi_drawing1_stroke02_progress, g_yoshi_drawing1_stroke03_progress,
    g_yoshi_drawing1_stroke04_progress, g_yoshi_drawing1_stroke05_progress, g_yoshi_drawing1_stroke06_progress, g_yoshi_drawing1_stroke07_progress,
    g_yoshi_drawing1_stroke08_progress, g_yoshi_drawing1_stroke09_progress, g_yoshi_drawing1_stroke10_progress, g_yoshi_drawing1_stroke11_progress,
    g_yoshi_drawing1_stroke12_progress, g_yoshi_drawing1_stroke13_progress, g_yoshi_drawing1_stroke14_progress, g_yoshi_drawing1_stroke15_progress,
    g_yoshi_drawing1_stroke16_progress, g_yoshi_drawing1_stroke17_progress, g_yoshi_drawing1_stroke18_progress, g_yoshi_drawing1_stroke19_progress,
    g_yoshi_drawing3_stroke20_progress, g_yoshi_drawing3_stroke21_progress, g_yoshi_drawing3_stroke22_progress, g_yoshi_drawing3_stroke23_progress,
    g_yoshi_drawing3_stroke24_progress, g_yoshi_drawing3_stroke25_progress, g_yoshi_drawing3_stroke26_progress, g_yoshi_drawing3_stroke27_progress,
    g_yoshi_drawing3_stroke28_progress, g_yoshi_drawing3_stroke29_progress, g_yoshi_drawing3_stroke30_progress, g_yoshi_drawing3_stroke31_progress,
};
const unsigned char *g_yoshi_drawing2_stroke_xs[32] = {
    g_yoshi_drawing1_stroke00_x, g_yoshi_drawing1_stroke01_x, g_yoshi_drawing1_stroke02_x, g_yoshi_drawing1_stroke03_x,
    g_yoshi_drawing1_stroke04_x, g_yoshi_drawing1_stroke05_x, g_yoshi_drawing1_stroke06_x, g_yoshi_drawing1_stroke07_x,
    g_yoshi_drawing1_stroke08_x, g_yoshi_drawing1_stroke09_x, g_yoshi_drawing1_stroke10_x, g_yoshi_drawing1_stroke11_x,
    g_yoshi_drawing1_stroke12_x, g_yoshi_drawing1_stroke13_x, g_yoshi_drawing1_stroke14_x, g_yoshi_drawing1_stroke15_x,
    g_yoshi_drawing1_stroke16_x, g_yoshi_drawing1_stroke17_x, g_yoshi_drawing1_stroke18_x, g_yoshi_drawing1_stroke19_x,
    g_yoshi_drawing2_stroke20_x, g_yoshi_drawing2_stroke21_x, g_yoshi_drawing2_stroke22_x, g_yoshi_drawing2_stroke23_x,
    g_yoshi_drawing2_stroke24_x, g_yoshi_drawing2_stroke25_x, g_yoshi_drawing2_stroke26_x, g_yoshi_drawing2_stroke27_x,
    g_yoshi_drawing2_stroke28_x, g_yoshi_drawing2_stroke29_x, g_yoshi_drawing2_stroke30_x, g_yoshi_drawing2_stroke31_x,
};
const unsigned char *g_yoshi_drawing2_stroke_ys[32] = {
    g_yoshi_drawing1_stroke00_y, g_yoshi_drawing1_stroke01_y, g_yoshi_drawing1_stroke02_y, g_yoshi_drawing1_stroke03_y,
    g_yoshi_drawing1_stroke04_y, g_yoshi_drawing1_stroke05_y, g_yoshi_drawing1_stroke06_y, g_yoshi_drawing1_stroke07_y,
    g_yoshi_drawing1_stroke08_y, g_yoshi_drawing1_stroke09_y, g_yoshi_drawing1_stroke10_y, g_yoshi_drawing1_stroke11_y,
    g_yoshi_drawing1_stroke12_y, g_yoshi_drawing1_stroke13_y, g_yoshi_drawing1_stroke14_y, g_yoshi_drawing1_stroke15_y,
    g_yoshi_drawing1_stroke16_y, g_yoshi_drawing1_stroke17_y, g_yoshi_drawing1_stroke18_y, g_yoshi_drawing1_stroke19_y,
    g_yoshi_drawing2_stroke20_y, g_yoshi_drawing2_stroke21_y, g_yoshi_drawing2_stroke22_y, g_yoshi_drawing2_stroke23_y,
    g_yoshi_drawing2_stroke24_y, g_yoshi_drawing2_stroke25_y, g_yoshi_drawing2_stroke26_y, g_yoshi_drawing2_stroke27_y,
    g_yoshi_drawing2_stroke28_y, g_yoshi_drawing2_stroke29_y, g_yoshi_drawing2_stroke30_y, g_yoshi_drawing2_stroke31_y,
};
const int *g_yoshi_drawing2_stroke_progress[32] = {
    g_yoshi_drawing1_stroke00_progress, g_yoshi_drawing1_stroke01_progress, g_yoshi_drawing1_stroke02_progress, g_yoshi_drawing1_stroke03_progress,
    g_yoshi_drawing1_stroke04_progress, g_yoshi_drawing1_stroke05_progress, g_yoshi_drawing1_stroke06_progress, g_yoshi_drawing1_stroke07_progress,
    g_yoshi_drawing1_stroke08_progress, g_yoshi_drawing1_stroke09_progress, g_yoshi_drawing1_stroke10_progress, g_yoshi_drawing1_stroke11_progress,
    g_yoshi_drawing1_stroke12_progress, g_yoshi_drawing1_stroke13_progress, g_yoshi_drawing1_stroke14_progress, g_yoshi_drawing1_stroke15_progress,
    g_yoshi_drawing1_stroke16_progress, g_yoshi_drawing1_stroke17_progress, g_yoshi_drawing1_stroke18_progress, g_yoshi_drawing1_stroke19_progress,
    g_yoshi_drawing2_stroke20_progress, g_yoshi_drawing2_stroke21_progress, g_yoshi_drawing2_stroke22_progress, g_yoshi_drawing2_stroke23_progress,
    g_yoshi_drawing2_stroke24_progress, g_yoshi_drawing2_stroke25_progress, g_yoshi_drawing2_stroke26_progress, g_yoshi_drawing2_stroke27_progress,
    g_yoshi_drawing2_stroke28_progress, g_yoshi_drawing2_stroke29_progress, g_yoshi_drawing2_stroke30_progress, g_yoshi_drawing2_stroke31_progress,
};
const unsigned char *g_mario_drawing2_stroke_xs[34] = {
    g_mario_drawing2_stroke00_x, g_mario_drawing2_stroke01_x, g_mario_drawing2_stroke02_x, g_mario_drawing2_stroke03_x,
    g_mario_drawing2_stroke04_x, g_mario_drawing2_stroke05_x, g_mario_drawing2_stroke06_x, g_mario_drawing2_stroke07_x,
    g_mario_drawing2_stroke08_x, g_mario_drawing2_stroke09_x, g_mario_drawing2_stroke10_x, g_mario_drawing2_stroke11_x,
    g_mario_drawing2_stroke12_x, g_mario_drawing2_stroke13_x, g_mario_drawing2_stroke14_x, g_mario_drawing2_stroke15_x,
    g_mario_drawing2_stroke16_x, g_mario_drawing2_stroke17_x, g_mario_drawing2_stroke18_x, g_mario_drawing2_stroke19_x,
    g_mario_drawing2_stroke20_x, g_mario_drawing2_stroke21_x, g_mario_drawing2_stroke22_x, g_mario_drawing2_stroke23_x,
    g_mario_drawing2_stroke24_x, g_mario_drawing2_stroke25_x, g_mario_drawing2_stroke26_x, g_mario_drawing2_stroke27_x,
    g_mario_drawing2_stroke28_x, g_mario_drawing2_stroke29_x, g_mario_drawing2_stroke30_x, g_mario_drawing2_stroke31_x,
    g_mario_drawing2_stroke32_x, g_mario_drawing2_stroke33_x,
};
const unsigned char *g_mario_drawing2_stroke_ys[34] = {
    g_mario_drawing2_stroke00_y, g_mario_drawing2_stroke01_y, g_mario_drawing2_stroke02_y, g_mario_drawing2_stroke03_y,
    g_mario_drawing2_stroke04_y, g_mario_drawing2_stroke05_y, g_mario_drawing2_stroke06_y, g_mario_drawing2_stroke07_y,
    g_mario_drawing2_stroke08_y, g_mario_drawing2_stroke09_y, g_mario_drawing2_stroke10_y, g_mario_drawing2_stroke11_y,
    g_mario_drawing2_stroke12_y, g_mario_drawing2_stroke13_y, g_mario_drawing2_stroke14_y, g_mario_drawing2_stroke15_y,
    g_mario_drawing2_stroke16_y, g_mario_drawing2_stroke17_y, g_mario_drawing2_stroke18_y, g_mario_drawing2_stroke19_y,
    g_mario_drawing2_stroke20_y, g_mario_drawing2_stroke21_y, g_mario_drawing2_stroke22_y, g_mario_drawing2_stroke23_y,
    g_mario_drawing2_stroke24_y, g_mario_drawing2_stroke25_y, g_mario_drawing2_stroke26_y, g_mario_drawing2_stroke27_y,
    g_mario_drawing2_stroke28_y, g_mario_drawing2_stroke29_y, g_mario_drawing2_stroke30_y, g_mario_drawing2_stroke31_y,
    g_mario_drawing2_stroke32_y, g_mario_drawing2_stroke33_y,
};
const int *g_mario_drawing2_stroke_progress[34] = {
    g_mario_drawing2_stroke00_progress, g_mario_drawing2_stroke01_progress, g_mario_drawing2_stroke02_progress, g_mario_drawing2_stroke03_progress,
    g_mario_drawing2_stroke04_progress, g_mario_drawing2_stroke05_progress, g_mario_drawing2_stroke06_progress, g_mario_drawing2_stroke07_progress,
    g_mario_drawing2_stroke08_progress, g_mario_drawing2_stroke09_progress, g_mario_drawing2_stroke10_progress, g_mario_drawing2_stroke11_progress,
    g_mario_drawing2_stroke12_progress, g_mario_drawing2_stroke13_progress, g_mario_drawing2_stroke14_progress, g_mario_drawing2_stroke15_progress,
    g_mario_drawing2_stroke16_progress, g_mario_drawing2_stroke17_progress, g_mario_drawing2_stroke18_progress, g_mario_drawing2_stroke19_progress,
    g_mario_drawing2_stroke20_progress, g_mario_drawing2_stroke21_progress, g_mario_drawing2_stroke22_progress, g_mario_drawing2_stroke23_progress,
    g_mario_drawing2_stroke24_progress, g_mario_drawing2_stroke25_progress, g_mario_drawing2_stroke26_progress, g_mario_drawing2_stroke27_progress,
    g_mario_drawing2_stroke28_progress, g_mario_drawing2_stroke29_progress, g_mario_drawing2_stroke30_progress, g_mario_drawing2_stroke31_progress,
    g_mario_drawing2_stroke32_progress, g_mario_drawing2_stroke33_progress,
};
const unsigned char *g_mario_drawing3_stroke_xs[37] = {
    g_mario_drawing3_stroke00_x, g_mario_drawing3_stroke01_x, g_mario_drawing3_stroke02_x, g_mario_drawing3_stroke03_x,
    g_mario_drawing3_stroke04_x, g_mario_drawing3_stroke05_x, g_mario_drawing3_stroke06_x, g_mario_drawing3_stroke07_x,
    g_mario_drawing3_stroke08_x, g_mario_drawing3_stroke09_x, g_mario_drawing3_stroke10_x, g_mario_drawing3_stroke11_x,
    g_mario_drawing3_stroke12_x, g_mario_drawing3_stroke13_x, g_mario_drawing3_stroke14_x, g_mario_drawing3_stroke15_x,
    g_mario_drawing3_stroke16_x, g_mario_drawing3_stroke17_x, g_mario_drawing3_stroke18_x, g_mario_drawing3_stroke19_x,
    g_mario_drawing3_stroke20_x, g_mario_drawing3_stroke21_x, g_mario_drawing3_stroke22_x, g_mario_drawing3_stroke23_x,
    g_mario_drawing3_stroke24_x, g_mario_drawing3_stroke25_x, g_mario_drawing3_stroke26_x, g_mario_drawing3_stroke27_x,
    g_mario_drawing3_stroke28_x, g_mario_drawing3_stroke29_x, g_mario_drawing3_stroke30_x, g_mario_drawing3_stroke31_x,
    g_mario_drawing3_stroke32_x, g_mario_drawing3_stroke33_x, g_mario_drawing3_stroke34_x, g_mario_drawing3_stroke35_x,
    g_mario_drawing3_stroke36_x,
};
const unsigned char *g_mario_drawing3_stroke_ys[37] = {
    g_mario_drawing3_stroke00_y, g_mario_drawing3_stroke01_y, g_mario_drawing3_stroke02_y, g_mario_drawing3_stroke03_y,
    g_mario_drawing3_stroke04_y, g_mario_drawing3_stroke05_y, g_mario_drawing3_stroke06_y, g_mario_drawing3_stroke07_y,
    g_mario_drawing3_stroke08_y, g_mario_drawing3_stroke09_y, g_mario_drawing3_stroke10_y, g_mario_drawing3_stroke11_y,
    g_mario_drawing3_stroke12_y, g_mario_drawing3_stroke13_y, g_mario_drawing3_stroke14_y, g_mario_drawing3_stroke15_y,
    g_mario_drawing3_stroke16_y, g_mario_drawing3_stroke17_y, g_mario_drawing3_stroke18_y, g_mario_drawing3_stroke19_y,
    g_mario_drawing3_stroke20_y, g_mario_drawing3_stroke21_y, g_mario_drawing3_stroke22_y, g_mario_drawing3_stroke23_y,
    g_mario_drawing3_stroke24_y, g_mario_drawing3_stroke25_y, g_mario_drawing3_stroke26_y, g_mario_drawing3_stroke27_y,
    g_mario_drawing3_stroke28_y, g_mario_drawing3_stroke29_y, g_mario_drawing3_stroke30_y, g_mario_drawing3_stroke31_y,
    g_mario_drawing3_stroke32_y, g_mario_drawing3_stroke33_y, g_mario_drawing3_stroke34_y, g_mario_drawing3_stroke35_y,
    g_mario_drawing3_stroke36_y,
};
const int *g_mario_drawing3_stroke_progress[37] = {
    g_mario_drawing3_stroke00_progress, g_mario_drawing3_stroke01_progress, g_mario_drawing3_stroke02_progress, g_mario_drawing3_stroke03_progress,
    g_mario_drawing3_stroke04_progress, g_mario_drawing3_stroke05_progress, g_mario_drawing3_stroke06_progress, g_mario_drawing3_stroke07_progress,
    g_mario_drawing3_stroke08_progress, g_mario_drawing3_stroke09_progress, g_mario_drawing3_stroke10_progress, g_mario_drawing3_stroke11_progress,
    g_mario_drawing3_stroke12_progress, g_mario_drawing3_stroke13_progress, g_mario_drawing3_stroke14_progress, g_mario_drawing3_stroke15_progress,
    g_mario_drawing3_stroke16_progress, g_mario_drawing3_stroke17_progress, g_mario_drawing3_stroke18_progress, g_mario_drawing3_stroke19_progress,
    g_mario_drawing3_stroke20_progress, g_mario_drawing3_stroke21_progress, g_mario_drawing3_stroke22_progress, g_mario_drawing3_stroke23_progress,
    g_mario_drawing3_stroke24_progress, g_mario_drawing3_stroke25_progress, g_mario_drawing3_stroke26_progress, g_mario_drawing3_stroke27_progress,
    g_mario_drawing3_stroke28_progress, g_mario_drawing3_stroke29_progress, g_mario_drawing3_stroke30_progress, g_mario_drawing3_stroke31_progress,
    g_mario_drawing3_stroke32_progress, g_mario_drawing3_stroke33_progress, g_mario_drawing3_stroke34_progress, g_mario_drawing3_stroke35_progress,
    g_mario_drawing3_stroke36_progress,
};
