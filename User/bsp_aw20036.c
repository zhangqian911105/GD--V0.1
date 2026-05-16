/*
 * bsp_aw20036.c - AW20036 12xRGB LED驱动器
 *   I2C地址: 0x3A (AD引脚拉低)
 *   PA2 = EN使能脚，高电平有效
 *   12颗RGB LED = 36个PWM通道，支持彗星拖尾灯效
 */
#include "bsp_aw20036.h"
#include "bsp_i2c.h"

/*
 * AW20036 I2C地址: AD引脚拉低 → 7位地址 0x3A
 *   写: 0x74 (0x3A<<1 | W), 读: 0x75 (0x3A<<1 | R)
 */
#define AW20036_ADDR       0x3A

/*
 * AW20036 寄存器地址定义
 */
#define AW_REG_CHIPID      0x00    /* 芯片ID寄存器，默认值0x36 */
#define AW_REG_SWRST       0x02    /* 软件复位寄存器，写0x12复位 */
#define AW_REG_GCCR        0x03    /* 全局电流控制+使能寄存器 */
#define AW_REG_WORK_MODE   0x01    /* 工作模式寄存器: 0=自动, 1=手动 */
#define AW_REG_SIZE        0x80    /* LED数量配置寄存器 */
#define AW_REG_PAGE        0xF0    /* 页切换寄存器: 选择PAGE0~PAGE4 */

/*
 * 页定义: AW20036内部分5个功能页，通过Page寄存器(0xF0)切换
 */
#define AW_PAGE0           0xC0    /* Page0: 全局配置(CHIPID, SWRST, GCCR等) */
#define AW_PAGE1           0xC1    /* Page1: 亮度限制(DIM, 0-3F, 越大越亮) */
#define AW_PAGE2           0xC2    /* Page2: 渐变时间(FADE, 0=不渐变) */
#define AW_PAGE3           0xC3    /* Page3: 模式选择(0=LED模式, 1=PWM模式) */
#define AW_PAGE4           0xC4    /* Page4: PWM占空比数据(0-255) */

/*
 * GCCR (全局电流+控制寄存器, 0x03) 位定义
 *   BIT[7:4] IMAX[3:0] - 最大电流档位:
 *     0x04 = 30mA (每通道最大电流)
 *   BIT[3] EN - 全局使能: 1=使能 0=关闭
 */
#define AW_IMAX_30MA       0x04    /* IMAX = 4 → 30mA max per channel */
#define AW_GCCR_ENABLE     0x08    /* GCCR.EN = 1, 使能LED驱动 */

/* 软件复位值: 写0x12到0x02触发芯片复位 */
#define AW_SWRST_VAL       0x12

/* PA2 = AW20036 EN使能脚 */
#define AW20036_EN_PIN     GPIO_PIN_2
#define AW20036_EN_PORT    GPIOA

/*
 * aw20036_set_page - 切换AW20036内部功能页
 *   参数: page - 页选择值(AW_PAGE0~AW_PAGE4)
 *   返回: 无
 */
static void aw20036_set_page(uint8_t page)
{
    bsp_i2c_write_byte(AW20036_ADDR, AW_REG_PAGE, page);
}

/*
 * aw20036_enable_pin_init - AW20036使能脚初始化
 *   PA2推挽输出高电平，使能AW20036芯片
 */
static void aw20036_enable_pin_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    gpio_mode_set(AW20036_EN_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, AW20036_EN_PIN);
    gpio_output_options_set(AW20036_EN_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_LEVEL_1, AW20036_EN_PIN);
    gpio_bit_set(AW20036_EN_PORT, AW20036_EN_PIN);  /* EN=1 使能 */
}

/*
 * bsp_aw20036_init - AW20036 初始化
 *   参数: 无 / 返回: 无
 *   说明: EN脚使能→软件复位→配置GCCR(30mA+使能)→
 *         SIZE=36通道→WORK_MODE=0自动→全LED设为PWM模式→清空PWM数据
 */
