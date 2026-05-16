/*
 * bsp_hall.c - HALL传感器驱动
 *   PA0 = HALL输入
 *   高电平 = 释放唤醒(HALL_RELEASED)
 *   低电平 = 识别关机(HALL_RECOGNIZED)
 */
#include "bsp_hall.h"

/* PA0 = HALL输入，EXTI0上升沿唤醒 */
#define HALL_PIN          GPIO_PIN_0
#define HALL_PORT         GPIOA
#define HALL_EXTI_LINE    EXTI_0

/* HALL唤醒标志位: 由EXTI0中断回调置1 */
volatile uint8_t g_hall_wakeup_flag = 0;

/*
 * bsp_hall_init - HALL GPIO初始化
 *   参数: 无 / 返回: 无
 *   说明: PA0配置为下拉输入(默认低电平=识别关机状态)
 */
void bsp_hall_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);

    /*
     * PA0: 输入模式 + 下拉
     *   HALL释放→高电平→唤醒; HALL吸合→低电平→关机
     */
    gpio_mode_set(HALL_PORT, GPIO_MODE_INPUT, GPIO_PUPD_PULLDOWN, HALL_PIN);
}

/*
 * bsp_hall_get_state - 读取HALL状态
 *   参数: 无
 *   返回: HALL_RELEASED(1=高电平) 或 HALL_RECOGNIZED(0=低电平)
 */
uint8_t bsp_hall_get_state(void)
{
    /* 读取PA0输入电平 */
    if(gpio_input_bit_get(HALL_PORT, HALL_PIN) != RESET) {
        return HALL_RELEASED;
    }
    return HALL_RECOGNIZED;
}

/*
 * bsp_hall_exti_init - HALL EXTI初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA0为EXTI0上升沿中断(HALL释放=高→唤醒MCU)
 */
void bsp_hall_exti_init(void)
{
    rcu_periph_clock_enable(RCU_SYSCFG);

    /*
     * SYSCFG_EXTISS: 配置EXTI0信号源 = PA0
     */
    syscfg_exti_line_config(EXTI_SOURCE_GPIOA, EXTI_SOURCE_PIN0);

    /*
     * EXTI0: 上升沿触发
     *   HALL由低→高跳变时触发中断(磁铁释放)
     */
    exti_init(HALL_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_RISING);

    /*
     * EXTI_INTEN: 使能EXTI0中断
     */
    exti_interrupt_enable(HALL_EXTI_LINE);

    /*
     * NVIC: EXTI0独立中断向量，优先级1(最高)
     */
    nvic_irq_enable(EXTI0_IRQn, 1U);
}

/*
 * hall_exti_callback - HALL EXTI中断回调
 *   参数: 无 / 返回: 无
 *   说明: 由EXTI0_IRQHandler调用，设置HALL唤醒标志位
 */
void hall_exti_callback(void)
{
    g_hall_wakeup_flag = 1;
}
