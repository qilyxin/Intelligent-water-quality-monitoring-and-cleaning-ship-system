#include "stm32f4xx.h"
#include "stm32f4xx_usart.h"
#include "stm32f4xx_adc.h"
#include "usart.h"
#include "delay.h"
#include "misc.h" 
#include <stdint.h>
#include "DS18B20.h"
#include "sgp30.h"
#include "sys.h"
#include "GPS.h"
#include "ec20.h"
#include "lsens.h"

float temperature;    // 温度
uint16_t TDS;                 // 总溶解固体
uint32_t CO2;               // 二氧化碳浓度
uint32_t TVOC ;                // 总挥发性有机物
double longitude;       // 经度
double latitude;       // 纬度
uint8_t kind;                // 设备类型
float PH;             // PH值
uint8_t light;               // 光照强度
uint8_t fan;                 // 风扇状态
float water;          // 水位
uint8_t rubbishphoto;        // 垃圾图像状态
uint8_t WindSpeed;           // 风速


float num[2];
volatile uint8_t flag_parse = 0;
void Pub_Msgdata(void);
char *stry;
extern u8 RxBuffer2[200];
void accelerate(void);
void decelerate(void);
void errorLog(int num);
void parseGpsBuffer(void);
void printGpsBuffer(void);

int main(void)
{
	u32 sgp30_dat;
	double temp;
	SystemInit();
	delay_init(168);	    	 //延时函数初始化	  
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//设置系统中断优先级分组2
	clrStruct();
  UART1_Init(115200);	//串口初始化
	UART2_Init(115200);	
	EC20_Init();
	MQTT_Init();
	DS18B20_Init();
	Adc_Init();
	Lsens_Init(); 
	SGP30_Init();   //初始化SGP30
	delay_ms(100);
	SGP30_Write(0x20,0x08);
	sgp30_dat = SGP30_Read();//读取SGP30的值
	CO2 = (sgp30_dat & 0xffff0000) >> 16;
	TVOC = sgp30_dat & 0x0000ffff;


	while(CO2 == 400 && TVOC == 0)
	{
		SGP30_Write(0x20,0x08);
		sgp30_dat = SGP30_Read();//读取SGP30的值
		CO2 = (sgp30_dat & 0xffff0000) >> 16;//取出CO2浓度值
		TVOC = sgp30_dat & 0x0000ffff;			 //取出TVOC值
		printf("正在检测中...\r\n");
		delay_ms(500);
	}
	while(1)
	{		
		TDS=Get_Adc_Average(1,50);
//		printf("TDS: %d\r\t",adcx);
		temp=(float)TDS*(3.3/4096);
		temp = temp*100/3.3;
		if(temp > 100) temp = 100;
		
//		printf("adc val: %f\n",temp);
//		printf("TMP =  %.1f", DS18B20_Get_Temp()/10.0f );
		SGP30_Write(0x20,0x08);
		sgp30_dat = SGP30_Read();//读取SGP30的值
		CO2 = (sgp30_dat & 0xffff0000) >> 16;//取出CO2浓度值
		TVOC = sgp30_dat & 0x0000ffff;       //取出TVOC值
		temperature = DS18B20_GetTemp();
		light=Lsens_Get_Val();
		printf("%f\r\n%d\r\n%d\r\n%d\r\n%d\r\n",temperature,TDS,CO2,TVOC,light);
		delay_ms(500);
		Pub_Msgdata();
//	  TIM_ms_Init(TIM2, 1000, TIM_IT_Update,2, ENABLE);	
// 	  TIMER_CallbackInstall(HW_TIMER2, timer2);
		
		delay_ms(300);
		PCout(13)=	!PCout(13);
	}
	
}
void Pub_Msgdata(void)
{
	u8 data_len,datastr[255],send_jason[255];
	data_len=Mqtt_Savedata(send_jason,temperature,TDS,CO2,TVOC,light,longitude,latitude,kind,PH,fan,water,rubbishphoto,WindSpeed); 
	sprintf(datastr,"%d",data_len);
	printf("AT+QMTPUBEX=0,0,0,0,\"cleanship\", %s\r\n",datastr);
	delay_ms(100);
	printf(send_jason);
	stry=strstr((const char*)RxBuffer2,(const char*)"+QMTPUBEX: 0,0,0");
	while(stry==NULL)
	{
		stry=strstr((const char*)RxBuffer2,(const char*)"+QMTPUBEX: 0,0,0");
		
	}
	delay_ms(1000);
	Clear_Buffer(2);
}

