/*
 * bsp_ultrasonic.c - 超声互补PWM驱动
 *   PA8 = TIMER0_CH0 (主PWM输出)
 *   PA7 = TIMER0_CH0N (互补PWM输出)
 *   频率40KHz, 占空比50%, 死区时间0.25μs
 */
#include "bsp_ultrasonic.h"

/* 40KHz互补PWM: PA8=TIMER0_CH0, PA7=TIMER0_CH0N */
#define ULTRA_TIMER         TIMER0          /* 高级定时器0 */
#define ULTRA_FREQ          40000U          /* PWM频率 40KHz */
#define ULTRA_CH            TIMER_CH_0      /* 通道0 */
#define ULTRA_MAIN_PIN      GPIO_PIN_8      /* PA8 = CH0 主输出 */
#define ULTRA_COMP_PIN      GPIO_PIN_7      /* PA7 = CH0N 互补输出 */
#define ULTRA_GPIO_PORT     GPIOA
#define ULTRA_MAIN_AF       GPIO_AF_2       /* PA8 AF2 = TIMER0_CH0 */
#define ULTRA_COMP_AF       GPIO_AF_2       /* PA7 AF2 = TIMER0_CH0N */

/*
 * bsp_ultrasonic_init - 超声互补PWM初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA8(TIMER0_CH0)+PA7(TIMER0_CH0N)为互补PWM输出，
 *         频率40KHz，占空比50%，死区时间0.25μs，BREAK功能关闭。
 */
