#include "main.h"
#include "hardware.h"
#include "systick.h"
#include "bsp_adc.h"
#include "bsp_ultrasonic.h"
#include "bsp_motor.h"
#include "bsp_aw20036.h"
#include "bsp_qma6101t.h"
#include "bsp_sc7061.h"
#include "bsp_hall.h"
#include "bsp_lowpower.h"
#include "i2c_driver.h"

volatile SysState_TypeDef g_sys_state = SYS_STATE_INIT;
volatile uint32_t g_sys_tick = 0;

int main(void)
{
    hardware_all_init();
    systick_config();

    i2c_driver_init();

    bsp_adc_init();
    bsp_ultrasonic_init();
    bsp_motor_init();
    bsp_hall_init();
    bsp_lowpower_exti_init();

    bsp_aw20036_init();
    bsp_qma6101t_init();
    bsp_sc7061_init();

    g_sys_state = SYS_STATE_IDLE;

    while(1) {
        switch(g_sys_state) {
        case SYS_STATE_INIT:
            break;
        case SYS_STATE_IDLE:
            break;
        case SYS_STATE_RUN:
            break;
        case SYS_STATE_LOWPOWER:
            bsp_lowpower_enter_standby();
            g_sys_state = SYS_STATE_WAKEUP;
            break;
        case SYS_STATE_WAKEUP:
            g_sys_state = SYS_STATE_IDLE;
            break;
        case SYS_STATE_ERROR:
            break;
        default:
            break;
        }
    }
}
