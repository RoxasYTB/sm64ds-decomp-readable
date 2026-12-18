extern int Isd_TryLockCartridge(void *);
/* Spin until Isd_TryLockCartridge takes the cartridge lock; c receives the saved
   IRQ/FIQ and lock flags that Isd_UnlockCartridge restores. */
void Isd_LockCartridge(void *c)
{
    while (Isd_TryLockCartridge(c) == 0)
        ;
}
