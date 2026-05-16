/*
 * bsp_i2c.c - I2C0总线驱动
 *   PA11 = I2C0_SDA (AF4, 开漏上拉)
 *   PA12 = I2C0_SCL (AF4, 开漏上拉)
 *   速率约100KHz标准模式
 *   提供单字节/多字节读写接口
 */
#include "bsp_i2c.h"

/* I2C0 GPIO: PA11=SDA, PA12=SCL, AF4 */
#define I2C0_SCL_PIN    GPIO_PIN_12
#define I2C0_SDA_PIN    GPIO_PIN_11
#define I2C0_GPIO_PORT  GPIOA
#define I2C0_GPIO_AF    GPIO_AF_4        /* PA11/PA12 AF4 = I2C0 */
#define I2C0_PERIPH     I2C0

/* I2C超时阈值: 约65535次轮询等待 */
#define BSP_I2C_TIMEOUT 0xFFFFU

/*
 * i2c_gpio_config - I2C0 GPIO配置
 *   SDA+SCL: AF模式, 开漏输出, 内部上拉
 */
static void i2c_gpio_config(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);

    /*
     * PA11(SDA)+PA12(SCL): 复用功能 + 上拉 + 开漏
     *   I2C总线要求开漏输出+外部上拉电阻(板上4.7K)
     */
    gpio_mode_set(I2C0_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, I2C0_SCL_PIN | I2C0_SDA_PIN);
    gpio_output_options_set(I2C0_GPIO_PORT, GPIO_OTYPE_OD, GPIO_OSPEED_LEVEL_1, I2C0_SCL_PIN | I2C0_SDA_PIN);
    gpio_af_set(I2C0_GPIO_PORT, I2C0_GPIO_AF, I2C0_SCL_PIN | I2C0_SDA_PIN);
}

/*
 * bsp_i2c_init - I2C0初始化
 *   参数: 无 / 返回: 无
 *   说明:
 *     I2C_TIMING (I2C时序配置寄存器):
 *       SCL高电平时间 = 0x4, SCL低电平时间 = 0x2
 *       建立/保持时间 = 0x1
 *       初始化后I2C使能
 */
void bsp_i2c_init(void)
{
    i2c_gpio_config();

    rcu_periph_clock_enable(RCU_I2C0);
    i2c_deinit(I2C0_PERIPH);

    /*
     * I2C_TIMING (I2C时序寄存器):
     *   SCL高电平时间 = 0x4 → T_SCLH = (4+1) × T_I2CCLK
     *   SCL低电平时间 = 0x2 → T_SCLL = (2+1) × T_I2CCLK
     *   建立/保持 = 0x1
     *   I2CCLK = CK_SYS = 48MHz → SCL ≈ 100KHz
     */
    i2c_timing_config(I2C0_PERIPH, 0x1U, 0x4U, 0x2U);

    /*
     * I2C_CTL0 (I2C控制寄存器0):
     *   初始地址=0x00, 方向=发送(MASTER_TRANSMIT)
     */
    i2c_master_addressing(I2C0_PERIPH, 0x00U, I2C_MASTER_TRANSMIT);

    /*
     * I2C_CTL0 BIT[0] I2CEN - I2C使能
     */
    i2c_enable(I2C0_PERIPH);
}

/*
 * bsp_i2c_write_byte - I2C写入单字节(设备地址→寄存器地址→数据)
 *   参数: dev_addr(7位设备地址), reg_addr(寄存器地址), data(数据)
 *   返回: 0
 *   协议: START→DEV_ADDR(W)→REG_ADDR→DATA→STOP
 */
