#define RANDOM_LCG_MULTIPLIER 0x19660d   /* 1664525 */
#define RANDOM_LCG_INCREMENT  0x3c6ef35f /* 1013904223 */

int RandomIntInternal(int* seed) {
    *seed = *seed * RANDOM_LCG_MULTIPLIER + RANDOM_LCG_INCREMENT;
    return *seed;
}
