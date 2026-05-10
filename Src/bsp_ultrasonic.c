#include "bsp_ultrasonic.h"
#include "i2c_driver.h"

/*
 * TIMER0 CH0(PA8) + CH0_ON(PA7)
 * 48MHz / 40KHz = 1200
 * PSC=0, CAR=1199, CH0CV=600(50%)
 * Dead time: 0.25us -> 48MHz*0.25us=12 -> DTCFG=0x0C
 */

void bsp_ultrasonic_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct oc_initpara;
    timer_break_parameter_struct break_initpara;

    rcu_periph_clock_enable(RCU_TIMER0);

    timer_deinit(TIMER0);
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = 0U;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = 1199U;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0U;
    timer_init(TIMER0, &timer_initpara);

    timer_channel_output_struct_para_init(&oc_initpara);
    oc_initpara.outputstate  = TIMER_CCX_ENABLE;
    oc_initpara.outputnstate = TIMER_CCXN_ENABLE;
    oc_initpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    oc_initpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    oc_initpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    oc_initpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(TIMER0, TIMER_CH_0, &oc_initpara);

    timer_channel_output_mode_config(TIMER0, TIMER_CH_0, TIMER_OC_MODE_PWM0);
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_0, 600U);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_0, TIMER_OC_SHADOW_DISABLE);

    timer_break_struct_para_init(&break_initpara);
    break_initpara.deadtime = 0x0CU;
    break_initpara.runoffstate = TIMER_ROS_STATE_ENABLE;
    break_initpara.ideloffstate = TIMER_IOS_STATE_ENABLE;
    break_initpara.protectmode = TIMER_CCHP_PROT_OFF;
    break_initpara.break0state = TIMER_BREAK0_DISABLE;
    break_initpara.break0polarity = TIMER_BREAK0_POLARITY_HIGH;
    break_initpara.outputautostate = TIMER_OUTAUTO_ENABLE;
    timer_break_config(TIMER0, &break_initpara);

    timer_primary_output_config(TIMER0, ENABLE);
    timer_auto_reload_shadow_enable(TIMER0);
}

void bsp_ultrasonic_enable(void)
{
    timer_enable(TIMER0);
}

void bsp_ultrasonic_disable(void)
{
    timer_disable(TIMER0);
}
