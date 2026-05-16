/*
 * bsp_uart.c - USART0串口通讯驱动
 *   PA9 = USART0_TX (AF1)
 *   PA10 = USART0_RX (AF1)
 *   中断接收(RBNE) + 轮询发送(TBE+TC)
 *   128字节接收环形缓冲区, 以\n作为帧结束标志
 */
#include "bsp_uart.h"

/* PA9 = USART0_TX (AF1), PA10 = USART0_RX (AF1) */
#define UART_TX_PIN       GPIO_PIN_9
#define UART_RX_PIN       GPIO_PIN_10
#define UART_GPIO_PORT    GPIOA
#define UART_GPIO_AF      GPIO_AF_1       /* PA9/PA10 AF1 = USART0 */
#define UART_PERIPH       USART0

/*
 * 串口接收缓冲区(环形)
 *   g_uart_rx_buf: 128字节环形缓冲区
 *   g_uart_rx_len: 当前已接收字节数(写指针)
 *   g_uart_rx_complete: 完整帧标志(收到\n后置1)
 */
volatile uint8_t  g_uart_rx_buf[UART_RX_BUF_SIZE];
volatile uint16_t g_uart_rx_len = 0;
volatile uint8_t  g_uart_rx_complete = 0;

/*
 * bsp_uart_init - USART0串口初始化
 *   参数: baudrate - 波特率(如115200)
 *   返回: 无
 *   说明: 8N1格式, 中断接收, NVIC优先级3
 */
void bsp_uart_init(uint32_t baudrate)
{
    uint32_t baudval;

    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    /*
     * GPIO: PA9(TX)+PA10(RX) → AF1, 上拉, TX推挽
     */
    gpio_mode_set(UART_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, UART_TX_PIN | UART_RX_PIN);
    gpio_output_options_set(UART_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_LEVEL_1, UART_TX_PIN);
    gpio_af_set(UART_GPIO_PORT, UART_GPIO_AF, UART_TX_PIN | UART_RX_PIN);

    usart_deinit(UART_PERIPH);

    /*
     * USART_BAUD (波特率寄存器):
     *   波特率 = CK_SYS / (16 × BAUD), 取整四舍五入:
     *   BAUD = (CK_SYS + 8×baudrate) / (16×baudrate)
     *   115200 = (48MHz + 921600) / (16×115200) = 48921600/1843200 ≈ 27
     */
    baudval = (SystemCoreClock + (8U * baudrate)) / (16U * baudrate);
    usart_baudrate_set(UART_PERIPH, baudval);

    /*
     * USART_CTL0 (控制寄存器0):
     *   BIT[12] WL = 0 → 8位数据 (USART_WL_8BIT)
     *   BIT[4] PM = 00 → 无校验 (USART_PM_NONE)
     */
    usart_word_length_set(UART_PERIPH, USART_WL_8BIT);

    /*
     * USART_CTL1 (控制寄存器1):
     *   BIT[13:12] STB = 00 → 1位停止位 (USART_STB_1BIT)
     */
    usart_stop_bit_set(UART_PERIPH, USART_STB_1BIT);

    usart_parity_config(UART_PERIPH, USART_PM_NONE);

    /*
     * USART_CTL0:
     *   BIT[3] TEN = 1 → 发送使能 (USART_TRANSMIT_ENABLE)
     *   BIT[2] REN = 1 → 接收使能 (USART_RECEIVE_ENABLE)
     */
    usart_transmit_config(UART_PERIPH, USART_TRANSMIT_ENABLE);
    usart_receive_config(UART_PERIPH, USART_RECEIVE_ENABLE);

    /*
     * USART_CTL0:
     *   BIT[5] RBNEIE = 1 → 接收缓冲非空中断使能
     *   每收到1字节触发USART0_IRQHandler
     */
    usart_interrupt_enable(UART_PERIPH, USART_INT_RBNE);

    /*
     * NVIC: USART0中断优先级=3(较低优先级)
     */
    nvic_irq_enable(USART0_IRQn, 3U);

    /*
     * USART_CTL0 BIT[0] UEN = 1 → USART使能
     */
    usart_enable(UART_PERIPH);
}

/*
 * bsp_uart_send_byte - 阻塞发送单个字节
 *   参数: data - 待发送字节
 *   返回: 无
 *   说明: 等待TBE(发送缓冲空)→写TDR→等待TC(发送完成)
 */
void bsp_uart_send_byte(uint8_t data)
{
    /*
     * USART_STAT BIT[7] TBE - 发送缓冲空标志
     *   0=缓冲满(等待), 1=缓冲空(可写入)
     */
    while(RESET == usart_flag_get(UART_PERIPH, USART_FLAG_TBE));

    /*
     * USART_TDR (发送数据寄存器):
     *   BIT[8:0] - 待发送数据(8位)
     */
    usart_data_transmit(UART_PERIPH, data);

    /*
     * USART_STAT BIT[6] TC - 发送完成标志
     *   0=正在发送, 1=发送完成(移位寄存器空闲)
     */
    while(RESET == usart_flag_get(UART_PERIPH, USART_FLAG_TC));
}

/*
 * bsp_uart_send_string - 发送以'\0'结尾的字符串
 *   参数: str - 字符串指针
 *   返回: 无
 */
void bsp_uart_send_string(const char *str)
{
    while(*str) {
        bsp_uart_send_byte((uint8_t)*str);
        str++;
    }
}

/*
 * bsp_uart_send_data - 发送指定长度数据
 *   参数: data - 数据指针, len - 长度
 *   返回: 无
 */
void bsp_uart_send_data(uint8_t *data, uint16_t len)
{
    uint16_t i;
    for(i = 0; i < len; i++) {
        bsp_uart_send_byte(data[i]);
    }
}

/*
 * bsp_uart_rx_callback - 接收中断回调
 *   参数: data - 接收到的字节
 *   返回: 无
 *   说明: 由USART0_IRQHandler调用，字节入环形缓冲
 *         收到'\n'时设置g_uart_rx_complete=1表示一帧完整指令就绪
 */
void bsp_uart_rx_callback(uint8_t data)
{
    /* 缓冲区未满才写入 */
    if(g_uart_rx_len < UART_RX_BUF_SIZE - 1) {
        g_uart_rx_buf[g_uart_rx_len++] = data;

        /*
         * 换行符\n = 指令结束标记
         *   上位机以\n结尾发送指令字符串
         */
        if(data == '\n') {
            g_uart_rx_buf[g_uart_rx_len] = '\0';    /* 加上字符串结束符 */
            g_uart_rx_complete = 1;                  /* 帧就绪 */
        }
    }
}
