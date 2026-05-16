#ifndef BSP_ADC_H
#define BSP_ADC_H

#include "gd32c2x1.h"

/*
 * bsp_adc_init - ADC硬件初始化
 *   参数: 无
 *   返回: 无
 *   说明: 配置PA6为模拟输入，ADC单通道规则组采集，12位分辨率，右对齐，
 *         采样时钟=CK_SYS/1，采样时间19.5个ADC时钟周期。
 *         电池满电4.2V，经电阻分压½后进入ADC。
 */
void bsp_adc_init(void);

/*
 * bsp_adc_get_battery_voltage_mv - 获取电池电压(mV)
 *   参数: 无
 *   返回: 电池电压值，单位mV
 *   说明: 软件触发ADC单次转换，轮询等待转换完成，
 *         电压 = ADC值 × VREF(3300mV) / 4096 × 2(分压比)
 */
uint16_t bsp_adc_get_battery_voltage_mv(void);

#endif /* BSP_ADC_H */
