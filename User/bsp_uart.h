#ifndef BSP_UART_H
#define BSP_UART_H

#include "gd32c2x1.h"

/*
 * UART接收缓冲区大小: 128字节循环缓冲区
 *   指令以\n结尾，最长指令(LED_SET含参数)不超过32字节，128字节足够容纳
 */
#define UART_RX_BUF_SIZE    128

/*
 * bsp_uart_init - USART0串口初始化
 *   参数: baudrate - 波特率(如115200)
 *   返回: 无
 *   说明: 配置PA9(TX)+PA10(RX)为AF1上拉，8N1格式，使能RBNE接收中断，
 *         NVIC优先级3，发送使能+接收使能。
 */
void bsp_uart_init(uint32_t baudrate);

/*
 * bsp_uart_send_byte - 发送单个字节(阻塞方式)
 *   参数: data - 待发送字节
 *   返回: 无
 *   说明: 等待TBE(发送缓冲空)后写入数据，等待TC(发送完成)后返回
 */
void bsp_uart_send_byte(uint8_t data);

/*
 * bsp_uart_send_string - 发送字符串
 *   参数: str - 以'\0'结尾的字符串指针
 *   返回: 无
 */
void bsp_uart_send_string(const char *str);

/*
 * bsp_uart_send_data - 发送指定长度数据
 *   参数: data - 数据指针, len - 数据长度(字节数)
 *   返回: 无
 */
void bsp_uart_send_data(uint8_t *data, uint16_t len);

/*
 * bsp_uart_rx_callback - 串口接收中断回调
 *   参数: data - 接收到的字节
 *   返回: 无
 *   说明: 由USART0_IRQHandler调用，将数据存入环形缓冲区，
 *         收到'\n'换行符后设置g_uart_rx_complete标志位
 */
void bsp_uart_rx_callback(uint8_t data);

/* 串口接收环形缓冲区 */
extern volatile uint8_t  g_uart_rx_buf[UART_RX_BUF_SIZE];
/* 当前已接收字节数 */
extern volatile uint16_t g_uart_rx_len;
/* 接收完成标志: 0=接收中, 1=收到换行符\n，一条完整指令就绪 */
extern volatile uint8_t  g_uart_rx_complete;

#endif /* BSP_UART_H */
