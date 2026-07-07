#include "lsens.h"
#include "delay.h"
#include "sys.h"
#include "stm32f4xx.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_adc.h"
#include "adc.h"
#define ADC_CH6   6  			// PA6

//初始化光敏传感器
void Lsens_Init(void)
{
   RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    
    // 2. 配置GPIO结构体
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;       // PA6
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AN;    // 模拟模式（ADC输入）
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL; // ADC输入建议不使用上/下拉
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // 3. 启用ADC1时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    
    // 4. ADC初始化
    ADC_InitTypeDef ADC_InitStruct;
    ADC_InitStruct.ADC_Resolution = ADC_Resolution_12b; // 12位分辨率
    ADC_InitStruct.ADC_ScanConvMode = DISABLE;          // 单通道模式
    ADC_InitStruct.ADC_ContinuousConvMode = DISABLE;    // 单次转换
    ADC_InitStruct.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None; // 软件触发
    ADC_InitStruct.ADC_DataAlign = ADC_DataAlign_Right; // 数据右对齐
    ADC_InitStruct.ADC_NbrOfConversion = 1;             // 1个转换
    ADC_Init(ADC1, &ADC_InitStruct);
    
    // 5. 配置ADC通道
    ADC_RegularChannelConfig(ADC1, ADC_Channel_6, 1, ADC_SampleTime_480Cycles); // PA6 = ADC1_CH6
    
    // 6. 使能ADC
    ADC_Cmd(ADC1, ENABLE);
    
}
//读取Light Sens的值
//0~100:0,最暗;100,最亮 
u8 Lsens_Get_Val(void)
{
	u32 temp_val=0;
	u8 t;
	for(t=0;t<LSENS_READ_TIMES;t++)
	{
		temp_val+=Get_Adc(ADC_CH6);	//读取ADC值
		delay_ms(5);
	}
	temp_val/=LSENS_READ_TIMES;//得到平均值 
	if(temp_val>4000)temp_val=4000;
	return (u8)(100-(temp_val/40));
}












