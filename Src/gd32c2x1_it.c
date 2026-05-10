#include "gd32c2x1_it.h"
#include "main.h"
#include "systick.h"
#include "bsp_lowpower.h"
#include "bsp_hall.h"

void NMI_Handler(void)
{
    while(1) {
    }
}

void HardFault_Handler(void)
{
    while(1) {
    }
}

void SVC_Handler(void)
{
    while(1) {
    }
}

void PendSV_Handler(void)
{
    while(1) {
    }
}

void SysTick_Handler(void)
{
    delay_decrement();
}

void EXTI0_IRQHandler(void)
{
    if(SET == exti_interrupt_flag_get(EXTI_0)) {
        exti_interrupt_flag_clear(EXTI_0);
        bsp_lowpower_wakeup_callback();
    }
}

void EXTI5_9_IRQHandler(void)
{
    if(SET == exti_interrupt_flag_get(EXTI_6)) {
        exti_interrupt_flag_clear(EXTI_6);
        bsp_lowpower_wakeup_callback();
    }
}
