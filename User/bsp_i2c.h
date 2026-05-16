#ifndef BSP_I2C_H
#define BSP_I2C_H

#include "gd32c2x1.h"

/*
 * bsp_i2c_init - I2C0总线初始化
 *   参数: 无 / 返回: 无
 *   说明: 配置PA11(SDA)+PA12(SCL)为开漏上拉AF4，I2C0速率约100KHz，
 *         (SCL高电平时间0x4, SCL低电平时间0x2, 建/保时间0x1)
 */
void bsp_i2c_init(void);

/*
 * bsp_i2c_write_byte - I2C写单个字节
 *   参数: dev_addr - 7位设备地址, reg_addr - 寄存器地址, data - 写入数据
 *   返回: 0
 *   说明: 主机发送模式: START→设备地址(写)→寄存器地址→数据→STOP
 */
uint8_t bsp_i2c_write_byte(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);

/*
 * bsp_i2c_read_byte - I2C读单个字节
 *   参数: dev_addr - 7位设备地址, reg_addr - 寄存器地址
 *   返回: 读取到的数据字节
 *   说明: 先主机发送寄存器地址(无STOP)，再主机接收读取数据
 */
uint8_t bsp_i2c_read_byte(uint8_t dev_addr, uint8_t reg_addr);

/*
 * bsp_i2c_write_bytes - I2C连续写多个字节
 *   参数: dev_addr - 7位设备地址, reg_addr - 起始寄存器地址,
 *         data - 写入数据指针, len - 数据长度
 *   返回: 0
 */
uint8_t bsp_i2c_write_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

/*
 * bsp_i2c_read_bytes - I2C连续读多个字节
 *   参数: dev_addr - 7位设备地址, reg_addr - 起始寄存器地址,
 *         buf - 接收缓冲区指针, len - 读取长度
 *   返回: 0
 */
uint8_t bsp_i2c_read_bytes(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint16_t len);

#endif /* BSP_I2C_H */
