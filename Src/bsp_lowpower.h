#ifndef BSP_LOWPOWER_H
#define BSP_LOWPOWER_H

#include "gd32c2x1.h"

void bsp_lowpower_exti_init(void);
void bsp_lowpower_wakeup_enable(void);
void bsp_lowpower_wakeup_disable(void);
void bsp_lowpower_enter_standby(void);
void bsp_lowpower_enter_deepsleep(void);

extern void bsp_lowpower_wakeup_callback(void);

#endif
