#define CATCH_DECIMAL_BASE 10

int __throw_catch_compare(const unsigned char* throwtype, const unsigned char* catchtype, int* offset_result)
{
    const unsigned char* cptr1;
    const unsigned char* cptr2;

    *offset_result = 0;
    if ((cptr2 = catchtype) == 0) {
        return 1;
    }
    cptr1 = throwtype;
    if (*cptr2 == 'P') {
        cptr2++;
        if (*cptr2 == 'V')
            cptr2++;
        if (*cptr2 == 'K')
            cptr2++;
        if (*cptr2 == 'v') {
            if (*cptr1 == 'P' || *cptr1 == '*')
                return 1;
        }
        cptr2 = catchtype;
    }
    switch (*cptr1) {
        case '*':
        case '!':
            if (*cptr1++ != *cptr2++)
                return 0;
            for (;;) {
                if (*cptr1 == *cptr2++) {
                    if (*cptr1++ == '!') {
                        int byte_offset;
                        for (byte_offset = 0; *cptr1 != '!';)
                            byte_offset = byte_offset * CATCH_DECIMAL_BASE + *cptr1++ - '0';
                        *offset_result = byte_offset;
                        return 1;
                    }
                } else {
                    while (*cptr1++ != '!') {
                    }
                    while (*cptr1++ != '!') {
                    }
                    if (*cptr1 == 0)
                        return 0;
                    cptr2 = catchtype + 1;
                }
            }
    }
    while ((*cptr1 == 'P' || *cptr1 == 'R') && *cptr1 == *cptr2) {
        cptr1++;
        cptr2++;
        if (*cptr2 == 'K') {
            if (*cptr1 == 'K')
                cptr1++;
            cptr2++;
        }
        if (*cptr1 == 'K')
            return 0;
        if (*cptr2 == 'V') {
            if (*cptr1 == 'V')
                cptr1++;
            cptr2++;
        }
        if (*cptr1 == 'V')
            return 0;
    }
    for (; *cptr1 == *cptr2; cptr1++, cptr2++) {
        if (*cptr1 == 0)
            return 1;
    }
    return 0;
}
