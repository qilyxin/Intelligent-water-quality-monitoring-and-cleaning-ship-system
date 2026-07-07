#ifndef __TSENSOR_H
#define __TSENSOR_H	
#include "stm32f4xx.h"

 
//void T_Adc_Init(void); //ADC通道初始化
//u16  T_Get_Adc(u8 ch); //获得某个通道值  
//u16  T_Get_Adc_Average(u8 ch,u8 times);//得到某个通道10次采样的平均值

void Adc_Init(void);
u16  Get_Adc(u8 ch); 
u16 Get_Adc_Average(u8 ch,u8 times); 

#endif 
