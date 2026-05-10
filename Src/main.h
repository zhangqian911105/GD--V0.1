#ifndef MAIN_H
#define MAIN_H

#include "gd32c2x1.h"

/* 系统状态机定义 */
typedef enum {
    SYS_STATE_INIT = 0,
    SYS_STATE_IDLE,
    SYS_STATE_RUN,
    SYS_STATE_LOWPOWER,
    SYS_STATE_WAKEUP,
    SYS_STATE_ERROR
} SysState_TypeDef;

/* 全局状态变量 */
extern volatile SysState_TypeDef g_sys_state;
extern volatile uint32_t g_sys_tick;

#endif /* MAIN_H */
