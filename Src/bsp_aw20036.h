#ifndef BSP_AW20036_H
#define BSP_AW20036_H

#include "gd32c2x1.h"

#define AW20036_I2C_ADDR           0x3AU
#define AW20036_CHIP_ID            0x18U
#define AW20036_RGB_NUM            12U
#define AW20036_LED_NUM            36U

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} aw20036_color_t;

void bsp_aw20036_init(void);
void bsp_aw20036_enable(void);
void bsp_aw20036_disable(void);
void bsp_aw20036_set_led(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
void bsp_aw20036_clear_all(void);
void bsp_aw20036_comet_effect(uint8_t r, uint8_t g, uint8_t b, uint8_t len, uint32_t speed_ms);

#endif
