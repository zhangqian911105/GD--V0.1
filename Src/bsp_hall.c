#include "bsp_hall.h"

void bsp_hall_init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    gpio_mode_set(HALL_PORT, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, HALL_PIN);
}

uint8_t bsp_hall_read_state(void)
{
    if(SET == gpio_input_bit_get(HALL_PORT, HALL_PIN)) {
        return HALL_STATE_RELEASED;
    } else {
        return HALL_STATE_ATTACHED;
    }
}
