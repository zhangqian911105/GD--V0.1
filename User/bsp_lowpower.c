/*
 * bsp_lowpower.c - 低功耗管理驱动
 *   待机模式(STANDBY): 最低功耗，唤醒后从头执行
 *   唤醒源: PA0(HALL EXTI0) + PB6(SC7061 EXTI6)
 */
#include "bsp_lowpower.h"
#include "bsp_hall.h"
#include "bsp_sc7061.h"

/*
 * bsp_lowpower_wakeup_init - 低功耗唤醒源初始化
 *   参数: 无 / 返回: 无
 *   说明: 初始化两个唤醒源:
 *         - PA0 EXTI0 上升沿 (HALL释放)
 *         - PB6 EXTI6 下降沿 (USB充电插入)
 *         使能PMU时钟用于后续待机操作
 */
void bsp_lowpower_wakeup_init(void)
{
    /* 初始化HALL EXTI0唤醒源 */
    bsp_hall_exti_init();

    /* 初始化SC7061 EXTI6唤醒源 */
    bsp_sc7061_exti_init();

    /* 使能PMU时钟 (低功耗管理单元) */
    rcu_periph_clock_enable(RCU_PMU);
}

/*
 * bsp_lowpower_enter_standby - 进入待机模式
 *   参数: 无 / 返回: 无(函数不返回)
 *   说明:
 *     PMU_CTL0 BIT[1] STBMOD - 待机模式:
 *       关闭内核电压域, 关闭HSI/HSE/PLL, SRAM/寄存器全部丢失
 *       仅WKUP引脚或EXTI可唤醒，唤醒后芯片复位
 *     进入流程:
 *       1. 使能PMU时钟
 *       2. pmu_backup_write_enable() - 解锁备份域写保护
 *       3. 使能EXTI0/EXTI6中断(唤醒源)
 *       4. pmu_to_standbymode() - 执行WFI进入待机
 */
void bsp_lowpower_enter_standby(void)
{
    rcu_periph_clock_enable(RCU_PMU);

    /*
     * PMU_CTL0 BIT[2] BKPWEN - 备份域写使能
     *   必须先使能才能配置唤醒源
     */
    pmu_backup_write_enable();

    /*
     * 重新使能唤醒源中断(待机模式下EXTI需重新配置)
     *   EXTI0: PA0 HALL唤醒
     *   EXTI6: PB6 SC7061唤醒
     */
    exti_interrupt_enable(EXTI_0);
    exti_interrupt_enable(EXTI_6);

    /*
     * pmu_to_standbymode():
     *   设置PMU_CTL0 STBMOD位→清除WUF标志→执行WFI指令
     *   芯片进入待机，等待EXTI唤醒后复位启动
     */
    pmu_to_standbymode();

    /* 不会执行到这里(待机唤醒=芯片复位) */
    while(1) {
    }
}
