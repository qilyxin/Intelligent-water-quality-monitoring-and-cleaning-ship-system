#ifndef __EC20_H
#define __EC20_H
#include "sys.h"
#include "delay.h"
#include "usart.h"
void  EC20_Init(void);
void  EC20Send_StrData(char *bufferdata);
void  EC20Send_HexData(char *bufferdata);	
void  EC20Send_RecAccessMode(void);
void  MQTT_Init(void);
void  Read_GPS(u8 *lat,u8 *lon);
//void oneNet_Init();
u8 Mqtt_Savedata(u8 *t_payload, float temperature, int TDS, int CO2, int TVOC, int light, double longitude, double latitude, int kind, float PH,int fan,float water,int rubbishphoto,int WindSpeed);

#endif

