#ifndef SM64DS_MATH_APPROACH_H
#define SM64DS_MATH_APPROACH_H

void update_angle(short &, short, int, short);

int approach_linear(int &, int, int);
bool approach_linear(short &, short, short);

int approach_linear2(unsigned char &, int, int);
int approach_linear2(short &, short, short);

struct Vector3;
int approach_linear(Vector3 &, const Vector3 &, int);

#endif
