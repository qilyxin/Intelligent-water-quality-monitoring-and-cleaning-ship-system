#ifndef __UART_H
#define __UART_H

#include "stm32f4xx.h"
#include <stdio.h>

#define USART_REC_LEN  			200  	//定义最大接收字节数 200
#define EN_USART1_RX 			1		//使能（1）/禁止（0）串口1接收
#define USART3_REC_LEN  			200  	//定义最大接收字节数 200
#define EN_USART3_RX 			1		//使能（1）/禁止（0）串口1接收
	  	
extern u8  USART_RX_BUF[USART_REC_LEN]; //接收缓冲,最大USART_REC_LEN个字节.末字节为换行符 
extern u16 USART_RX_STA;         		//接收状态标记	
extern u8  USART3_RX_BUF[USART3_REC_LEN]; //接收缓冲,最大USART_REC_LEN个字节.末字节为换行符 

// 串口1初始化函数
void UART1_Init(uint32_t baudrate);
// 串口2初始化函数
void UART2_Init(uint32_t baudrate);

// 发送单个字符
void UART1_SendChar(char ch);
void UART2_SendChar(char ch);

// 发送字符串
void UART1_SendString(char *str);
void UART2_SendString(char *str);

// 发送格式化输出
int UART1_printf(char *format, ...);
int UART2_printf(char *format, ...);

// 接收字符 (阻塞式)
char UART1_ReceiveChar(void);
char UART2_ReceiveChar(void);

// 中断接收使能
void UART1_IT_Receive_Enable(void);
void UART2_IT_Receive_Enable(void);
void USART1_IRQHandler(void);

// 中断接收回调函数
void UART1_RxCpltCallback(uint8_t receivedChar);
void UART2_RxCpltCallback(uint8_t receivedChar);

#endif /* __UART_H */
