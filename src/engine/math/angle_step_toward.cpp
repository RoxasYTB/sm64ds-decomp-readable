extern "C" int __aeabi_idiv(int a, int b);

extern "C" int approach_angle(short* current, short target, int divisor, int band, int max_step)
{
    int difference;
    short c;
    c = *current;
    difference = (((long long)(short)(target - c)));
    if (c != target) {
        int step = (short)__aeabi_idiv(difference, divisor);
        if (step > max_step || step < -max_step) {
            if (step > band)
                step = band;
            else if (step < -band)
                step = (short)-band;
            *current = *current + step;
        } else if (difference >= 0) {
            *current = *current + max_step;
            if ((short)(target - *current) <= 0)
                *current = target;
        } else {
            *current = *current - max_step;
            if ((short)(target - *current) >= 0)
                *current = target;
        }
    }
    return target - *current;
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
    int current;
    int cur_value;
    if (step != 0) {
        current = value;
        if (current > target)
            step = (short)(-step);
        cur_value = (short)(current + step);
        if (step * (cur_value - target) >= 0) {
            value = target;
            return 1;
        }
        value = cur_value;
    } else if (value == target) {
        return 1;
    }
    return 0;
}

int approach_linear2(short& x, short target, short step_by)
{
    if (step_by != 0) {
        if (x > target)
            step_by = -step_by;
        x += step_by;
        if (step_by * (x - target) >= 0) {
            x = target;
            return 1;
        }
    } else if (x == target) {
        return 1;
    }
    return 0;
}

int approach_linear(int& ref_value, int target, int step)
{
    if (step != 0) {
        if (ref_value > target)
            step = -step;
        ref_value = ref_value + step;
        if ((long long)step * (ref_value - target) >= 0) {
            ref_value = target;
            return 1;
        }
    } else if (ref_value == target) {
        return 1;
    }
    return 0;
}

bool approach_linear(short& x, short target, short step)
{
    if (step != 0) {
        short diff = (x - target);
        if (diff > 0)
            step = -step;
        x += step;
        diff = (x - target);
        if (step * diff >= 0) {
            x = target;
            return true;
        }
    } else if (x == target) {
        return true;
    }
    return false;
}
