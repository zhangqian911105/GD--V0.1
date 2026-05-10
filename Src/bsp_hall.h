#ifndef BSP_HALL_H
#define BSP_HALL_H

#include "gd32c2x1.h"

#define HALL_PIN                    GPIO_PIN_0
#define HALL_PORT                   GPIOA

#define HALL_STATE_RELEASED         1U
#define HALL_STATE_ATTACHED         0U

void bsp_hall_init(void);
uint8_t bsp_hall_read_state(void);

#endif
