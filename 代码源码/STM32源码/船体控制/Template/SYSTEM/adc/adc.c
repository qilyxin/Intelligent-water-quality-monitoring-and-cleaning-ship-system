#include "stm32f4xx.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_adc.h"
#include "adc.h"
#include "delay.h"

#define ADC_CHANNEL             ADC_Channel_10      // PC0对应ADC1通道10
#define ADC_SAMPLE_TIME         ADC_SampleTime_480Cycles
#define NUM_ADC_SAMPLES         50                 // 平均值采样次数

// 初始化ADC
void ADC1_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_CommonInitTypeDef ADC_CommonInitStructure;
    ADC_InitTypeDef ADC_InitStructure;
    
    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);   // PC0
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    
    // 2. 配置GPIO
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;    // 模拟模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL; // 无上拉下拉
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // 3. ADC通用配置
    ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div4; // 84MHz/4=21MHz (<36MHz)
    ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInit(&ADC_CommonInitStructure);
    
    // 4. ADC1配置
    ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;    // 单通道
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; // 单次转换
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_T1_CC1;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    
    // 5. 配置ADC通道
    ADC_RegularChannelConfig(ADC1, ADC_CHANNEL, 1, ADC_SAMPLE_TIME);
    
    // 6. 使能ADC
    ADC_Cmd(ADC1, ENABLE);
    
//    // 7. 校准ADC (标准库兼容方法)
//    ADC_ResetCalibration(ADC1);
//    while(ADC_GetResetCalibrationStatus(ADC1) == SET);
//    
//    ADC_StartCalibration(ADC1);
//    while(ADC_GetCalibrationStatus(ADC1) == SET);
		 for(volatile int i = 0; i < 1000; i++);
}

// 获取单次ADC值
uint16_t ADC_GetValue(void) {
    // 启动转换
    ADC_SoftwareStartConv(ADC1);
    
    // 等待转换完成
    while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
    
    // 清除标志位
    ADC_ClearFlag(ADC1, ADC_FLAG_EOC);
    
    // 返回转换结果
    return ADC_GetConversionValue(ADC1);
}

// 获取ADC平均值
uint16_t ADC_GetAverageValue(uint8_t num_samples) {
    uint32_t sum = 0;
    
    if(num_samples == 0) num_samples = 1;
    
    for(uint8_t i = 0; i < num_samples; i++) {
        sum += ADC_GetValue();
        // 简单延时
        for(volatile uint32_t d = 0; d < 100; d++);
    }
    
    return (uint16_t)(sum / num_samples);
}
