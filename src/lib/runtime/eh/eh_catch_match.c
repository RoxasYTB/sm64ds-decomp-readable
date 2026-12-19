#define CATCH_DECIMAL_BASE 10

int __throw_catch_compare(const unsigned char* throwtype, const unsigned char* catchtype, int* offset_out)
{
    const unsigned char* throw_ptr;
    const unsigned char* catch_ptr;

    *offset_out = 0;
    if ((catch_ptr = catchtype) == 0) {
        return 1;
    }
    throw_ptr = throwtype;
    if (*catch_ptr == 'P') {
        catch_ptr++;
        if (*catch_ptr == 'V')
            catch_ptr++;
        if (*catch_ptr == 'K')
            catch_ptr++;
        if (*catch_ptr == 'v') {
            if (*throw_ptr == 'P' || *throw_ptr == '*')
                return 1;
        }
        catch_ptr = catchtype;
    }
    switch (*throw_ptr) {
        case '*':
        case '!':
            if (*throw_ptr++ != *catch_ptr++)
                return 0;
            for (;;) {
                if (*throw_ptr == *catch_ptr++) {
                    if (*throw_ptr++ == '!') {
                        int byte_offset;
                        for (byte_offset = 0; *throw_ptr != '!';)
                            byte_offset = byte_offset * CATCH_DECIMAL_BASE + *throw_ptr++ - '0';
                        *offset_out = byte_offset;
                        return 1;
                    }
                } else {
                    while (*throw_ptr++ != '!') {
                    }
                    while (*throw_ptr++ != '!') {
                    }
                    if (*throw_ptr == 0)
                        return 0;
                    catch_ptr = catchtype + 1;
                }
            }
    }
    while ((*throw_ptr == 'P' || *throw_ptr == 'R') && *throw_ptr == *catch_ptr) {
        throw_ptr++;
        catch_ptr++;
        if (*catch_ptr == 'K') {
            if (*throw_ptr == 'K')
                throw_ptr++;
            catch_ptr++;
        }
        if (*throw_ptr == 'K')
            return 0;
        if (*catch_ptr == 'V') {
            if (*throw_ptr == 'V')
                throw_ptr++;
            catch_ptr++;
        }
        if (*throw_ptr == 'V')
            return 0;
    }
    for (; *throw_ptr == *catch_ptr; throw_ptr++, catch_ptr++) {
        if (*throw_ptr == 0)
            return 1;
    }
    return 0;
}
