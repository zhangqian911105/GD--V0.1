/*
 * bsp_adc.c - 电池电压ADC采集驱动
 *   PA6 = ADC通道6, 电池满电4.2V经电阻分压1/2后进入ADC
 *   VREF=3.3V, 12位分辨率(4096级), 最终电压=采样值×VREF/4096×2
 */
#include "bsp_adc.h"

/* ADC配置宏 */
#define ADC_BATT_CHANNEL    ADC_CHANNEL_6    /* PA6 = ADC规则组通道6 */
#define ADC_BATT_PIN        GPIO_PIN_6       /* PA6引脚 */
#define ADC_BATT_PORT       GPIOA            /* PA端口 */
#define ADC_VREF_MV         3300U            /* ADC参考电压 3.3V = 3300mV */
#define ADC_RESOLUTION      4096U            /* 12位分辨率 = 2^12 = 4096 */
#define ADC_BATT_RATIO      2U               /* 电池分压比: 分压1/2, 实际=×2 */

/*
 * bsp_adc_init - ADC硬件初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA6模拟输入，ADC单通道规则组，12位分辨率，右对齐，
 *         采样时钟=CK_SYS/1，采样时间19.5个ADC时钟周期，禁用扫描模式。
 */
void bsp_adc_init(void)
{
    /* 使能GPIOA时钟 */
    rcu_periph_clock_enable(RCU_GPIOA);
    /* 配置PA6为模拟输入模式，无上下拉 */
    gpio_mode_set(ADC_BATT_PORT, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, ADC_BATT_PIN);

    /* 使能ADC外设时钟 */
    rcu_periph_clock_enable(RCU_ADC);

    /*
     * RCU_ADCCFG (ADC时钟配置寄存器):
     *   时钟源 = CK_SYS (IRC48M = 48MHz)
     *   分频 = DIV1 (ADC_CLK = CK_SYS / 1 = 48MHz)
     */
    rcu_adc_clock_config(RCU_ADCSRC_CKSYS, RCU_ADCCK_DIV1);

    /* ADC复位至默认状态 */
    adc_deinit();

    /*
     * ADC_CTL1 (ADC控制寄存器1):
     *   BIT[11] DAL - 数据对齐，配置为ADC_DATAALIGN_RIGHT(右对齐)
     *   12位数据右对齐: ADC_DR[11:0]有效, ADC_DR[15:12]=0
     */
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);

    /*
     * ADC_RSQ0 (规则组序列寄存器0):
     *   BIT[23:20] RL[3:0] - 规则通道长度，配置为1 (只有一个通道)
     */
    adc_channel_length_config(ADC_ROUTINE_CHANNEL, 1);

    /*
     * ADC_RSQ0 (规则组序列寄存器0):
     *   规则组第0个通道配置:
     *   BIT[4:0] RSQ0[4:0] - 通道号6 = ADC_CHANNEL_6 (PA6)
     * ADC_SAMPT0 (采样时间寄存器0):
     *   SPI[6]采样时间 = ADC_SAMPLETIME_19POINT5 (19.5个ADC时钟周期)
     *   采样时间 = (19.5 + 12.5) / 48MHz ≈ 0.67μs
     */
    adc_routine_channel_config(0, ADC_BATT_CHANNEL, ADC_SAMPLETIME_19POINT5);

    /*
     * ADC_CTL0 (ADC控制寄存器0):
     *   BIT[4] DRC[1:0] - 分辨率，配置为ADC_RESOLUTION_12B (12位)
     */
    adc_resolution_config(ADC_RESOLUTION_12B);

    /*
     * ADC_CTL0 (ADC控制寄存器0):
     *   BIT[8] SM - 扫描模式，DISABLE (单通道不需要扫描)
     */
    adc_special_function_config(ADC_SCAN_MODE, DISABLE);

    /*
     * ADC_CTL0 (ADC控制寄存器0):
     *   BIT[23] ICA - 注入通道自动插入，DISABLE (不使用注入组)
     */
    adc_special_function_config(ADC_INSERTED_CHANNEL_AUTO, DISABLE);

    /*
     * ADC_CTL0 (ADC控制寄存器0):
     *   BIT[0] ADCON - ADC使能，上电并开始校准
     */
    adc_enable();
}

/*
 * bsp_adc_get_battery_voltage_mv - 获取电池电压(mV)
 *   参数: 无
 *   返回: uint16_t 电池电压值，单位mV
 *   说明: 软件触发ADC单次转换，轮询等待EOC标志，
 *         voltage = ADC值 × VREF(3300mV) / 4096 × 2(分压比)
 */
uint16_t bsp_adc_get_battery_voltage_mv(void)
{
    uint16_t adc_value;
    uint32_t voltage_mv;

    /*
     * ADC_CTL0 BIT[21] SWRCST - 软件触发规则组转换
     */
    adc_software_trigger_enable(ADC_ROUTINE_CHANNEL);

    /*
     * ADC_STAT BIT[2] EOC - 规则组转换结束标志
     *   等待硬件置1后读取结果
     */
    while(!adc_flag_get(ADC_FLAG_EOC));

    /* 清除EOC标志(写1清零) */
    adc_flag_clear(ADC_FLAG_EOC);

    /*
     * ADC_RDATA (规则组数据寄存器):
     *   BIT[15:0] - 12位ADC转换结果(右对齐时[11:0]有效)
     */
    adc_value = adc_routine_data_read();

    /*
     * 电压计算: mV = ADC值 × 3300 / 4096 × 2
     *   先乘后除以避免整数截断误差
     */
    voltage_mv = (uint32_t)adc_value * ADC_VREF_MV / ADC_RESOLUTION * ADC_BATT_RATIO;

    return (uint16_t)voltage_mv;
}
