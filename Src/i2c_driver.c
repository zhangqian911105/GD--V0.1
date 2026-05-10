#include "i2c_driver.h"

void i2c_driver_init(void)
{
    i2c_timing_config(I2C0, BSP_I2C_TIMING_PSC, BSP_I2C_SCL_DELY, BSP_I2C_SDA_DELY);
    i2c_master_clock_config(I2C0, I2C_SCLH, I2C_SCLL);
    i2c_enable(I2C0);
}

void i2c_driver_write(uint8_t dev_addr, uint8_t reg_addr, uint8_t data)
{
    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0, 2);
    i2c_start_on_bus(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
    i2c_data_transmit(I2C0, reg_addr);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
    i2c_data_transmit(I2C0, data);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);
}

void i2c_driver_write_buf(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0, len + 1);
    i2c_start_on_bus(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
    i2c_data_transmit(I2C0, reg_addr);

    for(i = 0; i < len; i++) {
        while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
        i2c_data_transmit(I2C0, buf[i]);
    }

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);
}

uint8_t i2c_driver_read(uint8_t dev_addr, uint8_t reg_addr)
{
    uint8_t data;

    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0, 1);
    i2c_start_on_bus(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
    i2c_data_transmit(I2C0, reg_addr);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);

    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(I2C0, 1);
    i2c_start_on_bus(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_RBNE));
    data = i2c_data_receive(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);

    return data;
}

void i2c_driver_read_buf(uint8_t dev_addr, uint8_t reg_addr, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(I2C0, 1);
    i2c_start_on_bus(I2C0);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TBE));
    i2c_data_transmit(I2C0, reg_addr);

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);

    while(i2c_flag_get(I2C0, I2C_FLAG_I2CBSY));

    i2c_master_addressing(I2C0, dev_addr, I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(I2C0, len);
    i2c_start_on_bus(I2C0);

    for(i = 0; i < len; i++) {
        while(!i2c_flag_get(I2C0, I2C_FLAG_RBNE));
        buf[i] = i2c_data_receive(I2C0);
    }

    while(!i2c_flag_get(I2C0, I2C_FLAG_TC));
    i2c_stop_on_bus(I2C0);
}
