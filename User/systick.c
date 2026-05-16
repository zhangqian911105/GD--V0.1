/*
 * systick.c - SysTick系统滴答定时器
 *   基于Cortex-M23内部SysTick定时器
 *   配置为1ms中断，用于系统延时和状态机定时
 */
#include "systick.h"

/* 延时计数器(volatile: 中断中修改，主循环中读取) */
volatile static uint32_t delay;

/*
 * systick_config - SysTick初始化(1ms周期)
 *   参数: 无 / 返回: 无
 *   说明:
 *     SysTick_Config(): 配置SysTick产生1ms中断
 *     LOAD = SystemCoreClock/1000 - 1 = 48000 - 1 = 47999
 *     48MHz / 1000 = 48000 tick = 1ms
 *     使用内部IRC48M时钟源, CLKSOURCE=1
 */
void systick_config(void)
{
    /*
     * SysTick->LOAD = SystemCoreClock/1000 - 1   (每1ms重新加载)
     * SysTick->VAL  = 0                            (清空当前值)
     * SysTick->CTRL = 0x7                          (CLKSOURCE=1, TICKINT=1, ENABLE=1)
     *   BIT[2] CLKSOURCE = 1 → 使用处理器时钟(CK_SYS=48MHz)
     *   BIT[1] TICKINT   = 1 → 使能SysTick中断
     *   BIT[0] ENABLE     = 1 → 使能计数器
     */
    SysTick_Config(SystemCoreClock / 1000U);
}

/*
 * delay_1ms - 阻塞延时
 *   参数: count - 延时时长(毫秒)
 *   返回: 无
 *   说明: 设置delay=count后轮询等待SysTick中断将其递减至0
 */
void delay_1ms(uint32_t count)
{
    delay = count;
    while(0U != delay) {
        /* 等待中断递减delay至0 */
    }
}

/*
 * delay_decrement - 中断中递减延时计数器
 *   参数: 无 / 返回: 无
 *   说明: 由SysTick_Handler()调用，每1ms将delay减1
 */
void delay_decrement(void)
{
    if(0U != delay) {
        delay--;
    }
}
