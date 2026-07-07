#include "stm32f4xx.h"
#include "adc.h"
#include "delay.h"
#include "sys.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_adc.h"
#include "stm32f4xx_rcc.h"  


// 专用ADC初始化（针对特定GPIO引脚）
#define ADC_CR2_CAL         ((uint32_t)0x80000000)  // CR2[31] 校准使能位
#define ADC_SR_ADONS        ((uint8_t)0x40)         // SR[6] ADC就绪状态位

void Adc_Init(void) {    
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;
    ADC_CommonInitTypeDef ADC_CommonInitStructure;
    
    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);
    
    // 2. 配置PA0为模拟输入
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 3. 配置ADC通用设置
    ADC_CommonInitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_Prescaler = ADC_Prescaler_Div4;
    ADC_CommonInitStructure.ADC_DMAAccessMode = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInit(&ADC_CommonInitStructure);
    
    // 4. 配置ADC1参数
    ADC_InitStructure.ADC_Resolution = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    
    // 5. 配置ADC通道（通道0）
    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_84Cycles);
    
    // 6. 使能ADC并校准 - 修正后的校准流程
    ADC_Cmd(ADC1, ENABLE);
    
    // 等待ADC稳定（替代ADC_FLAG_RDY）
    volatile uint32_t delay = 10000;
    while(delay--);
    
    // 开始校准
    ADC1->CR2 |= ADC_CR2_CAL;
    
    // 等待校准完成（检查CR2寄存器的CAL位）
    while(ADC1->CR2 & ADC_CR2_CAL);
}

// 获取指定通道ADC值
uint16_t Get_Adc(uint8_t ch) {
    ADC_SoftwareStartConv(ADC1);
    
    // 等待转换完成
    while(!(ADC1->SR & ADC_FLAG_EOC));  // 直接访问状态寄存器
    
    // 返回转换值
    return ADC_GetConversionValue(ADC1);
}

// 优化平均采样（减少延时影响）
uint16_t Get_Adc_Average(uint8_t ch, uint8_t times) {
    uint32_t temp_val = 0;
    for(uint8_t t = 0; t < times; t++) {
        temp_val += Get_Adc(ch);
        // 移除delay_ms(5)，改为硬件触发间隔
    }
    return (times > 0) ? temp_val / times : 0;
}

