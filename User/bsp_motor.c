/*
 * bsp_motor.c - 电机PWM驱动
 *   PA4 = TIMER13_CH0, 20KHz PWM, 边沿对齐向上计数, PWM0模式
 */
#include "bsp_motor.h"

/* PA4 = TIMER13_CH0, 20KHz PWM输出 */
#define MOTOR_TIMER        TIMER13          /* 通用定时器13 */
#define MOTOR_FREQ         20000U           /* PWM频率 20KHz */
#define MOTOR_CH           TIMER_CH_0       /* 通道0 */
#define MOTOR_PIN          GPIO_PIN_4       /* PA4 */
#define MOTOR_GPIO_PORT    GPIOA
#define MOTOR_AF           GPIO_AF_1        /* PA4 AF1 = TIMER13_CH0 */

static uint16_t motor_period = 0;           /* PWM周期值(ARR) */

/*
 * bsp_motor_init - 电机PWM初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA4为TIMER13_CH0 AF推挽输出，20KHz PWM，初始占空比50%，
 *         边沿对齐向上计数模式，PWM0模式(CNT<CCR时输出有效电平)。
 */
void bsp_motor_init(void)
{
    timer_oc_parameter_struct timer_ocinit;
    timer_parameter_struct timer_initpara;

    /* GPIO: PA4 → AF1 (TIMER13_CH0), 推挽输出 */
    rcu_periph_clock_enable(RCU_GPIOA);
    gpio_mode_set(MOTOR_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, MOTOR_PIN);
    gpio_output_options_set(MOTOR_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_LEVEL_1, MOTOR_PIN);
    gpio_af_set(MOTOR_GPIO_PORT, MOTOR_AF, MOTOR_PIN);

    /* 使能TIMER13时钟 */
    rcu_periph_clock_enable(RCU_TIMER13);

    timer_deinit(MOTOR_TIMER);

    /*
     * TIMER13_CTL0 (定时器控制寄存器0):
     *   prescaler = 0          → PSC = 0, TIMER_CLK = CK_SYS/(0+1) = 48MHz
     *   alignedmode = EDGE     → BIT[5:4] CAM = 00, 边沿对齐模式
     *   counterdirection = UP  → BIT[6] DIR = 0, 向上计数
     *   clockdivision = DIV1   → BIT[9:8] CKDIV = 00, 死区/滤波时钟不分频
     *   period = ARR-1 → 48MHz/20KHz-1 = 2400-1 = 2399
     *     PWM频率 = CK_SYS / ((PSC+1) × (ARR+1)) = 48MHz / (1 × 2400) = 20KHz
     */
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    motor_period                     = (SystemCoreClock / MOTOR_FREQ) - 1;
    timer_initpara.period            = motor_period;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(MOTOR_TIMER, &timer_initpara);

    /*
     * TIMER13_CHCTL0 (通道控制寄存器0):
     *   outputstate = CCX_ENABLE       → BIT[0] CH0E = 1, 使能通道0输出
     *   ocpolarity  = OC_POLARITY_HIGH → BIT[1] CH0P = 0, 输出极性高有效
     */
    timer_channel_output_struct_para_init(&timer_ocinit);
    timer_ocinit.outputstate = TIMER_CCX_ENABLE;
    timer_ocinit.ocpolarity  = TIMER_OC_POLARITY_HIGH;
    timer_channel_output_config(MOTOR_TIMER, MOTOR_CH, &timer_ocinit);

    /*
     * TIMER13_CH0CV (通道0捕获/比较寄存器):
     *   初始占空比 = 50% × ARR = period/2
     */
    timer_channel_output_pulse_value_config(MOTOR_TIMER, MOTOR_CH, motor_period / 2);

    /*
     * TIMER13_CHCTL0 (通道控制寄存器0):
     *   BIT[6:4] CH0COMCTL = PWM0模式 (011)
     *   PWM0: CNT < CCR时输出有效电平, CNT >= CCR时输出无效电平
     */
    timer_channel_output_mode_config(MOTOR_TIMER, MOTOR_CH, TIMER_OC_MODE_PWM0);

    /*
     * TIMER13_CHCTL0 BIT[3] CH0COMSEN - 通道输出影子寄存器，DISABLE
     *   (立即更新模式，写CCR立即生效)
     */
    timer_channel_output_shadow_config(MOTOR_TIMER, MOTOR_CH, TIMER_OC_SHADOW_DISABLE);

    /*
     * TIMER13_CTL0 BIT[7] ARSE - 自动重载影子使能
     *   使能后ARR更新在更新事件时同步
     */
    timer_auto_reload_shadow_enable(MOTOR_TIMER);
}

/*
 * bsp_motor_on - 开启电机
 *   参数: 无 / 返回: 无
 *   说明: 使能TIMER13计数器(CEN=1)，PWM立即开始输出
 */
void bsp_motor_on(void)
{
    /*
     * TIMER13_CTL0 BIT[0] CEN - 计数器使能
     */
    timer_enable(MOTOR_TIMER);
}

/*
 * bsp_motor_off - 关闭电机
 *   参数: 无 / 返回: 无
 *   说明: 先将占空比清零(输出恒低)，再停止TIMER13计数器
 */
void bsp_motor_off(void)
{
    /* 占空比清0 → CH0CV = 0, 输出恒低电平 */
    timer_channel_output_pulse_value_config(MOTOR_TIMER, MOTOR_CH, 0);
    /* TIMER13_CTL0 BIT[0] CEN = 0 */
    timer_disable(MOTOR_TIMER);
}

/*
 * bsp_motor_set_duty - 设置电机PWM占空比
 *   参数: duty_percent - 占空比百分比(0-100)
 *   返回: 无
 *   说明: 更新TIMER13_CH0CV寄存器改变占空比，超出100自动限幅至100
 */
void bsp_motor_set_duty(uint8_t duty_percent)
{
    uint16_t pulse;
    if(duty_percent > 100) duty_percent = 100;
    /* CH0CV = period × duty / 100 */
    pulse = (uint16_t)((uint32_t)motor_period * duty_percent / 100);
    timer_channel_output_pulse_value_config(MOTOR_TIMER, MOTOR_CH, pulse);
}
