#ifndef BSP_LOWPOWER_H
#define BSP_LOWPOWER_H

#include "gd32c2x1.h"

/*
 * bsp_lowpower_wakeup_init - 低功耗唤醒源初始化
 *   参数: 无 / 返回: 无
 *   说明: 初始化HALL（PA0 EXTI0）和SC7061（PB6 EXTI6）两个唤醒源，
 *         同时使能PMU时钟供后续待机使用。
 */
void bsp_lowpower_wakeup_init(void);

/*
 * bsp_lowpower_enter_standby - 进入待机模式
 *   参数: 无 / 返回: 无(函数不返回)
 *   说明: 使能EXTI0+EXTI6中断唤醒源，调用pmu_to_standbymode()进入待机，
 *         唤醒后芯片复位从头执行。
 */
void bsp_lowpower_enter_standby(void);

#endif /* BSP_LOWPOWER_H */
