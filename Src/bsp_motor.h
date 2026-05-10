#ifndef BSP_MOTOR_H
#define BSP_MOTOR_H

#include "gd32c2x1.h"

#define MOTOR_FREQ_HZ              20000U
#define MOTOR_PWM_PERIOD            2399U

void bsp_motor_init(void);
void bsp_motor_enable(void);
void bsp_motor_disable(void);
void bsp_motor_set_duty(uint16_t duty);

#endif