uint8_t bsp_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    uint32_t timeout = 0;

    /*
     * I2C_STAT (状态寄存器) BIT[0] TBE:
     *   写1清除发送缓冲空标志，准备发送
     */
    I2C_STAT(I2C0_PERIPH) |= I2C_STAT_TBE;

    /*
     * 配置: 设备地址(左移1位补W位) + 发送模式 + 传输2字节(reg+data)
     *   + 自动结束(传输完成后自动发STOP)
     */
    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0_PERIPH, 2);
    i2c_automatic_end_enable(I2C0_PERIPH);

    /*
     * 等待I2C总线空闲(I2CBSY=0)，发送START
     */
    while(i2c_flag_get(I2C0_PERIPH, I2C_FLAG_I2CBSY) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_start_on_bus(I2C0_PERIPH);

    /* 等待TBE(发送缓冲空)，发送寄存器地址 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TBE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_data_transmit(I2C0_PERIPH, reg_addr);

    /* 等待TI(发送中断)，发送数据 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TI) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_data_transmit(I2C0_PERIPH, data);

    /* 等待STPDET(STOP检测)，清除标志 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_STPDET) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_flag_clear(I2C0_PERIPH, I2C_FLAG_STPDET);

    return 0;
}

/*
 * bsp_i2c_read_byte - I2C读取单字节
 *   参数: dev_addr(7位设备地址), reg_addr(寄存器地址)
 *   返回: 读取到的数据字节
 *   协议: START→DEV_ADDR(W)→REG_ADDR→RESTART→DEV_ADDR(R)→DATA→STOP
 */
uint8_t bsp_i2c_read_byte(uint8_t dev_addr, uint8_t reg_addr)
{
    uint8_t data = 0;
    uint32_t timeout = 0;

    /* 清除TBE标志 */
    I2C_STAT(I2C0_PERIPH) |= I2C_STAT_TBE;

    /* 第一阶段: 主机发送寄存器地址(不含STOP) */
    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0_PERIPH, 1);       /* 只发1字节(reg_addr) */
    i2c_automatic_end_disable(I2C0_PERIPH);                 /* 不自动结束 */

    while(i2c_flag_get(I2C0_PERIPH, I2C_FLAG_I2CBSY) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_start_on_bus(I2C0_PERIPH);

    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TBE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_data_transmit(I2C0_PERIPH, reg_addr);

    /* 等待TC(发送完成) */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TC) && (timeout < BSP_I2C_TIMEOUT)) timeout++;

    /* 第二阶段: 主机接收数据 */
    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(I2C0_PERIPH, 1);
    i2c_automatic_end_enable(I2C0_PERIPH);                  /* 接收后自动STOP */
    i2c_start_on_bus(I2C0_PERIPH);

    /* 等待RBNE(接收缓冲非空)，读取数据 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_RBNE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    data = i2c_data_receive(I2C0_PERIPH);

    /* 等待STOP完成 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_STPDET) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_flag_clear(I2C0_PERIPH, I2C_FLAG_STPDET);

    return data;
}

/*
 * bsp_i2c_write_bytes - I2C连续写入多个字节
 *   参数: dev_addr, reg_addr, data(数据指针), len(长度)
 *   返回: 0
 *   协议: START→DEV_ADDR(W)→REG_ADDR→DATA[0]→...→DATA[N-1]→STOP
 */
uint8_t bsp_i2c_write_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len)
{
    uint16_t i;
    uint32_t timeout = 0;

    I2C_STAT(I2C0_PERIPH) |= I2C_STAT_TBE;

    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0_PERIPH, (uint8_t)(len + 1));  /* reg + N data */
    i2c_automatic_end_enable(I2C0_PERIPH);

    while(i2c_flag_get(I2C0_PERIPH, I2C_FLAG_I2CBSY) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_start_on_bus(I2C0_PERIPH);

    /* 发送寄存器地址 */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TBE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_data_transmit(I2C0_PERIPH, reg_addr);

    /* 连续发送数据 */
    for(i = 0; i < len; i++) {
        timeout = 0;
        while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TI) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
        i2c_data_transmit(I2C0_PERIPH, data[i]);
    }

    /* 等待STOP */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_STPDET) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_flag_clear(I2C0_PERIPH, I2C_FLAG_STPDET);

    return 0;
}

/*
 * bsp_i2c_read_bytes - I2C连续读取多个字节
 *   参数: dev_addr, reg_addr, buf(接收缓冲区), len(长度)
 *   返回: 0
 *   协议: START→DEV_ADDR(W)→REG_ADDR→RESTART→DEV_ADDR(R)→DATA[0]→...→DATA[N-1]→STOP
 */
uint8_t bsp_i2c_read_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint32_t timeout = 0;

    I2C_STAT(I2C0_PERIPH) |= I2C_STAT_TBE;

    /* 第一阶段: 发送寄存器地址 */
    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0_PERIPH, 1);
    i2c_automatic_end_disable(I2C0_PERIPH);

    while(i2c_flag_get(I2C0_PERIPH, I2C_FLAG_I2CBSY) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_start_on_bus(I2C0_PERIPH);

    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TBE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_data_transmit(I2C0_PERIPH, reg_addr);

    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_TC) && (timeout < BSP_I2C_TIMEOUT)) timeout++;

    /* 第二阶段: 主机接收N字节 */
    i2c_master_addressing(I2C0_PERIPH, (uint32_t)(dev_addr << 1), I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(I2C0_PERIPH, (uint8_t)len);
    i2c_automatic_end_enable(I2C0_PERIPH);
    i2c_start_on_bus(I2C0_PERIPH);

    /* 连续读取数据 */
    for(i = 0; i < len; i++) {
        timeout = 0;
        while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_RBNE) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
        buf[i] = i2c_data_receive(I2C0_PERIPH);
    }

    /* 等待STOP */
    timeout = 0;
    while(!i2c_flag_get(I2C0_PERIPH, I2C_FLAG_STPDET) && (timeout < BSP_I2C_TIMEOUT)) timeout++;
    i2c_flag_clear(I2C0_PERIPH, I2C_FLAG_STPDET);

    return 0;
}
