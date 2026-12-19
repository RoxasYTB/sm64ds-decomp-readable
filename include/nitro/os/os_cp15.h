#ifndef SM64DS_CP15_H
#define SM64DS_CP15_H

namespace CP15 {
void set_mpu_data_region7(unsigned int);
unsigned int get_mpu_data_region7(void);
}

#endif
