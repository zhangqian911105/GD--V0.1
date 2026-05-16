#ifndef BSP_ULTRASONIC_H
#define BSP_ULTRASONIC_H

#include "gd32c2x1.h"

/*
 * bsp_ultrasonic_init - 超声互补PWM初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA8(TIMER0_CH0)+PA7(TIMER0_CH0N)为互补PWM输出，
 *         频率40KHz，占空比50%，死区时间0.25μs(DT=12@48MHz)，
 *         BREAK功能关闭，主输出使能。
 */
void bsp_ultrasonic_init(void);

/*
 * bsp_ultrasonic_on - 开启超声
 *   参数: 无 / 返回: 无
 */
void bsp_ultrasonic_on(void);

/*
 * bsp_ultrasonic_off - 关闭超声
 *   参数: 无 / 返回: 无
 */
void bsp_ultrasonic_off(void);

#endif /* BSP_ULTRASONIC_H */
