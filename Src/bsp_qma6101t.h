#ifndef BSP_QMA6101T_H
#define BSP_QMA6101T_H

#include "gd32c2x1.h"

#define QMA6101T_I2C_ADDR          0x13U
#define QMA6101T_CHIP_ID           0x90U

#define QMA6101T_REG_CHIP_ID       0x00U
#define QMA6101T_REG_XOUT_LSB      0x01U
#define QMA6101T_REG_XOUT_MSB      0x02U
#define QMA6101T_REG_YOUT_LSB      0x03U
#define QMA6101T_REG_YOUT_MSB      0x04U
#define QMA6101T_REG_ZOUT_LSB      0x05U
#define QMA6101T_REG_ZOUT_MSB      0x06U
#define QMA6101T_REG_RANGE         0x0FU
#define QMA6101T_REG_ODR           0x10U
#define QMA6101T_REG_PM            0x11U
#define QMA6101T_REG_SW_RESET      0x36U
#define QMA6101T_REG_NVM           0x33U
#define QMA6101T_REG_ANA_TST0      0x4AU
#define QMA6101T_REG_ANA_AFE       0x56U
#define QMA6101T_REG_ANA_TST1      0x5FU

#define QMA6101T_RANGE_2G          0x01U
#define QMA6101T_RANGE_4G          0x02U
#define QMA6101T_RANGE_8G          0x04U

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} qma6101t_xyz_t;

void bsp_qma6101t_init(void);
uint8_t bsp_qma6101t_read_id(void);
void bsp_qma6101t_read_xyz(qma6101t_xyz_t *xyz);
float bsp_qma6101t_get_x_tilt(void);

#endif
