/* The debug name of the current stage, for the crash screen's
 * "StageNo %2d:%s" line (ShowCrashScreen.cpp). STAGE_DEBUG_NAMES holds the
 * 0x34 stage names ("Test Map", "Main Castle Map", "Castle 1F", ...
 * "Vs Main"), and an out-of-range id gets "*NOT STAGE*" (sStageDebugNameNotStage).
 * The stage twin of GetActorDebugName. */
extern signed char gCurrentSublevel; /* the current level id */
extern char *STAGE_DEBUG_NAMES[];
#define STAGE_DEBUG_NAME_COUNT 0x34 /* entries of STAGE_DEBUG_NAMES */
char sStageDebugNameNotStage[12] = "*NOT STAGE*";
char *GetStageDebugName(void) {
    unsigned int i = gCurrentSublevel;
    return i < STAGE_DEBUG_NAME_COUNT ? STAGE_DEBUG_NAMES[i] : sStageDebugNameNotStage;
}
