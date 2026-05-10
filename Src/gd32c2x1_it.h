#ifndef GD32C2X1_IT_H
#define GD32C2X1_IT_H

#include "gd32c2x1.h"

void NMI_Handler(void);
void HardFault_Handler(void);
void SVC_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);

#endif /* GD32C2X1_IT_H */
