#ifndef BSP_SC7061_H
#define BSP_SC7061_H

#include "gd32c2x1.h"

/*
 * SC7061充电状态枚举
 *   NOT_CHARGING - 未在充电
 *   PRE_CHARGE   - 预充电阶段
 *   CC_CHARGE    - 恒流充电阶段
 *   DONE         - 充电完成
 */
typedef enum {
    SC7061_CHG_NOT_CHARGING = 0,
    SC7061_CHG_PRE_CHARGE   = 1,
    SC7061_CHG_CC_CHARGE    = 2,
    SC7061_CHG_DONE         = 3
} sc7061_chg_status_t;

/*
 * bsp_sc7061_init - SC7061充电管理初始化
 *   参数: 无 / 返回: 无
 *   说明: 读取STAT1状态寄存器，关闭所有中断使能(INT0=0x00)
 */
void bsp_sc7061_init(void);

/*
 * bsp_sc7061_get_charge_status - 获取当前充电状态
 *   参数: 无
 *   返回: sc7061_chg_status_t 充电状态
 *   说明: 读取STAT1寄存器BIT[7:6]获取4种充电状态
 */
sc7061_chg_status_t bsp_sc7061_get_charge_status(void);

/*
 * bsp_sc7061_is_charge_full - 判断充电是否完成
 *   参数: 无
 *   返回: 1=已充满, 0=未充满
 */
uint8_t bsp_sc7061_is_charge_full(void);

/*
 * bsp_sc7061_exti_init - 充电唤醒中断初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PB6为下拉输入，使能EXTI6下降沿中断，用于USB插入唤醒MCU
 */
void bsp_sc7061_exti_init(void);

/*
 * sc7061_exti_callback - SC7061中断回调
 *   参数: 无 / 返回: 无
 *   说明: 由EXTI5_9_IRQHandler调用，设置g_sc7061_wakeup_flag标志位
 */
void sc7061_exti_callback(void);

/* SC7061充电唤醒标志位: 1=充电唤醒, 0=未唤醒 */
extern volatile uint8_t g_sc7061_wakeup_flag;

#endif /* BSP_SC7061_H */
