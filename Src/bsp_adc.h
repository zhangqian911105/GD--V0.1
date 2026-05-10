#ifndef BSP_ADC_H
#define BSP_ADC_H

#include "gd32c2x1.h"

#define ADC_VREF_MV                 3300U
#define ADC_RESOLUTION              4096U
#define ADC_BATT_DIVIDER            2U
#define ADC_BATT_FULL_MV            4200U

void bsp_adc_init(void);
uint16_t bsp_adc_read_raw(void);
uint32_t bsp_adc_read_batt_mv(void);

#endif
