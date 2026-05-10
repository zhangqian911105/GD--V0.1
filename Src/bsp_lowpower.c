#include "bsp_lowpower.h"
#include "systick.h"

void bsp_lowpower_exti_init(void)
{
    rcu_periph_clock_enable(RCU_SYSCFG);
    rcu_periph_clock_enable(RCU_PMU);

    syscfg_exti_line_config(EXTI_SOURCE_GPIOA, EXTI_SOURCE_PIN0);
    exti_init(EXTI_0, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_enable(EXTI_0);
    nvic_irq_enable(EXTI0_IRQn, 1U);

    syscfg_exti_line_config(EXTI_SOURCE_GPIOB, EXTI_SOURCE_PIN6);
    exti_init(EXTI_6, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_enable(EXTI_6);
    nvic_irq_enable(EXTI5_9_IRQn, 2U);
}

void bsp_lowpower_wakeup_enable(void)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_wakeup_pin_enable(PMU_WAKEUP_PIN0);
    pmu_wakeup_pin_enable(PMU_WAKEUP_PIN2);
}

void bsp_lowpower_wakeup_disable(void)
{
    pmu_wakeup_pin_disable(PMU_WAKEUP_PIN0);
    pmu_wakeup_pin_disable(PMU_WAKEUP_PIN2);
}

void bsp_lowpower_enter_standby(void)
{
    bsp_lowpower_wakeup_enable();
    pmu_to_standbymode();
}

void bsp_lowpower_enter_deepsleep(void)
{
    bsp_lowpower_wakeup_enable();
    pmu_to_deepsleepmode(WFI_CMD, PMU_DEEPSLEEP);
}

__attribute__((weak)) void bsp_lowpower_wakeup_callback(void)
{
}
