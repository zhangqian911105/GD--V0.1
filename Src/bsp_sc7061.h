#ifndef BSP_SC7061_H
#define BSP_SC7061_H

#include "gd32c2x1.h"

#define SC7061_I2C_ADDR            0x6BU

#define SC7061_REG_CHG_CTRL0       0x00U
#define SC7061_REG_CHG_CTRL1       0x01U
#define SC7061_REG_CHG_CTRL2       0x02U
#define SC7061_REG_CHG_CTRL3       0x03U
#define SC7061_REG_CHG_CTRL4       0x04U
#define SC7061_REG_SYS_STATUS      0x08U
#define SC7061_REG_FAULT_STATUS    0x09U

#define SC7061_CHG_STAT_NOT        0x00U
#define SC7061_CHG_STAT_PRE        0x08U
#define SC7061_CHG_STAT_FAST       0x10U
#define SC7061_CHG_STAT_DONE       0x18U

#define SC7061_VBUS_STAT_MASK      0xE0U
#define SC7061_CHG_STAT_MASK       0x18U
#define SC7061_PG_STAT_MASK        0x04U

typedef enum {
    SC7061_CHG_NONE = 0,
    SC7061_CHG_PRE,
    SC7061_CHG_FAST,
    SC7061_CHG_DONE
} sc7061_chg_state_t;

void bsp_sc7061_init(void);
sc7061_chg_state_t bsp_sc7061_get_chg_state(void);
uint8_t bsp_sc7061_is_chg_full(void);
uint8_t bsp_sc7061_is_power_good(void);
uint8_t bsp_sc7061_get_fault_status(void);

#endif
