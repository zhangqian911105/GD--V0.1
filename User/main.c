/*
 * main.c - 产品主程序
 *   GD32C231F8P6TR, IRC48M@48MHz
 *   两大模式: 正常工作模式 + 指令模式
 *   状态机: STANDBY / CHARGING / HALL_ACTIVE
 *   所有逻辑非阻塞，基于SysTick 1ms定时驱动
 */
#include "gd32c2x1.h"
#include "systick.h"
#include "bsp_adc.h"
#include "bsp_ultrasonic.h"
#include "bsp_motor.h"
#include "bsp_aw20036.h"
#include "bsp_qma6101.h"
#include "bsp_sc7061.h"
#include "bsp_hall.h"
#include "bsp_lowpower.h"
#include "bsp_i2c.h"
#include "bsp_uart.h"
#include <string.h>
#include <stdio.h>

/*
 * 系统状态枚举
 */
typedef enum {
    STATE_STANDBY = 0,      /* 待机状态: 等待唤醒事件 */
    STATE_CHARGING,         /* 充电状态: USB插入充电中 */
    STATE_HALL_ACTIVE       /* HALL激活状态: 姿态检测+超声/电机/LED运行 */
} system_state_t;

/* ===== 全局状态变量 ===== */
static volatile system_state_t g_sys_state = STATE_STANDBY;
static volatile uint32_t g_idle_timer_ms = 0;       /* 空闲定时器(ms) */
static volatile uint32_t g_motor_cycle_ms = 0;      /* 电机周期定时器(ms) */
static volatile uint8_t  g_motor_running = 0;       /* 电机运行标志: 1=运行 0=停歇 */
static volatile uint32_t g_comet_timer_ms = 0;      /* 彗星灯效定时器(ms) */
static volatile uint32_t g_batt_check_ms = 0;       /* 电池检测间隔定时器(ms) */
static volatile uint8_t  g_batt_low = 0;            /* 电池低电标志: 1=低压 */
static volatile uint8_t  g_cmd_mode = 0;            /* 指令模式标志: 1=指令模式 0=正常模式 */

/* ===== 产品配置参数 ===== */

/*
 * IDLE_TIMEOUT_MS: 空闲超时(50s)
 *   无有效动作持续50秒后自动进入待机关机
 */
#define IDLE_TIMEOUT_MS         50000U

/*
 * MOTOR_WORK_MS / MOTOR_REST_MS: 电机工作/停歇周期(各1s)
 *   电机: 工作1秒 → 停歇1秒 → 工作1秒 ... 循环
 */
#define MOTOR_WORK_MS           1000U
#define MOTOR_REST_MS           1000U

/*
 * COMET_INTERVAL_MS: 彗星灯效动画间隔(100ms)
 *   每100ms彗星前进一个位置，12颗LED完整一圈=1.2s
 */
#define COMET_INTERVAL_MS       100U

/*
 * BATT_CHECK_INTERVAL_MS: 电池检测间隔(5s)
 *   每5秒检测一次电池电压
 */
#define BATT_CHECK_INTERVAL_MS  5000U

/*
 * TILT_THRESHOLD_ON / TILT_THRESHOLD_OFF:
 *   X轴倾斜角≥45° → 启动超声+电机+LED
 *   X轴倾斜角＜40° → 关闭超声+电机+LED
 *   5°滞回防止临界抖动
 */
#define TILT_THRESHOLD_ON       45
#define TILT_THRESHOLD_OFF      40

/*
 * BATT_LOW_VOLTAGE_MV: 低电阈值(3300mV = 3.3V)
 *   电池电压低于3.3V时点亮LED0红色提示低电
 */
#define BATT_LOW_VOLTAGE_MV     3300

/*
 * UART_BAUDRATE: 上位机通讯波特率(115200bps)
 */
#define UART_BAUDRATE           115200U

/*
 * peripheral_init - 所有外设初始化
 *   调用顺序: Systick→I2C→ADC→超声→电机→LED→QMA6101→SC7061→HALL→低功耗→UART
 */
static void peripheral_init(void)
{
    systick_config();
    bsp_i2c_init();
    bsp_adc_init();
    bsp_ultrasonic_init();
    bsp_motor_init();
    bsp_aw20036_init();
    bsp_qma6101_init();
    bsp_sc7061_init();
    bsp_hall_init();
    bsp_lowpower_wakeup_init();
    bsp_uart_init(UART_BAUDRATE);
}

/*
 * enter_standby - 进入待机模式前的清理
 *   关闭所有外设输出→清空LED→进入STANDBY状态→调用PMU待机
 */
