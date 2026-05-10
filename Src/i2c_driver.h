#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include "gd32c2x1.h"

#define BSP_I2C_TIMING_PSC     0U
#define BSP_I2C_SCL_DELY       0U
#define BSP_I2C_SDA_DELY       0U
#define I2C_SCLH               0x13U
#define I2C_SCLL               0x1FU

void i2c_driver_init(void);
void i2c_driver_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t data);
void i2c_driver_write_buf(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len);
uint8_t i2c_driver_read(uint8_t dev_addr, uint8_t reg_addr);
void i2c_driver_read_buf(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len);

#endif
