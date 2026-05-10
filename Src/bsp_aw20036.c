#include "bsp_aw20036.h"
#include "i2c_driver.h"
#include "systick.h"

#define REG_CHIPID      0x00U
#define REG_WORK_MODE   0x01U
#define REG_SWRST       0x02U
#define REG_GCCR        0x03U
#define REG_FCS         0x04U
#define REG_CLKSYS      0x05U
#define REG_SIZE        0x80U
#define REG_PAGE        0xF0U

#define PAGE0           0xC0U
#define PAGE1           0xC1U
#define PAGE2           0xC2U
#define PAGE3           0xC3U
#define PAGE4           0xC4U

#define AW20036_REG_NUM_PAG1   36U
#define AW20036_REG_NUM_PAG2   36U
#define AW20036_REG_NUM_PAG3   36U
#define AW20036_REG_NUM_PAG4   72U

static const uint8_t aw20036_reg_map[AW20036_LED_NUM * 2] = {
    0x00,0x01, 0x02,0x03, 0x04,0x05, 0x06,0x07, 0x08,0x09, 0x0A,0x0B,
    0x0C,0x0D, 0x0E,0x0F, 0x10,0x11, 0x12,0x13, 0x14,0x15, 0x16,0x17,
    0x18,0x19, 0x1A,0x1B, 0x1C,0x1D, 0x1E,0x1F, 0x20,0x21, 0x22,0x23,
    0x24,0x25, 0x26,0x27, 0x28,0x29, 0x2A,0x2B, 0x2C,0x2D, 0x2E,0x2F,
    0x30,0x31, 0x32,0x33, 0x34,0x35, 0x36,0x37, 0x38,0x39, 0x3A,0x3B,
    0x3C,0x3D, 0x3E,0x3F, 0x40,0x41, 0x42,0x43, 0x44,0x45, 0x46,0x47
};

static void aw20036_set_page(uint8_t page)
{
    i2c_driver_write(AW20036_I2C_ADDR, REG_PAGE, page);
}

static void aw20036_soft_reset(void)
{
    aw20036_set_page(PAGE0);
    i2c_driver_write(AW20036_I2C_ADDR, REG_SWRST, 0x01U);
    delay_1ms(2U);
}

void bsp_aw20036_enable(void)
{
    gpio_bit_set(GPIOA, GPIO_PIN_2);
    delay_1ms(3U);
}

void bsp_aw20036_disable(void)
{
    gpio_bit_reset(GPIOA, GPIO_PIN_2);
}

void bsp_aw20036_init(void)
{
    uint8_t i;

    bsp_aw20036_enable();

    aw20036_soft_reset();

    aw20036_set_page(PAGE0);
    i2c_driver_write(AW20036_I2C_ADDR, REG_GCCR, (0x02U << 4U) | 0x08U);
    i2c_driver_write(AW20036_I2C_ADDR, REG_SIZE, 0x03U);
    i2c_driver_write(AW20036_I2C_ADDR, REG_WORK_MODE, 0x00U);

    aw20036_set_page(PAGE1);
    for(i = 0U; i < AW20036_REG_NUM_PAG1; i++) {
        i2c_driver_write(AW20036_I2C_ADDR, i, 0x3FU);
    }

    aw20036_set_page(PAGE3);
    for(i = 0U; i < AW20036_REG_NUM_PAG3; i++) {
        i2c_driver_write(AW20036_I2C_ADDR, i, 0x00U);
    }

    aw20036_set_page(PAGE0);
    for(i = 0U; i < 12U; i++) {
        i2c_driver_write(AW20036_I2C_ADDR, 0x31U + i, 0x01U);
    }
}

void bsp_aw20036_set_led(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t dim_r, dim_g, dim_b;
    uint8_t base;

    if(index >= AW20036_RGB_NUM) return;

    dim_r = (r >> 2U) & 0x3FU;
    dim_g = (g >> 2U) & 0x3FU;
    dim_b = (b >> 2U) & 0x3FU;

    aw20036_set_page(PAGE4);
    base = index * 6U;
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 0U], dim_r);
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 1U], 0x00U);
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 2U], dim_g);
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 3U], 0x00U);
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 4U], dim_b);
    i2c_driver_write(AW20036_I2C_ADDR, aw20036_reg_map[base + 5U], 0x00U);
}

void bsp_aw20036_clear_all(void)
{
    uint8_t i;

    aw20036_set_page(PAGE4);
    for(i = 0U; i < AW20036_REG_NUM_PAG4; i++) {
        i2c_driver_write(AW20036_I2C_ADDR, i, 0x00U);
    }
}

void bsp_aw20036_comet_effect(uint8_t r, uint8_t g, uint8_t b, uint8_t len, uint32_t speed_ms)
{
    int8_t pos;
    uint8_t i;
    uint8_t tail_r, tail_g, tail_b;

    for(pos = (int8_t)(len - 1U); pos < (int8_t)AW20036_RGB_NUM; pos++) {
        bsp_aw20036_clear_all();

        for(i = 0U; i < len; i++) {
            uint8_t led_idx = (uint8_t)(pos - (int8_t)i);
            uint8_t factor = (len - i) * 255U / len;
            tail_r = (uint8_t)((uint16_t)r * factor / 255U);
            tail_g = (uint8_t)((uint16_t)g * factor / 255U);
            tail_b = (uint8_t)((uint16_t)b * factor / 255U);
            bsp_aw20036_set_led(led_idx, tail_r, tail_g, tail_b);
        }

        delay_1ms(speed_ms);
    }
}
