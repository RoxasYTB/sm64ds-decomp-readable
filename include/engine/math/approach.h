#ifndef SM64DS_MATH_APPROACH_H
#define SM64DS_MATH_APPROACH_H

void update_angle(short&, short, int, short);

int approach_linear(int&, int, int);
bool approach_linear(short&, short, short);

int approach_linear2(unsigned char&, int, int);
int approach_linear2(short&, short, short);

struct FxVec3;
int approach_linear(FxVec3&, const FxVec3&, int);

#endif
