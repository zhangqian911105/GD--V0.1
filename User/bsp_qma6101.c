/*
 * bsp_qma6101.c - QMA6101T 三轴加速度传感器驱动
 *   I2C地址: 0x13 (AD0拉高)
 *   +/-2g量程, 14位分辨率, 1g = 4096 LSB
 *   QMA6100P与QMA6101T寄存器功能完全一致
 */
#include "bsp_qma6101.h"
#include "bsp_i2c.h"

/*
 * QMA6101T I2C地址: AD0拉高 → 7位地址 0x13
 *   写: 0x26, 读: 0x27
 */
#define QMA6101_ADDR       0x13

/*
 * QMA6101T 寄存器地址定义
 */
#define QMA_REG_XOUT_L     0x01    /* X轴低字节 (D[7:0]) */
#define QMA_REG_XOUT_H     0x02    /* X轴高字节 (D[13:8]) */
#define QMA_REG_YOUT_L     0x03    /* Y轴低字节 */
#define QMA_REG_YOUT_H     0x04    /* Y轴高字节 */
#define QMA_REG_ZOUT_L     0x05    /* Z轴低字节 */
#define QMA_REG_ZOUT_H     0x06    /* Z轴高字节 */

/*
 * 控制/状态寄存器
 */
#define QMA_REG_MODE       0x11    /* G_RANGE (量程范围+工作模式寄存器) */
#define QMA_REG_SRST       0x36    /* 软件复位寄存器 */
#define QMA_REG_ANA_AFE    0x56    /* 模拟前端配置寄存器 */
#define QMA_REG_TST0_ANA   0x4A    /* 测试/模拟配置寄存器 */
#define QMA_REG_STATE      0x33    /* 状态寄存器: 上电/初始化状态 */

/*
 * 灵敏度: +/-2g量程, 14位分辨率
 *   1g = 4096 LSB, 数据为14位右对齐(高14位有效)
 */
#define QMA_SENSITIVITY    4096

/*
 * qma_combine - 将LSB+MSB合成14位有符号数据
 *   参数: lsb - 低字节, msb - 高字节(含BIT[5:0])
 *   返回: 14位有符号值(已右移2位对齐)
 *   说明: 数据在16位中左对齐(MSB[5:0]为高6位, LSB[7:0]为低8位),
 *         合成后需右移2位得到14位有效值
 */
static int16_t qma_combine(uint8_t lsb, uint8_t msb)
{
    int16_t raw;
    /* 合成: MSB[5:0] + LSB[7:0] = 14位原始值(左对齐在BIT[13:0]) */
    raw = (int16_t)((uint16_t)msb << 8 | (uint16_t)lsb);
    /* 右移2位: 14位有符号数(符号位自动扩展至BIT[15:14]) */
    raw = raw >> 2;
    return raw;
}

/*
 * bsp_qma6101_init - QMA6101T初始化
 *   参数: 无 / 返回: 无
 *   说明:
 *     1. SRST (0x36) ← 0xB6 → 软件复位
 *     2. 等待STATE (0x33) BIT[2]=1 (上电完成) + BIT[0]=1 (初始化完成)
 *     3. ANA_AFE (0x56) ← 0x01 → 使能模拟前端
 *     4. TST0_ANA (0x4A) ← 0x20 → 配置内部电压基准
 *     5. MODE (0x11) ← 0x80 → active模式, +/-2g量程
 */
void bsp_qma6101_init(void)
{
    uint8_t val;

    /*
     * SRST (0x36): 软件复位寄存器
     *   写0xB6触发芯片软件复位，复位后自动清零
     */
    bsp_i2c_write_byte(QMA6101_ADDR, QMA_REG_SRST, 0xB6);

    /* 等待复位完成 (约1000个NOP延时) */
    for(volatile int i = 0; i < 1000; i++);

    /*
     * STATE (0x33): 状态寄存器
     *   BIT[2] - 上电完成标志: 1=完成
     *   BIT[0] - 初始化完成标志: 1=完成
     *   轮询等待 (val & 0x05) == 0x05 (上电+初始化均完成)
     */
    do {
        val = bsp_i2c_read_byte(QMA6101_ADDR, QMA_REG_STATE);
    } while((val & 0x05) != 0x05);

    /*
     * ANA_AFE (0x56): 模拟前端配置
     *   BIT[0] = 1 → 使能模拟前端放大器
     */
    bsp_i2c_write_byte(QMA6101_ADDR, QMA_REG_ANA_AFE, 0x01);

    /*
     * TST0_ANA (0x4A): 测试/模拟配置
     *   BIT[5] = 1 (0x20) → 设置内部电压基准为1.2V
     */
    bsp_i2c_write_byte(QMA6101_ADDR, QMA_REG_TST0_ANA, 0x20);

    /*
     * MODE (0x11): 量程和工作模式配置
     *   BIT[7] = 1 → active模式(正常工作)
     *   BIT[1:0] = 00 → 量程+/-2g
     *   0x80: active mode, +/-2g range
     */
    bsp_i2c_write_byte(QMA6101_ADDR, QMA_REG_MODE, 0x80);
}