static void enter_standby(void)
{
    bsp_ultrasonic_off();
    bsp_motor_off();
    bsp_aw20036_clear_all();
    g_sys_state = STATE_STANDBY;
    bsp_lowpower_enter_standby();
}

/*
 * process_charging - 充电状态处理
 *   每轮主循环调用一次
 *   检查充电状态: 未充电/充满→待机; 充电中→LED灯条显示充电进度
 *   充电进度: 根据电压在3.0V~4.2V之间线性映射0~12颗LED
 */
static void process_charging(void)
{
    sc7061_chg_status_t chg_status;
    uint16_t batt_mv;

    chg_status = bsp_sc7061_get_charge_status();
    batt_mv = bsp_adc_get_battery_voltage_mv();

    /* 充电完成 → 关机待机 */
    if(chg_status == SC7061_CHG_DONE) {
        bsp_aw20036_clear_all();
        enter_standby();
        return;
    }

    /* 未充电 → 关机待机 */
    if(chg_status == SC7061_CHG_NOT_CHARGING) {
        enter_standby();
        return;
    }

    /*
     * 充电进度显示: 电池电压3.0V~4.2V映射0~12颗LED
     *   progress = (mV - 3000) × 12 / 1200
     *   已充到该电压的LED亮蓝色，未到亮灭
     */
    uint8_t progress;
    if(batt_mv < 3000) progress = 0;
    else if(batt_mv > 4200) progress = 12;
    else progress = (uint8_t)((uint32_t)(batt_mv - 3000) * 12 / 1200);

    for(uint8_t i = 0; i < 12; i++) {
        bsp_aw20036_set_led(i, i < progress ? 0 : 0, i < progress ? 50 : 0, 0);
    }
}

/*
 * process_hall_active - HALL激活状态处理
 *   每轮主循环调用一次
 *   检查HALL状态→检测X轴倾角→控制超声/电机/LED→空闲超时处理
 */
static void process_hall_active(void)
{
    int32_t tilt_angle;

    /* HALL拉低 → 立即关机待机 */
    if(bsp_hall_get_state() == HALL_RECOGNIZED) {
        enter_standby();
        return;
    }

    tilt_angle = bsp_qma6101_get_x_tilt_angle();

    /*
     * 倾角≥45°: 启动超声+电机(1s工作/1s停歇)+LED彗星灯效
     */
    if(tilt_angle >= TILT_THRESHOLD_ON) {
        bsp_ultrasonic_on();

        /* 电机1s工作/1s停歇循环 */
        g_motor_cycle_ms++;
        if(g_motor_running) {
            if(g_motor_cycle_ms >= MOTOR_WORK_MS) {
                bsp_motor_off();
                g_motor_running = 0;
                g_motor_cycle_ms = 0;
            }
        } else {
            if(g_motor_cycle_ms >= MOTOR_REST_MS) {
                bsp_motor_on();
                bsp_motor_set_duty(50);         /* 50%占空比 */
                g_motor_running = 1;
                g_motor_cycle_ms = 0;
            }
        }

        /* 彗星灯效: 每100ms前进一步 */
        g_comet_timer_ms++;
        if(g_comet_timer_ms >= COMET_INTERVAL_MS) {
            bsp_aw20036_comet_effect(0, 0, 50); /* 蓝色彗星 */
            g_comet_timer_ms = 0;
        }
    }
    /*
     * 倾角＜40°: 关闭超声+电机+LED
     */
    else if(tilt_angle < TILT_THRESHOLD_OFF) {
        bsp_ultrasonic_off();
        bsp_motor_off();
        bsp_aw20036_clear_all();
        g_motor_running = 0;
        g_motor_cycle_ms = 0;
    }

    /* 空闲超时: 持续无有效动作超过50s → 自动关机 */
    g_idle_timer_ms++;
    if(g_idle_timer_ms >= IDLE_TIMEOUT_MS) {
        enter_standby();
    }
}

/*
 * check_battery - 电池电压检测
 *   每5s检测一次，低于3.3V时LED0红色提示
 */
static void check_battery(void)
{
    uint16_t batt_mv;
    g_batt_check_ms++;

    if(g_batt_check_ms >= BATT_CHECK_INTERVAL_MS) {
        g_batt_check_ms = 0;
        batt_mv = bsp_adc_get_battery_voltage_mv();

        if(batt_mv < BATT_LOW_VOLTAGE_MV) {
            g_batt_low = 1;
            /* LED0亮红色提示低电 */
            bsp_aw20036_set_led(0, 50, 0, 0);
        } else {
            g_batt_low = 0;
        }
    }
}

/*
 * str_casecmp - 不区分大小写的字符串比较
 *   参数: a, b - 待比较字符串
 *   返回: 0=相同, 非0=不同
 *   说明: 英文字母转大写后逐字节比较
 */
