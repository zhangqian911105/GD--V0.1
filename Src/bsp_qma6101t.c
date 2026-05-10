#include "bsp_qma6101t.h"
#include "i2c_driver.h"
#include "systick.h"
#include <math.h>

static uint8_t qma_range = QMA6101T_RANGE_2G;

void bsp_qma6101t_init(void)
{
    uint8_t val;
    uint8_t retry = 0U;

    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_SW_RESET, 0xB6U);
    delay_1ms(10U);

    do {
        val = i2c_driver_read(QMA6101T_I2C_ADDR, QMA6101T_REG_NVM);
        retry++;
        delay_1ms(1U);
    } while((0U == (val & 0x05U)) && (retry < 50U));

    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_PM, 0x80U);
    delay_1ms(1U);
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_PM, 0x84U);
    delay_1ms(1U);

    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_ANA_TST0, 0x20U);
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_ANA_AFE, 0x01U);
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_ANA_TST1, 0x80U);
    delay_1ms(1U);
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_ANA_TST1, 0x00U);
    delay_1ms(1U);

    qma_range = QMA6101T_RANGE_2G;
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_RANGE, qma_range);
    i2c_driver_write(QMA6101T_I2C_ADDR, QMA6101T_REG_ODR, 0x00U);
}

uint8_t bsp_qma6101t_read_id(void)
{
    return i2c_driver_read(QMA6101T_I2C_ADDR, QMA6101T_REG_CHIP_ID);
}

void bsp_qma6101t_read_xyz(qma6101t_xyz_t *xyz)
{
    uint8_t buf[6U];
    int16_t raw;

    i2c_driver_read_buf(QMA6101T_I2C_ADDR, QMA6101T_REG_XOUT_LSB, buf, 6U);

    raw = (int16_t)((uint16_t)buf[1U] << 8U | (uint16_t)buf[0U]);
    xyz->x = raw >> 2U;

    raw = (int16_t)((uint16_t)buf[3U] << 8U | (uint16_t)buf[2U]);
    xyz->y = raw >> 2U;

    raw = (int16_t)((uint16_t)buf[5U] << 8U | (uint16_t)buf[4U]);
    xyz->z = raw >> 2U;
}

float bsp_qma6101t_get_x_tilt(void)
{
    qma6101t_xyz_t xyz;
    float accel_x, accel_z;
    float tilt_rad;

    bsp_qma6101t_read_xyz(&xyz);

    accel_x = (float)xyz.x;
    accel_z = (float)xyz.z;

    if(accel_z == 0.0f) {
        return 90.0f;
    }

    tilt_rad = (float)atan2(accel_x, accel_z);
    return tilt_rad * 180.0f / 3.14159265f;
}
