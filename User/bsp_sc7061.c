/*
 * bsp_sc7061.c - SC7061ACFFR 充电管理芯片驱动
 *   I2C地址: 0x07
 *   PB6 = 外部中断唤醒脚(下降沿触发)
 */
#include "bsp_sc7061.h"
#include "bsp_i2c.h"

/*
 * SC7061 I2C地址: 7位地址 0x07
 *   写: 0x0E, 读: 0x0F
 */
#define SC7061_ADDR        0x07

/*
 * SC7061 寄存器地址定义
 */
#define SC7061_REG_STAT1   0x30    /* 充电状态寄存器1: BIT[7:6]为充电状态 */
#define SC7061_REG_STAT2   0x31    /* 充电状态寄存器2 */
#define SC7061_REG_INT0    0x40    /* 中断使能寄存器0 */

/*
 * STAT1 (0x30) 位定义:
 *   BIT[7:6] - 充电状态:
 *     00(0) = 未充电 NOT_CHARGING
 *     01(1) = 预充电 PRE_CHARGE
 *     10(2) = 恒流充电 CC_CHARGE
 *     11(3) = 充电完成 DONE
 */
#define SC7061_CHG_STAT_SHIFT  6
#define SC7061_CHG_STAT_MASK   0xC0

/* PB6 = EXTI6 用于USB插入充电唤醒 */
#define SC7061_INT_PIN     GPIO_PIN_6
#define SC7061_INT_PORT    GPIOB
#define SC7061_EXTI_LINE   EXTI_6

/*
 * SC7061充电唤醒标志位
 *   由EXTI5_9_IRQHandler→sc7061_exti_callback置1
 *   主循环检测后清零
 */
volatile uint8_t g_sc7061_wakeup_flag = 0;

/*
 * bsp_sc7061_init - SC7061初始化
 *   参数: 无 / 返回: 无
 *   说明: 读取STAT1寄存器确认通信正常，关闭INT0所有中断使能
 */
void bsp_sc7061_init(void)
{
    uint8_t val;

    /*
     * STAT1 (0x30): 读取充电状态
     *   用于验证I2C通信是否正常
     */
    val = bsp_i2c_read_byte(SC7061_ADDR, SC7061_REG_STAT1);

    /*
     * INT0 (0x40): 中断使能寄存器
     *   BIT[7:0] 全部写0 = 关闭所有中断(充电状态变化、充电完成等)
     *   充电状态由主循环轮询检测，不使用中断方式
     */
    bsp_i2c_write_byte(SC7061_ADDR, SC7061_REG_INT0, 0x00);
}

/*
 * bsp_sc7061_exti_init - SC7061充电唤醒EXTI初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PB6为下拉输入，EXTI6下降沿中断，
 *         USB插入→SC7061 STAT引脚拉低→PB6下降沿→唤醒MCU
 */
void bsp_sc7061_exti_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_SYSCFG);

    /*
     * GPIO: PB6输入+上拉 (初始高，USB插入时SC7061拉低)
     */
    gpio_mode_set(SC7061_INT_PORT, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, SC7061_INT_PIN);

    /*
     * SYSCFG_EXTISS: 配置EXTI6信号源 = PB6
     */
    syscfg_exti_line_config(EXTI_SOURCE_GPIOB, EXTI_SOURCE_PIN6);

    /*
     * EXTI_RTEN / EXTI_FTEN:
     *   EXTI6配置为下降沿触发(FALLING)
     *   PB6从高→低时触发中断(USB插入充电)
     */
    exti_init(SC7061_EXTI_LINE, EXTI_INTERRUPT, EXTI_TRIG_FALLING);

    /*
     * EXTI_INTEN: 使能EXTI6中断
     */
    exti_interrupt_enable(SC7061_EXTI_LINE);

    /*
     * NVIC: EXTI5_9共用中断向量，优先级2
     */
    nvic_irq_enable(EXTI5_9_IRQn, 2U);
}

/*
 * bsp_sc7061_get_charge_status - 读取充电状态
 *   参数: 无
 *   返回: sc7061_chg_status_t 充电状态枚举值
 *   说明:
 *     读取STAT1 (0x30) BIT[7:6]解析充电状态:
 *     00→NOT_CHARGING, 01→PRE_CHARGE, 10→CC_CHARGE, 11→DONE
 */
sc7061_chg_status_t bsp_sc7061_get_charge_status(void)
{
    uint8_t stat1;
    sc7061_chg_status_t status;

    /* 读取STAT1寄存器 */
    stat1 = bsp_i2c_read_byte(SC7061_ADDR, SC7061_REG_STAT1);

    /* 提取BIT[7:6]并右移6位得到2位状态码 */
    status = (sc7061_chg_status_t)((stat1 & SC7061_CHG_STAT_MASK) >> SC7061_CHG_STAT_SHIFT);

    return status;
}

/*
 * bsp_sc7061_is_charge_full - 判断充电是否完成
 *   参数: 无
 *   返回: 1=充电完成, 0=未完成
 */
uint8_t bsp_sc7061_is_charge_full(void)
{
    return (bsp_sc7061_get_charge_status() == SC7061_CHG_DONE) ? 1 : 0;
}

/*
 * sc7061_exti_callback - SC7061 EXTI中断回调
 *   参数: 无 / 返回: 无
 *   说明: 由EXTI5_9_IRQHandler调用，设置充电唤醒标志位
 */
void sc7061_exti_callback(void)
{
    g_sc7061_wakeup_flag = 1;
}
