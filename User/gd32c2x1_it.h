#ifndef GD32C2X1_IT_H
#define GD32C2X1_IT_H

#include "gd32c2x1.h"

/*
 * Cortex-M23 system exception handlers
 */
void NMI_Handler(void);
void HardFault_Handler(void);
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

/*
 * EXTI interrupt handlers
 *   EXTI0  - PA0 HALL wakeup
 *   EXTI5_9 - PB6 SC7061 charging wakeup
 */
void EXTI0_IRQHandler(void);
void EXTI5_9_IRQHandler(void);

/*
 * Peripheral interrupt handlers
 */
void ADC_IRQHandler(void);
void I2C0_EV_IRQHandler(void);
void I2C0_ER_IRQHandler(void);
void USART0_IRQHandler(void);

#endif /* GD32C2X1_IT_H */
