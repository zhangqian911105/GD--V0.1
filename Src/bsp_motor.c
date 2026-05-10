#include "bsp_motor.h"

/*
 * TIMER13 CH0(PA4)
 * 48MHz / 20KHz = 2400
 * PSC=0, CAR=2399, CH0CV=1200(50%)
 */

void bsp_motor_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct oc_initpara;

    rcu_periph_clock_enable(RCU_TIMER13);

    timer_deinit(TIMER13);
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = 0U;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = MOTOR_PWM_PERIOD;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0U;
    timer_init(TIMER13, &timer_initpara);

    timer_channel_output_struct_para_init(&oc_initpara);
    oc_initpara.outputstate  = TIMER_CCX_ENABLE;
    oc_initpara.outputnstate = TIMER_CCXN_DISABLE;
    oc_initpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    oc_initpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER13, TIMER_CH_0, &oc_initpara);

    timer_channel_output_mode_config(TIMER13, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_pulse_value_config(TIMER13, TIMER_CH_0, MOTOR_PWM_PERIOD / 2U);
    timer_channel_output_shadow_config(TIMER13, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    timer_auto_reload_shadow_enable(TIMER13);
}

void bsp_motor_enable(void)
{
    timer_enable(TIMER13);
}

void bsp_motor_disable(void)
{
    timer_disable(TIMER13);
}

void bsp_motor_set_duty(uint16_t duty)
{
    if(duty > MOTOR_PWM_PERIOD) {
        duty = MOTOR_PWM_PERIOD;
    }
    timer_channel_output_pulse_value_config(TIMER13, TIMER_CH_0, duty);
}