static int str_casecmp(const char *a, const char *b)
{
    while(*a && *b) {
        char ca = *a;
        char cb = *b;
        /* ASCII: 'a'-'z' → 'A'-'Z' (减32) */
        if(ca >= 'a' && ca <= 'z') ca -= 32;
        if(cb >= 'a' && cb <= 'z') cb -= 32;
        if(ca != cb) return 1;
        a++; b++;
    }
    return (*a == *b) ? 0 : 1;
}

/*
 * uart_ack - 发送指令应答
 *   参数: msg - 应答字符串(不含换行)
 *   返回: 无
 *   说明: 自动追加\r\n发送
 */
static void uart_ack(const char *msg)
{
    bsp_uart_send_string(msg);
    bsp_uart_send_string("\r\n");
}

/*
 * cmd_process_line - 处理一条完整指令
 *   参数: line - 指令字符串(已去除尾部的\r\n)
 *   返回: 无
 *   协议: 字符串协议，不区分大小写
 *     ENTER_CMD   → 进入指令模式
 *     EXIT_CMD    → 退出指令模式
 *     MOTOR_ON    → 打开电机
 *     MOTOR_OFF   → 关闭电机
 *     ULTRASONIC_ON / _OFF → 控制超声
 *     GET_GSENSOR → XYZ三轴原始数据
 *     GET_VBAT    → 电池电压
 *     LED_SET:id,r,g,b → 控制单颗LED
 *     LED_ALL:r,g,b → 控制全部LED
 *   未识别的指令回复 ERROR: UNKNOWN_CMD
 */
static void cmd_process_line(char *line)
{
    int v1, v2, v3;
    int i;

    /*
     * ENTER_CMD: 进入指令模式
     *   设置g_cmd_mode=1，暂停正常工作模式逻辑
     */
    if(str_casecmp(line, "ENTER_CMD") == 0) {
        g_cmd_mode = 1;
        uart_ack("OK: ENTER_CMD");
        return;
    }

    /*
     * EXIT_CMD: 退出指令模式
     *   清除g_cmd_mode=0，恢复正常工作模式
     */
    if(str_casecmp(line, "EXIT_CMD") == 0) {
        g_cmd_mode = 0;
        uart_ack("OK: EXIT_CMD");
        return;
    }

    /* MOTOR_ON: 开启电机(50%占空比) */
    if(str_casecmp(line, "MOTOR_ON") == 0) {
        bsp_motor_on();
        bsp_motor_set_duty(50);
        uart_ack("OK: MOTOR_ON");
        return;
    }

    /* MOTOR_OFF: 关闭电机 */
    if(str_casecmp(line, "MOTOR_OFF") == 0) {
        bsp_motor_off();
        uart_ack("OK: MOTOR_OFF");
        return;
    }

    /* ULTRASONIC_ON: 开启超声 */
    if(str_casecmp(line, "ULTRASONIC_ON") == 0) {
        bsp_ultrasonic_on();
        uart_ack("OK: ULTRASONIC_ON");
        return;
    }

    /* ULTRASONIC_OFF: 关闭超声 */
    if(str_casecmp(line, "ULTRASONIC_OFF") == 0) {
        bsp_ultrasonic_off();
        uart_ack("OK: ULTRASONIC_OFF");
        return;
    }

    /*
     * GET_GSENSOR: 获取QMA6101T三轴原始数据
     *   回复格式: "X:xxx Y:xxx Z:xxx"
     */
    if(str_casecmp(line, "GET_GSENSOR") == 0) {
        qma6101_data_t data;
        char buf[64];
        bsp_qma6101_read_xyz(&data);
        sprintf(buf, "X:%d Y:%d Z:%d", data.x, data.y, data.z);
        uart_ack(buf);
        return;
    }

    /*
     * GET_VBAT: 获取电池电压
     *   回复格式: "VBAT:x.xxV" (如 VBAT:4.10V)
     */
    if(str_casecmp(line, "GET_VBAT") == 0) {
        uint16_t mv = bsp_adc_get_battery_voltage_mv();
        char buf[32];
        sprintf(buf, "VBAT:%d.%02dV", mv / 1000, (mv % 1000) / 10);
        uart_ack(buf);
        return;
    }

    /*
     * LED_SET:id,r,g,b: 设置单颗LED
     *   id: 0-11, r/g/b: 0-255
     *   用sscanf解析4个参数
     */
    if(sscanf(line, "LED_SET:%d,%d,%d,%d", &v1, &v2, &v3, &i) == 4) {
        if(v1 >= 0 && v1 <= 11 && v2 >= 0 && v2 <= 255 &&
           v3 >= 0 && v3 <= 255 && i >= 0 && i <= 255) {
            bsp_aw20036_set_led((uint8_t)v1, (uint8_t)v2, (uint8_t)v3, (uint8_t)i);
            char buf[32];
            sprintf(buf, "OK: LED_SET %d", v1);
            uart_ack(buf);
            return;
        }
    }

    /*
     * LED_ALL:r,g,b: 设置全部12颗LED统一颜色
     *   r/g/b: 0-255
     *   用sscanf解析3个参数
     */
    if(sscanf(line, "LED_ALL:%d,%d,%d", &v1, &v2, &v3) == 3) {
        if(v1 >= 0 && v1 <= 255 && v2 >= 0 && v2 <= 255 && v3 >= 0 && v3 <= 255) {
            for(i = 0; i < 12; i++) {
                bsp_aw20036_set_led((uint8_t)i, (uint8_t)v1, (uint8_t)v2, (uint8_t)v3);
            }
            uart_ack("OK: LED_ALL");
            return;
        }
    }

    /* 未识别的指令 */
    uart_ack("ERROR: UNKNOWN_CMD");
}