void bsp_ultrasonic_init(void)
{
    timer_oc_parameter_struct timer_ocinit;
    timer_parameter_struct timer_initpara;
    timer_break_parameter_struct timer_bkc;

    /* GPIO: PA8→AF2(TIMER0_CH0), PA7→AF2(TIMER0_CH0N), 推挽输出 */
    rcu_periph_clock_enable(RCU_GPIOA);
    gpio_mode_set(ULTRA_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, ULTRA_MAIN_PIN | ULTRA_COMP_PIN);
    gpio_output_options_set(ULTRA_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_LEVEL_1, ULTRA_MAIN_PIN | ULTRA_COMP_PIN);
    gpio_af_set(ULTRA_GPIO_PORT, ULTRA_MAIN_AF, ULTRA_MAIN_PIN);
    gpio_af_set(ULTRA_GPIO_PORT, ULTRA_COMP_AF, ULTRA_COMP_PIN);

    /* 使能TIMER0时钟 */
    rcu_periph_clock_enable(RCU_TIMER0);

    timer_deinit(ULTRA_TIMER);

    /*
     * TIMER0_CTL0 (定时器控制寄存器0):
     *   prescaler = 0          → PSC = 0, TIMER_CLK = CK_SYS/(0+1) = 48MHz
     *   alignedmode = EDGE     → BIT[5:4] CAM = 00, 边沿对齐
     *   counterdirection = UP  → BIT[6] DIR = 0, 向上计数
     *   clockdivision = DIV1   → BIT[9:8] CKDIV = 00
     *   period = (48MHz/40KHz)-1 = 1200-1 = 1199
     *     PWM频率 = 48MHz / ((PSC+1) × (ARR+1)) = 48MHz / 1200 = 40KHz
     */
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler         = 0;
    timer_initpara.alignedmode       = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection  = TIMER_COUNTER_UP;
    timer_initpara.period            = (SystemCoreClock / ULTRA_FREQ) - 1;
    timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(ULTRA_TIMER, &timer_initpara);

    /*
     * TIMER0_CHCTL0 (通道控制寄存器0):
     *   outputstate  = CCX_ENABLE        → BIT[0] CH0E = 1, 主输出使能
     *   outputnstate = CCXN_ENABLE       → BIT[2] CH0NE = 1, 互补输出使能
     *   ocpolarity   = OC_POLARITY_HIGH  → BIT[1] CH0P = 0, 主输出高有效
     *   ocnpolarity  = OCN_POLARITY_HIGH → BIT[3] CH0NP = 0, 互补高有效
     *   ocidlestate  = OC_IDLE_STATE_LOW → BIT[9] CH0ISO = 0, 空闲主输出低
     *   ocnidlestate = OCN_IDLE_STATE_LOW→ BIT[11] CH0NISO = 0, 空闲互补低
     *   CH0COMCTL = PWM0 (配置于下方输出模式配置)
     */
    timer_channel_output_struct_para_init(&timer_ocinit);
    timer_ocinit.outputstate  = TIMER_CCX_ENABLE;
    timer_ocinit.outputnstate = TIMER_CCXN_ENABLE;
    timer_ocinit.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    timer_ocinit.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    timer_ocinit.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
    timer_ocinit.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    timer_channel_output_config(ULTRA_TIMER, ULTRA_CH, &timer_ocinit);

    /*
     * TIMER0_CH0CV (通道0捕获/比较寄存器):
     *   占空比50%: CH0CV = ARR / 2 = 600
     *   PWM0模式: CNT < 600时输出高, CNT >= 600时输出低
     */
    timer_channel_output_pulse_value_config(ULTRA_TIMER, ULTRA_CH, ((SystemCoreClock / ULTRA_FREQ) - 1) / 2);

    /*
     * TIMER0_CHCTL0 BIT[6:4] CH0COMCTL:
     *   PWM0模式(011): CNT<CCR输出有效, CNT>=CCR输出无效
     */
    timer_channel_output_mode_config(ULTRA_TIMER, ULTRA_CH, TIMER_OC_MODE_PWM0);

    /*
     * TIMER0_CCHP (定时器互补通道保护寄存器):
     *   BIT[7:0] DTCFG[7:0] - 死区时间 = 12 × T_DTS
     *     T_DTS = 1/48MHz ≈ 20.83ns (CKDIV_DIV1)
     *     死区时间 = 12 × 20.83ns ≈ 0.25μs
     *   BIT[9] BRK0EN = 0, break0state = 0   → BREAK0关闭
     *   BIT[8] POEN  = 0 → outputautostate = TIMER_OUTAUTO_DISABLE (软件控制)
     *   BIT[10] ROS = 0 → runoffstate = TIMER_ROS_STATE_DISABLE (运行模式不关断)
     *   BIT[11] IOS = 0 → ideloffstate = TIMER_IOS_STATE_DISABLE (空闲模式不关断)
     *   BIT[15:14] PROT[1:0] = 00 → protectmode = TIMER_CCHP_PROT_OFF
     */
    timer_break_struct_para_init(&timer_bkc);
    timer_bkc.deadtime = 12;          /* DT = 12/48MHz = 0.25μs */
    timer_bkc.break0state = 0;        /* BREAK0关闭 */
    timer_bkc.break0polarity = 0;     /* BREAK0极性低 */
    timer_bkc.break0filter = 0;       /* BREAK0滤波关闭 */
    timer_bkc.break1state = 0;        /* BREAK1关闭 */
    timer_bkc.break1polarity = 0;     /* BREAK1极性低 */
    timer_bkc.break1filter = 0;       /* BREAK1滤波关闭 */
    timer_bkc.outputautostate = TIMER_OUTAUTO_DISABLE;
    timer_bkc.protectmode = TIMER_CCHP_PROT_OFF;
    timer_bkc.runoffstate = TIMER_ROS_STATE_DISABLE;
    timer_bkc.ideloffstate = TIMER_IOS_STATE_DISABLE;
    timer_break_config(ULTRA_TIMER, &timer_bkc);

    /*
     * TIMER0_CCHP BIT[8] POEN - 主输出使能
     *   必须置1才能使能CHxO/CHxNO输出
     */
    timer_primary_output_config(ULTRA_TIMER, ENABLE);

    /*
     * TIMER0_CHCTL0 BIT[3] CH0COMSEN - 通道影子寄存器禁用(立即更新)
     */
    timer_channel_output_shadow_config(ULTRA_TIMER, ULTRA_CH, TIMER_OC_SHADOW_DISABLE);

    /*
     * TIMER0_CTL0 BIT[7] ARSE - 自动重载影子使能
     */
    timer_auto_reload_shadow_enable(ULTRA_TIMER);
}

/*
 * bsp_ultrasonic_on - 开启超声
 *   参数: 无 / 返回: 无
 *   说明: 使能TIMER0计数器，PWM+互补PWM立即输出
 */
void bsp_ultrasonic_on(void)
{
    /* TIMER0_CTL0 BIT[0] CEN = 1 */
    timer_enable(ULTRA_TIMER);
}

/*
 * bsp_ultrasonic_off - 关闭超声
 *   参数: 无 / 返回: 无
 *   说明: 关闭TIMER0计数器，PWM输出停止
 */
void bsp_ultrasonic_off(void)
{
    /* TIMER0_CTL0 BIT[0] CEN = 0 */
    timer_disable(ULTRA_TIMER);
}
