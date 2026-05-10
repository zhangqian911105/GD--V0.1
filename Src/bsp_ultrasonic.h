#ifndef BSP_ULTRASONIC_H
#define BSP_ULTRASONIC_H

#include "gd32c2x1.h"

#define ULTRASONIC_FREQ_HZ         40000U
#define ULTRASONIC_DEADTIME_NS     250U

void bsp_ultrasonic_init(void);
void bsp_ultrasonic_enable(void);
void bsp_ultrasonic_disable(void);

#endif
