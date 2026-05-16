#ifndef BSP_HALL_H
#define BSP_HALL_H

#include "gd32c2x1.h"

/*
 * HALL状态: 1 = 释放唤醒(高电平), 0 = 识别关机(低电平)
 */
#define HALL_RELEASED    1
#define HALL_RECOGNIZED  0

/*
 * bsp_hall_init - HALL传感器GPIO初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA0为下拉输入模式，用于检测HALL状态
 */
void bsp_hall_init(void);

/*
 * bsp_hall_get_state - 读取HALL传感器状态
 *   参数: 无
 *   返回: HALL_RELEASED(1)或HALL_RECOGNIZED(0)
 */
uint8_t bsp_hall_get_state(void);

/*
 * bsp_hall_exti_init - HALL唤醒中断初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA0为EXTI0上升沿中断，HALL释放时唤醒MCU
 */
void bsp_hall_exti_init(void);

/*
 * hall_exti_callback - HALL中断回调函数
 *   参数: 无 / 返回: 无
 *   说明: 由EXTI0_IRQHandler调用，设置g_hall_wakeup_flag标志位
 */
void hall_exti_callback(void);

/* HALL唤醒标志位: 1=HALL释放唤醒, 0=未唤醒 */
extern volatile uint8_t g_hall_wakeup_flag;

#endif /* BSP_HALL_H */
