#ifndef BSP_MOTOR_H
#define BSP_MOTOR_H

#include "gd32c2x1.h"

/*
 * bsp_motor_init - 电机PWM初始化
 *   参数: 无
 *   返回: 无
 *   说明: 配置PA4为TIMER13_CH0输出，20KHz PWM，50%占空比，
 *         边沿对齐向上计数模式，PWM0模式。
 */
void bsp_motor_init(void);

/*
 * bsp_motor_on - 开启电机
 *   参数: 无 / 返回: 无
 *   说明: 使能TIMER13计数器，PWM输出开始
 */
void bsp_motor_on(void);

/*
 * bsp_motor_off - 关闭电机
 *   参数: 无 / 返回: 无
 *   说明: 占空比清0后停止TIMER13计数器
 */
void bsp_motor_off(void);

/*
 * bsp_motor_set_duty - 设置电机PWM占空比
 *   参数: duty_percent - 占空比百分比(0-100)
 *   返回: 无
 *   说明: 超出100自动限幅
 */
void bsp_motor_set_duty(uint8_t duty_percent);

#endif /* BSP_MOTOR_H */
