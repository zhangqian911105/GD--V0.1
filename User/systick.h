#ifndef SYSTICK_H
#define SYSTICK_H

#include "gd32c2x1.h"

/*
 * systick_config - SysTick系统滴答定时器初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置SysTick产生1ms定时中断，用于系统延时和状态机定时
 */
void systick_config(void);

/*
 * delay_1ms - 毫秒级延时（阻塞方式）
 *   参数: count - 延时时长(ms)
 *   返回: 无
 *   说明: 基于SysTick中断递减计数的阻塞延时
 */
void delay_1ms(uint32_t count);

/*
 * delay_decrement - SysTick中断中的延时计数器递减
 *   参数: 无 / 返回: 无
 *   说明: 由SysTick_Handler()调用，每1ms递减一次延时计数
 */
void delay_decrement(void);

#endif /* SYSTICK_H */
