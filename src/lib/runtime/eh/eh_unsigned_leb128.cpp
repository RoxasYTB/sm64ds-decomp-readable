unsigned char* ReadUnsignedVarInt(unsigned char* cursor, int* output)
{
    unsigned int b0 = cursor[0];
    if ((b0 & 1) == 0) {
        *output = b0 >> 1;
        return cursor + 1;
    }
    {
        unsigned int b1 = cursor[1];
        if ((b0 & 2) == 0) {
            *output = b1 | ((b0 >> 2) << 8);
            return cursor + 2;
        }
        {
            unsigned int b2 = cursor[2];
            if ((b0 & 4) == 0) {
                *output = ((b0 >> 3) << 16) | (b1 << 8) | b2;
                return cursor + 3;
            }
            {
                unsigned int b3 = cursor[3];
                *output = ((b0 >> 3) << 24) | (b1 << 16) | (b2 << 8) | b3;
                return cursor + 4;
            }
        }
    }
}
