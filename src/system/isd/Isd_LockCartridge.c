extern int Isd_TryLockCartridge(void *);

void Isd_LockCartridge(void *c)
{
    while (Isd_TryLockCartridge(c) == 0)
        ;
}
