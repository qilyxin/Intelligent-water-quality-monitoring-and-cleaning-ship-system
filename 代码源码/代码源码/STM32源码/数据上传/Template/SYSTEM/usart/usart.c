#include "usart.h"
#include <stdarg.h>
#include <stdio.h>
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_usart.h"
#include "misc.h" 
// 重定向printf到串口1（可选）
#ifdef __GNUC__
  #define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
  #define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE {
    UART1_SendChar(ch);
    return ch;
}

uint8_t USART_RX_BUF[USART_REC_LEN];     //接收缓冲,最大USART_REC_LEN个字节.
uint16_t USART_RX_STA=0;       //接收状态标记	
#define RX_BUFFER_SIZE 200
u8 RxBuffer2[RX_BUFFER_SIZE];
volatile uint16_t Rxcouter2 = 0;
u8 RxBuffer1[200],Rxcouter1=0;
volatile uint16_t rx_index = 0; 
// ============== USART1 配置 ==============
// 初始化USART1
void UART1_Init(uint32_t baudrate) {
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;

    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10; // PA9(TX), PA10(RX)
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 3. 复用功能映射
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);

    // 4. 配置串口参数
    USART_InitStruct.USART_BaudRate = baudrate;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &USART_InitStruct);

    // 5. 使能串口
    USART_Cmd(USART1, ENABLE);
}

// 发送单个字符
void UART1_SendChar(char ch) {
    while (!(USART_GetFlagStatus(USART1, USART_FLAG_TXE)));
    USART_SendData(USART1, (uint16_t)ch);
}

// 发送字符串
void UART1_SendString(char *str) {
    while (*str) {
        UART1_SendChar(*str++);
    }
}

// 格式化输出
int UART1_printf(char *format, ...) {
    char buffer[128];
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (length > 0) {
        UART1_SendString(buffer);
    }
    return length;
}

// 阻塞式接收字符
char UART1_ReceiveChar(void) {
    while (!(USART_GetFlagStatus(USART1, USART_FLAG_RXNE)));
    return (char)USART_ReceiveData(USART1);
}

// 使能接收中断
void UART1_IT_Receive_Enable(void) {
    NVIC_InitTypeDef NVIC_InitStruct;
    
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

// USART1中断服务函数
void USART1_IRQHandler(void)                	//
	{
	uint8_t Res;
#if SYSTEM_SUPPORT_OS 		//如果SYSTEM_SUPPORT_OS为真，则需要支持OS.
	OSIntEnter();    
#endif
	if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)  //接收中断(接收到的数据必须是0x0d 0x0a结尾)
		{
		Res =USART_ReceiveData(USART1);	//读取接收到的数据
		
		if((USART_RX_STA&0x8000)==0)//接收未完成
			{
			if(USART_RX_STA&0x4000)//接收到了0x0d
				{
				if(Res!=0x0a)USART_RX_STA=0;//接收错误,重新开始
				else USART_RX_STA|=0x8000;	//接收完成了 
				}
			else //还没收到0X0D
				{	
				if(Res==0x0d)USART_RX_STA|=0x4000;
				else
					{
					USART_RX_BUF[USART_RX_STA&0X3FFF]=Res ;
					USART_RX_STA++;
					if(USART_RX_STA>(USART_REC_LEN-1))USART_RX_STA=0;//接收数据错误,重新开始接收	  
					}		 
				}
			}   		 
     } 
#if SYSTEM_SUPPORT_OS 	//如果SYSTEM_SUPPORT_OS为真，则需要支持OS.
	OSIntExit();  											 
#endif
} 

// 弱定义的回调函数
__attribute__((weak)) void UART1_RxCpltCallback(uint8_t receivedChar) {
    // 默认实现：回显接收到的字符
    UART1_SendChar(receivedChar);
}

// ============== USART2 配置 ==============
// 初始化USART2
void UART2_Init(uint32_t baudrate) {
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;

    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    // 2. 配置GPIO
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3; // PA2(TX), PA3(RX)
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 3. 复用功能映射
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_USART2);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_USART2);

    // 4. 配置串口参数
    USART_InitStruct.USART_BaudRate = baudrate;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART2, &USART_InitStruct);

    // 5. 使能串口
    USART_Cmd(USART2, ENABLE);
}

// 发送单个字符
void UART2_SendChar(char ch) {
    while (!(USART_GetFlagStatus(USART2, USART_FLAG_TXE)));
    USART_SendData(USART2, (uint16_t)ch);
}

// 发送字符串
void UART2_SendString(char *str) {
    while (*str) {
        UART2_SendChar(*str++);
    }
}

// 格式化输出
int UART2_printf(char *format, ...) {
    char buffer[128];
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (length > 0) {
        UART2_SendString(buffer);
    }
    return length;
}

// 阻塞式接收字符
char UART2_ReceiveChar(void) {
    while (!(USART_GetFlagStatus(USART2, USART_FLAG_RXNE)));
    return (char)USART_ReceiveData(USART2);
}

// 使能接收中断
void UART2_IT_Receive_Enable(void) {
    NVIC_InitTypeDef NVIC_InitStruct;
    
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    
    NVIC_InitStruct.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1; // 优先级低于USART1
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}

// USART2中断服务函数
//void USART2_IRQHandler(void) {
//    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
//        uint8_t receivedChar = USART_ReceiveData(USART2) & 0xFF;
//        UART2_RxCpltCallback(receivedChar);
//        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
//    }
//}

// 弱定义的回调函数
__attribute__((weak)) void UART2_RxCpltCallback(uint8_t receivedChar) {
    // 默认实现：回显接收到的字符
    UART2_SendChar(receivedChar);
}

void Clear_Buffer(u8 x)//清空缓存
{
    u8 i=0 ;
    if(x==1)
    {
        for(i=0;i<Rxcouter1;i++)
            RxBuffer1[i]=0;//缓存
            Rxcouter1=0;
    }
    if(x==2)
    {
        for(i=0;i<Rxcouter2;i++)
            RxBuffer2[i]=0;//缓存
            Rxcouter2=0;
    }

}