/*
 * cmd_poll - 串口指令轮询处理
 *   检查g_uart_rx_complete标志，有完整指令时处理
 *   去除指令尾部\r\n换行符，调用cmd_process_line处理
 */
static void cmd_poll(void)
{
    uint8_t i;
    char line[UART_RX_BUF_SIZE];

    /* 无完整帧则直接返回 */
    if(!g_uart_rx_complete) return;
    g_uart_rx_complete = 0;

    /* 从接收缓冲区复制到局部变量 */
    for(i = 0; i < g_uart_rx_len; i++) {
        line[i] = (char)g_uart_rx_buf[i];
    }
    line[g_uart_rx_len] = '\0';

    /* 去除尾部的\r和\n (Windows换行: \r\n) */
    while(line[g_uart_rx_len - 1] == '\n' || line[g_uart_rx_len - 1] == '\r') {
        g_uart_rx_len--;
        line[g_uart_rx_len] = '\0';
    }

    /* 复位接收长度，准备下一次接收 */
    g_uart_rx_len = 0;

    /* 处理完整指令 */
    cmd_process_line(line);
}

/*
 * main - 主函数
 *   初始化所有外设→进入主循环
 *   主循环:
 *     1. cmd_poll() - 处理串口指令
 *     2. 若在指令模式下跳过正常模式逻辑
 *     3. 否则按状态机运行(STANDBY/CHARGING/HALL_ACTIVE)
 *     4. check_battery() - 电池电压检测
 */
int main(void)
{
    peripheral_init();

    while(1) {
        /* 串口指令轮询(优先级最高) */
        cmd_poll();

        /* 指令模式下跳过正常工作模式逻辑 */
        if(g_cmd_mode) {
            continue;
        }

        /* 正常工作模式状态机 */
        switch(g_sys_state) {

        /*
         * STATE_STANDBY: 待机状态
         *   等待SC7061充电唤醒或HALL释放唤醒
         */
        case STATE_STANDBY:
            if(g_sc7061_wakeup_flag) {
                g_sc7061_wakeup_flag = 0;
                g_sys_state = STATE_CHARGING;
                g_idle_timer_ms = 0;
            }
            if(g_hall_wakeup_flag) {
                g_hall_wakeup_flag = 0;
                if(bsp_hall_get_state() == HALL_RELEASED) {
                    g_sys_state = STATE_HALL_ACTIVE;
                    g_idle_timer_ms = 0;
                    g_motor_cycle_ms = 0;
                    g_comet_timer_ms = 0;
                }
            }
            break;

        /*
         * STATE_CHARGING: 充电状态
         *   执行充电进度显示，同时检测HALL唤醒切换
         */
        case STATE_CHARGING:
            process_charging();
            if(g_hall_wakeup_flag) {
                g_hall_wakeup_flag = 0;
                if(bsp_hall_get_state() == HALL_RELEASED) {
                    g_sys_state = STATE_HALL_ACTIVE;
                    g_idle_timer_ms = 0;
                    g_motor_cycle_ms = 0;
                    g_comet_timer_ms = 0;
                }
            }
            break;

        /*
         * STATE_HALL_ACTIVE: HALL激活状态
         *   执行姿态检测+超声/电机/LED控制，同时检测充电唤醒
         */
        case STATE_HALL_ACTIVE:
            process_hall_active();
            if(g_sc7061_wakeup_flag) {
                g_sc7061_wakeup_flag = 0;
            }
            break;

        default:
            g_sys_state = STATE_STANDBY;
            break;
        }

        /* 电池电压检测(所有状态通用) */
        check_battery();
    }
}
