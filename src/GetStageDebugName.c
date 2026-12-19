extern signed char gCurrentSublevel;
extern char *STAGE_DEBUG_NAMES[];
#define STAGE_DEBUG_NAME_COUNT 0x34
char sStageDebugNameNotStage[12] = "*NOT STAGE*";
char *GetStageDebugName(void) {
    unsigned int i = gCurrentSublevel;
    return i < STAGE_DEBUG_NAME_COUNT ? STAGE_DEBUG_NAMES[i] : sStageDebugNameNotStage;
}
