#include "bsp_adc.h"
#include "systick.h"

void bsp_adc_init(void)
{
    rcu_periph_clock_enable(RCU_ADC);
    rcu_adc_clock_config(0U, RCU_ADCCK_DIV4);

    adc_deinit();
    adc_resolution_config(ADC_RESOLUTION_12B);
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC_ROUTINE_CHANNEL, 1U);
    adc_routine_channel_config(0U, ADC_CHANNEL_6, ADC_SAMPLETIME_39POINT5);
    adc_external_trigger_config(ADC_ROUTINE_CHANNEL, DISABLE);
    adc_enable();
    delay_1ms(1U);
}

uint16_t bsp_adc_read_raw(void)
{
    adc_software_trigger_enable(ADC_ROUTINE_CHANNEL);
    while(!adc_flag_get(ADC_FLAG_EOC));
    return adc_routine_data_read();
}

uint32_t bsp_adc_read_batt_mv(void)
{
    uint16_t raw;
    uint32_t mv;

    raw = bsp_adc_read_raw();
    mv = (uint32_t)raw * ADC_VREF_MV / ADC_RESOLUTION;
    mv = mv * ADC_BATT_DIVIDER;

    return mv;
}
