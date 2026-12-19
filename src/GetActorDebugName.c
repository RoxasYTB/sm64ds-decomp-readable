#define ACTOR_DEBUG_NAME_COUNT 0x188

extern int ACTOR_DEBUG_NAMES[];
char sActorDebugNameError[8] = "*ERROR*";
int GetActorDebugName(unsigned int i) {
    return (i < ACTOR_DEBUG_NAME_COUNT) ? ACTOR_DEBUG_NAMES[i] : (int)&sActorDebugNameError;
}
