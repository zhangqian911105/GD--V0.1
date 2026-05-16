/*
 * gd32c2x1_it.c - 中断服务函数
 *   包含所有外设中断处理: SysTick, EXTI0, EXTI5_9, USART0
 */
#include "gd32c2x1_it.h"
#include "systick.h"
#include "bsp_hall.h"
#include "bsp_sc7061.h"
#include "bsp_uart.h"

/*
 * NMI_Handler - 不可屏蔽中断
 */
void NMI_Handler(void)
{
}

/*
 * HardFault_Handler - 硬件错误中断
 *   死循环等待调试器介入
 */
void HardFault_Handler(void)
{
    while(1) {
    }
}

/*
 * SVC_Handler - 系统服务调用中断
 */
void SVC_Handler(void)
{
}

/*
 * PendSV_Handler - 挂起系统服务中断
 */
void PendSV_Handler(void)
{
}

/*
 * SysTick_Handler - 系统滴答定时器中断
 *   每1ms调用一次，递减延时计数器
 */
void SysTick_Handler(void)
{
    delay_decrement();
}

/*
 * EXTI0_IRQHandler - PA0外部中断(HALL唤醒)
 *   触发: PA0上升沿(HALL释放→高电平)
 */
void EXTI0_IRQHandler(void)
{
    /* 检查EXTI0中断标志 */
    if(RESET != exti_interrupt_flag_get(EXTI_0)) {
        /* 清除EXTI0中断挂起标志 */
        exti_interrupt_flag_clear(EXTI_0);
        /* 回调HALL驱动 */
        hall_exti_callback();
    }
}

/*
 * EXTI5_9_IRQHandler - EXTI5~9共用中断向量
 *   触发: PB6下降沿(SC7061充电检测)
 */
void EXTI5_9_IRQHandler(void)
{
    /* 检查EXTI6中断标志 */
    if(RESET != exti_interrupt_flag_get(EXTI_6)) {
        /* 清除EXTI6中断挂起标志 */
        exti_interrupt_flag_clear(EXTI_6);
        /* 回调SC7061驱动 */
        sc7061_exti_callback();
    }
}

/*
 * ADC_IRQHandler - ADC中断(预留)
 */
void ADC_IRQHandler(void)
{
}

/*
 * I2C0_EV_IRQHandler - I2C0事件中断(预留)
 */
void I2C0_EV_IRQHandler(void)
{
}

/*
 * I2C0_ER_IRQHandler - I2C0错误中断(预留)
 */
void I2C0_ER_IRQHandler(void)
{
}

/*
 * USART0_IRQHandler - USART0接收中断
 *   每收到1字节触发，读RDR清除RBNE，回调bsp_uart_rx_callback
 *   协议: 上位机发送指令字符串以\n结尾
 */
void USART0_IRQHandler(void)
{
    /*
     * USART_STAT BIT[5] RBNE - 接收缓冲非空标志
     *   0=缓冲区空, 1=有新数据可读
     */
    if(RESET != usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE)) {
        /*
         * USART_RDR (接收数据寄存器):
         *   BIT[8:0] - 接收到的8位数据
         */
        uint8_t data = (uint8_t)usart_data_receive(USART0);

        /*
         * USART_STAT BIT[5] RBNE - 读RDR自动清除RBNE标志
         */
        usart_flag_clear(USART0, USART_FLAG_RBNE);

        /* 字节传入UART接收缓冲区 */
        bsp_uart_rx_callback(data);
    }
}
