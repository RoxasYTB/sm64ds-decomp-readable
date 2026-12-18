extern int ACTOR_DEBUG_NAMES[];
char sActorDebugNameError[8] = "*ERROR*";
int GetActorDebugName(unsigned int i) {
    return (i < 0x188) ? ACTOR_DEBUG_NAMES[i] : (int)&sActorDebugNameError;
}
