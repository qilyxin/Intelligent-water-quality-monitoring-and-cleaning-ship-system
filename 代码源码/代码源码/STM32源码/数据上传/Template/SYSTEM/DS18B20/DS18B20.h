#ifndef __DS18B20_H
#define __DS18B20_H

#include "stm32f4xx.h"

// 定义DS18B20使用的GPIO端口和引脚
#define DS18B20_PORT      GPIOG
#define DS18B20_PIN       GPIO_Pin_9
#define DS18B20_RCC       RCC_AHB1Periph_GPIOG

// 单总线操作宏
#define DS18B20_DQ_OUT_HIGH()  GPIO_SetBits(DS18B20_PORT, DS18B20_PIN)
#define DS18B20_DQ_OUT_LOW()   GPIO_ResetBits(DS18B20_PORT, DS18B20_PIN)
#define DS18B20_DQ_IN()        GPIO_ReadInputDataBit(DS18B20_PORT, DS18B20_PIN)

// 函数声明
void DS18B20_Init(void);
void DS18B20_StartConvert(void);
float DS18B20_GetTemp(void);
static void DS18B20_Reset(void);
static void DS18B20_WriteByte(uint8_t byte);
static uint8_t DS18B20_ReadByte(void);
static void Delay_us(uint32_t nus);

#endif