void bsp_aw20036_init(void)
{
    uint8_t i;

    /* 使能PA2使能脚 */
    aw20036_enable_pin_init();

    /*
     * Page0: 全局配置区
     * SWRST (0x02) ← 0x12: 触发芯片软件复位
     */
    aw20036_set_page(AW_PAGE0);
    bsp_i2c_write_byte(AW20036_ADDR, AW_REG_SWRST, AW_SWRST_VAL);

    /* 等待复位完成 (约100个NOP延时) */
    for(i = 0; i < 100; i++) {
        __NOP();
    }

    /*
     * GCCR (0x03): 全局电流控制+使能
     *   BIT[7:4] = AW_IMAX_30MA(4) | BIT[3] = AW_GCCR_ENABLE(1)
     *   → 0x48: IMAX=30mA, EN=1
     */
    bsp_i2c_write_byte(AW20036_ADDR, AW_REG_GCCR, (AW_IMAX_30MA << 4) | AW_GCCR_ENABLE);

    /*
     * SIZE (0x80): LED数量 = 36通道 (0x23 = 35, 0-based)
     *   AW20036最多支持36通道(12颗RGB LED)
     */
    bsp_i2c_write_byte(AW20036_ADDR, AW_REG_SIZE, 0x23);

    /*
     * WORK_MODE (0x01): 工作模式
     *   0x00 = 自动模式(由Page1/2/3/4配置自动运行)
     *   0x01 = 手动模式
     */
    bsp_i2c_write_byte(AW20036_ADDR, AW_REG_WORK_MODE, 0x00);

    /*
     * Page3: LED模式配置
     *   每通道写0x00 = LED模式(非PWM呼吸模式)
     *   0x01 = 自动呼吸模式
     */
    aw20036_set_page(AW_PAGE3);
    for(i = 0; i < AW20036_RGB_NUM; i++) {
        bsp_i2c_write_byte(AW20036_ADDR, i, 0x00);
    }

    /*
     * Page1: 亮度(DIM)配置
     *   0x3F = 最大亮度(0x00=最暗, 0x3F=最亮)
     */
    aw20036_set_page(AW_PAGE1);
    for(i = 0; i < AW20036_RGB_NUM; i++) {
        bsp_i2c_write_byte(AW20036_ADDR, i, 0x3F);
    }

    /*
     * Page2: 渐变速度配置
     *   0x00 = 不渐变(直接切换)，值越大渐变越慢
     */
    aw20036_set_page(AW_PAGE2);
    for(i = 0; i < AW20036_RGB_NUM; i++) {
        bsp_i2c_write_byte(AW20036_ADDR, i, 0x00);
    }

    /*
     * Page4: PWM占空比数据
     *   全部写0 = 所有LED熄灭
     */
    aw20036_set_page(AW_PAGE4);
    for(i = 0; i < AW20036_RGB_NUM; i++) {
        bsp_i2c_write_byte(AW20036_ADDR, i, 0x00);
    }

    /* 切回Page0 */
    aw20036_set_page(AW_PAGE0);
}

/*
 * bsp_aw20036_set_led - 控制单颗LED颜色
 *   参数: led_index(0-11), r(0-255), g(0-255), b(0-255)
 *   返回: 无
 *   说明: 切换到Page4，直接写入RGB三通道PWM值
 *         LED0 = 通道0(R)/1(G)/2(B), LED1 = 通道3/4/5, ...
 */
void bsp_aw20036_set_led(uint8_t led_index, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t base;

    if(led_index >= AW20036_LED_NUM) return;

    /* LED编号映射到PWM通道: LED_N的R=3N, G=3N+1, B=3N+2 */
    base = led_index * 3;

    /*
     * Page4: 通道0-35 PWM占空比数据 (0x00-0xFF)
     *   对应12颗RGB LED的36路独立PWM
     */
    aw20036_set_page(AW_PAGE4);
    bsp_i2c_write_byte(AW20036_ADDR, base + 0, r);   /* R通道 */
    bsp_i2c_write_byte(AW20036_ADDR, base + 1, g);   /* G通道 */
    bsp_i2c_write_byte(AW20036_ADDR, base + 2, b);   /* B通道 */
}

/*
 * bsp_aw20036_clear_all - 关闭所有LED
 *   参数: 无 / 返回: 无
 *   说明: 将所有36通道PWM值设为0
 */
void bsp_aw20036_clear_all(void)
{
    uint8_t i;
    aw20036_set_page(AW_PAGE4);
    for(i = 0; i < AW20036_RGB_NUM; i++) {
        bsp_i2c_write_byte(AW20036_ADDR, i, 0x00);
    }
}

/*
 * bsp_aw20036_comet_effect - 彗星灯效
 *   参数: r,g,b - 彗星颜色(头灯最亮，尾灯最暗)
 *   返回: 无
 *   说明: 12颗LED中亮4颗形成拖尾，头灯100%亮度→尾灯25%亮度，
 *         每次调用彗星位置前进1颗LED，需周期性调用(~100ms)实现动画。
 *         亮度衰减: LED(pos+0)=100%, LED(pos+1)=75%, LED(pos+2)=50%, LED(pos+3)=25%
 */
void bsp_aw20036_comet_effect(uint8_t r, uint8_t g, uint8_t b)
{
    static uint8_t pos = 0;     /* 彗星头部位置(0-11循环) */
    uint8_t i;
    uint8_t idx;

    /* 先熄灭所有LED */
    bsp_aw20036_clear_all();

    /* 亮4颗LED，亮度依次衰减 */
    for(i = 0; i < 4; i++) {
        idx = (pos + i) % AW20036_LED_NUM;     /* 环形排列 */
        /* 亮度系数: (4-i)/4, 头=100%, 尾=25% */
        uint8_t brightness_r = (r * (4 - i)) / 4;
        uint8_t brightness_g = (g * (4 - i)) / 4;
        uint8_t brightness_b = (b * (4 - i)) / 4;
        bsp_aw20036_set_led(idx, brightness_r, brightness_g, brightness_b);
    }

    /* 前进一个位置 */
    pos = (pos + 1) % AW20036_LED_NUM;
}
