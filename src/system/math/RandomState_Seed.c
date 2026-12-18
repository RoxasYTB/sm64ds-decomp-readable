/* Seed a RandomIntInternal state word (its neighbour, the LCG
   seed * 0x19660d + 0x3c6ef35f). Every caller: daFish_c and dScMgCoin_c
   seed their mSeed with 1, as __sinit_02074dc4 and __sinit_02074e44 seed
   gMinigameRng and gActorRng; d_a_ply_methods.cpp and InitBacklightAndRandom seed
   data_ov002_0210e160 and gMinigameRng with 1234; and d_s_stage_methods.cpp
   reseeds gActorRng from the input record's frame counter
   (Link_GetFrameCounter). */
void RandomState_Seed(int *p, int v)
{
    p[0] = v;
}
