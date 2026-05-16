#ifndef BSP_AW20036_H
#define BSP_AW20036_H

#include "gd32c2x1.h"

/* AW20036 LED驱动器: 12颗RGB LED = 36通道, I2C地址0x3A(AD拉低) */
#define AW20036_LED_NUM     12   /* LED数量(每颗含RGB三通道) */
#define AW20036_RGB_NUM     (AW20036_LED_NUM * 3)  /* 总PWM通道数 */

/*
 * bsp_aw20036_init - AW20036 LED驱动初始化
 *   参数: 无 / 返回: 无
 *   说明: 初始化PA2使能脚(高电平)，I2C复位芯片，配置GCCR(电流30mA+使能)，
 *         WORK_MODE=0x00(自动模式)，所有LED设为PWM模式，亮度初始为0。
 */
void bsp_aw20036_init(void);

/*
 * bsp_aw20036_set_led - 控制单颗LED颜色
 *   参数: led_index(0-11), r(0-255), g(0-255), b(0-255)
 *   返回: 无
 *   说明: 超出范围自动忽略，通过Page4 PWM寄存器直接写入RGB值
 */
void bsp_aw20036_set_led(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b);

/*
 * bsp_aw20036_clear_all - 关闭所有LED
 *   参数: 无 / 返回: 无
 */
void bsp_aw20036_clear_all(void);

/*
 * bsp_aw20036_comet_effect - 彗星灯效(拖尾亮4颗依次移动)
 *   参数: r,g,b - 彗星颜色(头灯最亮，尾灯最暗)
 *   返回: 无
 *   说明: 每次调用移动一个位置，需周期性调用实现动画效果
 */
void bsp_aw20036_comet_effect(uint8_t r, uint8_t g, uint8_t b);

#endif /* BSP_AW20036_H */
