#ifndef __PWM_H
#define __PWM_H

#include "stm32f4xx.h"

typedef enum {
    MOTOR_LEFT = 0,
    MOTOR_RIGHT = 1
} MotorChannel;

void ESC_PWM_Init(void);
void ESC_SetThrottle(MotorChannel motor, uint16_t throttle_us);
void ESC_StartupSequence(void);
	
typedef enum {
    SERVO_CH1 = 0,  // TIM3_CH1 (PA6) 
    SERVO_CH2 = 1,  // TIM3_CH2 (PA7) 
    SERVO_CH3 = 2,  // TIM4_CH1 (PD12) 
    SERVO_CH4 = 3   // TIM4_CH2 (PD13) 
} ServoChannel;

void Servo_SetAngle(ServoChannel ch, uint8_t angle);
// ∆’Õ®PWM≥ı ºªØ
void PWM_Init(void);


#endif /* __PWM_H */
