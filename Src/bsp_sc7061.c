#include "bsp_sc7061.h"
#include "i2c_driver.h"

void bsp_sc7061_init(void)
{
    uint8_t val;

    val = i2c_driver_read(SC7061_I2C_ADDR, SC7061_REG_SYS_STATUS);

    i2c_driver_write(SC7061_I2C_ADDR, SC7061_REG_CHG_CTRL0, 0x20U);
}

sc7061_chg_state_t bsp_sc7061_get_chg_state(void)
{
    uint8_t val;
    uint8_t chg_stat;

    val = i2c_driver_read(SC7061_I2C_ADDR, SC7061_REG_SYS_STATUS);
    chg_stat = val & SC7061_CHG_STAT_MASK;

    if(chg_stat == SC7061_CHG_STAT_DONE) {
        return SC7061_CHG_DONE;
    } else if(chg_stat == SC7061_CHG_STAT_FAST) {
        return SC7061_CHG_FAST;
    } else if(chg_stat == SC7061_CHG_STAT_PRE) {
        return SC7061_CHG_PRE;
    } else {
        return SC7061_CHG_NONE;
    }
}

uint8_t bsp_sc7061_is_chg_full(void)
{
    uint8_t val;

    val = i2c_driver_read(SC7061_I2C_ADDR, SC7061_REG_SYS_STATUS);
    return ((val & SC7061_CHG_STAT_MASK) == SC7061_CHG_STAT_DONE) ? 1U : 0U;
}

uint8_t bsp_sc7061_is_power_good(void)
{
    uint8_t val;

    val = i2c_driver_read(SC7061_I2C_ADDR, SC7061_REG_SYS_STATUS);
    return (val & SC7061_PG_STAT_MASK) ? 1U : 0U;
}

uint8_t bsp_sc7061_get_fault_status(void)
{
    return i2c_driver_read(SC7061_I2C_ADDR, SC7061_REG_FAULT_STATUS);
}
