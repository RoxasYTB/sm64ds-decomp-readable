#ifndef SM64DS_MATH_APPROACH_H
#define SM64DS_MATH_APPROACH_H

void UpdateAngle(short &, short, int, short);

int ApproachLinear(int &, int, int);
bool ApproachLinear(short &, short, short);

int ApproachLinear2(unsigned char &, int, int);
int ApproachLinear2(short &, short, short);

struct Vector3;
int ApproachLinear(Vector3 &, const Vector3 &, int);

#endif
