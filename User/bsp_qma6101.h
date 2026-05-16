#ifndef BSP_QMA6101_H
#define BSP_QMA6101_H

#include "gd32c2x1.h"

/* QMA6101T 三轴加速度数据结构: 14位分辨率, +/-2g量程, 1g=4096LSB */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} qma6101_data_t;

/*
 * bsp_qma6101_init - QMA6101T陀螺仪初始化
 *   参数: 无 / 返回: 无
 *   说明: 软件复位芯片，等待上电完成，配置ANA_AFE寄存器，
 *         激活accelerometer(+/-2g量程)，使用I2C接口通信。
 */
void bsp_qma6101_init(void);

/*
 * bsp_qma6101_read_xyz - 读取三轴原始数据
 *   参数: data - 指向qma6101_data_t结构体的指针，存放X/Y/Z轴原始值
 *   返回: 无
 */
void bsp_qma6101_read_xyz(qma6101_data_t *data);

/*
 * bsp_qma6101_get_x_tilt_angle - 获取X轴方向360度旋转角(横滚角)
 *   参数: 无
 *   返回: X轴旋转角度(0~360度)，通过atan2(Y/Z)四象限整数近似计算:
 *         0°=水平正置, 90°=右倾, 180°=倒置, 270°=左倾
 */
int32_t bsp_qma6101_get_x_tilt_angle(void);

#endif /* BSP_QMA6101_H */