/*
 * bsp_qma6101_read_xyz - 读取三轴原始数据
 *   参数: data - 指向qma6101_data_t结构体
 *   返回: 无
 *   说明: 从XOUT_L(0x01)开始连续读6字节，
 *         X=XOUT_H+L, Y=YOUT_H+L, Z=ZOUT_H+L
 */
void bsp_qma6101_read_xyz(qma6101_data_t *data)
{
    uint8_t buf[6];

    /* 从XOUT_L(0x01)开始连续读6字节: X_L, X_H, Y_L, Y_H, Z_L, Z_H */
    bsp_i2c_read_bytes(QMA6101_ADDR, QMA_REG_XOUT_L, buf, 6);

    /* 分别解析三轴14位数据 */
    data->x = qma_combine(buf[0], buf[1]);  /* X轴: buf[0]=XOUT_L, buf[1]=XOUT_H */
    data->y = qma_combine(buf[2], buf[3]);  /* Y轴: buf[2]=YOUT_L, buf[3]=YOUT_H */
    data->z = qma_combine(buf[4], buf[5]);  /* Z轴: buf[4]=ZOUT_L, buf[5]=ZOUT_H */
}

/*
 * qma_atan2_360 - 整数近似atan2，返回0~360度
 *   参数: y - Y轴分量, z - Z轴分量
 *   返回: 角度(度, 0~360)
 *   说明: 使用分段线性近似atan2(y,z)，先算第一象限0~90°，
 *         再根据z和y的符号映射到四个象限0~360°:
 *           Q1(z>0, y>=0): angle (0~90)
 *           Q2(z<=0, y>=0): 180 - angle (90~180)
 *           Q3(z<=0, y<0): 180 + angle (180~270)
 *           Q4(z>0, y<0): 360 - angle (270~360)
 */
static int32_t qma_atan2_360(int32_t y, int32_t z)
{
    int32_t angle;
    int32_t abs_y, abs_z;
    int32_t z_pos, y_pos;

    /* 记录符号: z_pos/y_pos=1表示非负, 0表示负 */
    z_pos = (z >= 0) ? 1 : 0;
    y_pos = (y >= 0) ? 1 : 0;

    /* 取绝对值 */
    abs_z = (z >= 0) ? z : -z;
    abs_y = (y >= 0) ? y : -y;

    /* 避免除零 */
    if(abs_z == 0 && abs_y == 0) return 0;

    /*
     * 第一象限近似(0~90°):
     *   |y|≤|z|: angle ≈ |y|/|z| × 45  (0~45°)
     *   |y|>|z|: angle ≈ 90 - |z|/|y| × 45  (45~90°)
     */
    if(abs_y <= abs_z) {
        if(abs_z == 0) abs_z = 1;
        angle = (abs_y * 45) / abs_z;           /* 0°~45° */
    } else {
        if(abs_y == 0) abs_y = 1;
        angle = 90 - (abs_z * 45) / abs_y;      /* 45°~90° */
    }

    /*
     * 根据象限映射到0~360°
     */
    if(z_pos) {
        if(y_pos) {
            /* Q1: z>=0, y>=0 → 0~90° 保持不变 */
            return angle;
        } else {
            /* Q4: z>=0, y<0 → 270~360° */
            return 360 - angle;
        }
    } else {
        if(y_pos) {
            /* Q2: z<0, y>=0 → 90~180° */
            return 180 - angle;
        } else {
            /* Q3: z<0, y<0 → 180~270° */
            return 180 + angle;
        }
    }
}

/*
 * bsp_qma6101_get_x_tilt_angle - 获取X轴方向360度旋转角(横滚角)
 *   参数: 无
 *   返回: X轴旋转角度(0~360度)
 *   说明: 绕X轴旋转时Y/Z轴感受重力分量变化，使用atan2(Y,Z)计算:
 *         芯片水平放置时Z≈+1g,Y≈0 → 返回0°
 *         右倾90°时Y≈+1g,Z≈0 → 返回90°
 *         倒置时Z≈-1g,Y≈0 → 返回180°
 *         左倾90°时Y≈-1g,Z≈0 → 返回270°
 */
int32_t bsp_qma6101_get_x_tilt_angle(void)
{
    qma6101_data_t data;
    int32_t angle;

    bsp_qma6101_read_xyz(&data);

    /* 用Y和Z轴数据计算绕X轴旋转角(360° atan2) */
    angle = qma_atan2_360((int32_t)data.y, (int32_t)data.z);

    return angle;
}
