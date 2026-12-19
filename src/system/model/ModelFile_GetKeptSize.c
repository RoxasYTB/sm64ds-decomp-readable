/* The word at +0x38 of a model file. TrimModelFile reallocates the file
   down to that size once it is set up (SetLoadedFile), so it is the part
   the file keeps. */
int ModelFile_GetKeptSize(int *p)
{
    return p[14]; // word 14 is at +0x38
}
