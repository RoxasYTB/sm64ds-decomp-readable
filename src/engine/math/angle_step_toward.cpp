extern "C" int __aeabi_idiv(int a, int b);

extern "C" int approach_angle(short* cur, short target, int divisor, int band, int max_step)
{
    int difference;
    short c;
    c = *cur;
    difference = (((long long)(short)(target - c)));
    if (c != target) {
        int step = (short)__aeabi_idiv(difference, divisor);
        if (step > max_step || step < -max_step) {
            if (step > band)
                step = band;
            else if (step < -band)
                step = (short)-band;
            *cur = *cur + step;
        } else if (difference >= 0) {
            *cur = *cur + max_step;
            if ((short)(target - *cur) <= 0)
                *cur = target;
        } else {
            *cur = *cur - max_step;
            if ((short)(target - *cur) >= 0)
                *cur = target;
        }
    }
    return target - *cur;
}

void update_angle(short& angle, short target, int divisor, short max_step)
{
    short difference = target - angle;
    short step = difference / divisor;
    if (step > max_step) {
        angle += max_step;
    } else if (step < -max_step) {
        angle -= max_step;
    } else {
        angle += step;
    }
}

int approach_linear2(unsigned char& value, int target, int step)
{
    int cur;
    int ip;
    if (step != 0) {
        cur = value;
        if (cur > target)
            step = (short)(-step);
        ip = (short)(cur + step);
        if (step * (ip - target) >= 0) {
            value = target;
            return 1;
        }
        value = ip;
    } else if (value == target) {
        return 1;
    }
    return 0;
}

int approach_linear2(short& x, short target, short step)
{
    if (step != 0) {
        if (x > target)
            step = -step;
        x += step;
        if (step * (x - target) >= 0) {
            x = target;
            return 1;
        }
    } else if (x == target) {
        return 1;
    }
    return 0;
}

int approach_linear(int& ref, int target, int step)
{
    if (step != 0) {
        if (ref > target)
            step = -step;
        ref = ref + step;
        if ((long long)step * (ref - target) >= 0) {
            ref = target;
            return 1;
        }
    } else if (ref == target) {
        return 1;
    }
    return 0;
}

bool approach_linear(short& x, short target, short step)
{
    if (step != 0) {
        short d = (x - target);
        if (d > 0)
            step = -step;
        x += step;
        d = (x - target);
        if (step * d >= 0) {
            x = target;
            return true;
        }
    } else if (x == target) {
        return true;
    }
    return false;
}
