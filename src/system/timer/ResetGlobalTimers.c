/* Zero gGlobalTimer and gUnusedGlobalTimer at boot (InitGame). The text
   boxes (Message2.cpp, Message3.cpp), dScStage_c::RenderBouncingArrows and
   the Monte Carlo cards blink on gGlobalTimer's low bits, and the star
   select spins a model by it, so it reads as a running frame count. */
extern int gGlobalTimer, gUnusedGlobalTimer;
void ResetGlobalTimers(void) {
    gGlobalTimer = 0;
    gUnusedGlobalTimer = 0;
}
