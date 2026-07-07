#include "stm32f4xx.h"
#include "stm32f4xx_usart.h"
#include "stm32f4xx_adc.h"
#include "usart.h"
#include "delay.h"
#include "PWM.h"
#include "misc.h" 
#include <stdint.h>
#include "adc.h"

int ad1,ad2,v1,v2,p=0,level;
uint8_t rubbish=1;
uint8_t len;
unsigned int i=0;
volatile uint8_t flag_parse = 0;

void USART2_IRQHandler(void) {
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET) {
        uint8_t ch = USART_ReceiveData(USART2) & 0xFF;
        
        if (ch == '1') {
            flag_parse = 1;
        }
        else if (ch == '0') {
            flag_parse = 0;
        }
				else if (ch == '2') {
            flag_parse = 2;
        }
				else if (ch == '3') {
            flag_parse = 3;
        }
        
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
}

int main(void)
{
	
	SystemInit();
	delay_init(168);	    	 //延时函数初始化	  
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//设置系统中断优先级分组2
	UART1_Init(9600);	//串口初始化
	UART2_Init(9600);	
	UART2_IT_Receive_Enable();
  PWM_Init();
	ADC1_Init();
	// 初始化电调PWM
  ESC_PWM_Init();
    
  // 执行电调启动序列
//  ESC_StartupSequence();
	  ESC_SetThrottle(MOTOR_LEFT, 1000);
    ESC_SetThrottle(MOTOR_RIGHT,1000);
    delay_ms(2000);  // 保持2秒
    
    // 2. 发送最大油门信号 (2ms)
    ESC_SetThrottle(MOTOR_LEFT, 2000);
    ESC_SetThrottle(MOTOR_RIGHT,2000);
    delay_ms(2000);  // 保持2秒
    
    // 3. 回到最小油门 (准备启动)
    ESC_SetThrottle(MOTOR_LEFT, 1000);
    ESC_SetThrottle(MOTOR_RIGHT,1000);
    delay_ms(1000);  // 保持1秒
		
  while (1) {
		ad1=ADC_GetAverageValue(50);
		v1=ad1/12.42;	//得到1通道电压值  放大了100倍 
		
		p=(0.062672*ad1/12.42)*100; // 	   y = 6.2672x - 0.44178  气压放大100倍
		level= 6.31*ad1/12.42;	 //y = 63.1x + 5.9739  计算液位 放大10倍，保留1个小数
		printf("ad1: %d\n,v1: %d\n,p: %d\n,level: %d\n",ad1,v1,p,level);

//    // 回显接收到的数据
   if (flag_parse==0) {
		 
		 ESC_SetThrottle(MOTOR_LEFT, 0);
     ESC_SetThrottle(MOTOR_RIGHT, 0);
           					
		}
		
		else if (flag_parse==1) {
		 
		 ESC_SetThrottle(MOTOR_LEFT, 1600);
     ESC_SetThrottle(MOTOR_RIGHT, 1600);  					
		}
	 
		 else if (flag_parse==2) {
		 
		 Servo_SetAngle(SERVO_CH2, 20);
     Servo_SetAngle(SERVO_CH4, 160);      					
		}
		 
		 else if (flag_parse==3) {
		 
		 Servo_SetAngle(SERVO_CH2, 0);
     Servo_SetAngle(SERVO_CH4, 0);    
           					
		}
////	 
				if(USART_RX_STA&0x8000)
		{					   
				len=USART_RX_STA&0x3fff;//得到此次接收到的数据长度
				if(len>0)
		    {
				if(USART_RX_BUF[0]=='r'&&USART_RX_BUF[1]=='u'&&USART_RX_BUF[2]=='b'&&USART_RX_BUF[3]=='b'&&USART_RX_BUF[4]=='i'&&USART_RX_BUF[5]=='s'&&USART_RX_BUF[6]=='h')
				{
					if(rubbish==1)
					{
							rubbish=0;
						
							Servo_SetAngle(SERVO_CH1, 90);
							delay_ms(500); 
							if(level>=350)
							{
								Servo_SetAngle(SERVO_CH3, 0);
				
							}
							else 
							{
								Servo_SetAngle(SERVO_CH3, 90);
				
							}
							delay_ms(500); 
							Servo_SetAngle(SERVO_CH1, 0);
							delay_ms(500); 
						 //清空盒中水	 
					}			
				}
////				
			}
				for (i=0; i < len; i++)
				{
					USART_RX_BUF[i] = '\0' ;
				}
				USART_RX_STA=0;
				
	  }
		
		else
		{  
			Servo_SetAngle(SERVO_CH1, 0);
			rubbish=1;
		}
  }
}

