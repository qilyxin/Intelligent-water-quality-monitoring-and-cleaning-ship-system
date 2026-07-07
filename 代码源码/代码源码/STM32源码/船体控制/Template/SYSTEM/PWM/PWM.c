#include "stm32f4xx.h"
#include "pwm.h"
#include "stm32f4xx_tim.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_rcc.h"
#include "delay.h"


#define ESC_PWM_FREQ          50     // 50Hz (标准电调频率)
#define ESC_PWM_PERIOD        (1000000 / ESC_PWM_FREQ) // 20ms周期 (单位: us)
#define ESC_MIN_PULSE         1000   // 最小油门脉冲 (1000us)
#define ESC_MAX_PULSE         2000   // 最大油门脉冲 (2000us)
#define ESC_NEUTRAL_PULSE     1500   // 中立位油门 (1500us)

// TIM4配置参数 (根据系统时钟84MHz计算)
#define ESC_TIM_PRESCALER     83     // 84MHz / (83+1) = 1MHz (1us计数)
#define ESC_TIM_PERIOD        (ESC_PWM_PERIOD - 1) // 20000-1=19999

// 电调硬件定义
#define ESC_TIM               TIM4
#define ESC_TIM_CLK           RCC_APB1Periph_TIM4
#define ESC_GPIO_CLK          RCC_AHB1Periph_GPIOB
#define ESC_GPIO_PORT         GPIOB
#define LEFT_ESC_PIN          GPIO_Pin_6    // TIM4 CH1 (PB6)
#define RIGHT_ESC_PIN         GPIO_Pin_7    // TIM4 CH2 (PB7)


// 初始化电调PWM
void ESC_PWM_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;
    
    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(ESC_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(ESC_TIM_CLK, ENABLE);
    
    // 2. 配置GPIO
    GPIO_InitStructure.GPIO_Pin = LEFT_ESC_PIN | RIGHT_ESC_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;        // 复用功能
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;        // 上拉
    GPIO_Init(ESC_GPIO_PORT, &GPIO_InitStructure);
    
    // 3. 引脚复用映射
    GPIO_PinAFConfig(ESC_GPIO_PORT, GPIO_PinSource6, GPIO_AF_TIM4); // PB6 -> TIM4_CH1
    GPIO_PinAFConfig(ESC_GPIO_PORT, GPIO_PinSource7, GPIO_AF_TIM4); // PB7 -> TIM4_CH2
    
    // 4. 配置定时器基础
    TIM_TimeBaseStructure.TIM_Period = ESC_TIM_PERIOD;     // 自动重装载值
    TIM_TimeBaseStructure.TIM_Prescaler = ESC_TIM_PRESCALER; // 预分频值
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(ESC_TIM, &TIM_TimeBaseStructure);
    
    // 5. 配置PWM通道
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;       // PWM模式1
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    
    // 左电机通道配置 (CH1)
    TIM_OCInitStructure.TIM_Pulse = ESC_NEUTRAL_PULSE;      // 初始脉宽(中立位)
    TIM_OC1Init(ESC_TIM, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(ESC_TIM, TIM_OCPreload_Enable);
    
    // 右电机通道配置 (CH2)
    TIM_OCInitStructure.TIM_Pulse = ESC_NEUTRAL_PULSE;      // 初始脉宽(中立位)
    TIM_OC2Init(ESC_TIM, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(ESC_TIM, TIM_OCPreload_Enable);
    
    // 6. 启动定时器
    TIM_ARRPreloadConfig(ESC_TIM, ENABLE);                  // 使能ARR预装载
    TIM_Cmd(ESC_TIM, ENABLE);                               // 启动定时器
}

void ESC_SetThrottle(MotorChannel motor, uint16_t throttle_us) {
    // 油门限幅
    if(throttle_us < ESC_MIN_PULSE) throttle_us = ESC_MIN_PULSE;
    if(throttle_us > ESC_MAX_PULSE) throttle_us = ESC_MAX_PULSE;
    
    // 设置对应通道的脉宽
    switch(motor) {
        case MOTOR_LEFT:
            TIM4->CCR1 = throttle_us;
            break;
        case MOTOR_RIGHT:
            TIM4->CCR2 = throttle_us;
            break;
    }
}

void ESC_StartupSequence(void) {
    // 1. 发送最小油门信号 (1ms)
    ESC_SetThrottle(MOTOR_LEFT, ESC_MIN_PULSE);
    ESC_SetThrottle(MOTOR_RIGHT, ESC_MIN_PULSE);
    delay_ms(2000);  // 保持2秒
    
    // 2. 发送最大油门信号 (2ms)
    ESC_SetThrottle(MOTOR_LEFT, ESC_MAX_PULSE);
    ESC_SetThrottle(MOTOR_RIGHT, ESC_MAX_PULSE);
    delay_ms(2000);  // 保持2秒
    
    // 3. 回到最小油门 (准备启动)
    ESC_SetThrottle(MOTOR_LEFT, ESC_MIN_PULSE);
    ESC_SetThrottle(MOTOR_RIGHT, ESC_MIN_PULSE);
    delay_ms(1000);  // 保持1秒
    
    // 现在可以正常控制油门了
}

#define SERVO_MIN_ANGLE 1
#define SERVO_MAX_ANGLE 180

// PWM周期参数 (50Hz -> 20ms周期)
#define PWM_PERIOD 19999    // 定时器计数周期值
#define PWM_PRESCALER 83    // 预分频值 (84MHz/(84*1000) = 1MHz计数频率)

// 脉宽范围 (0.5ms~2.5ms 对应 500~2500个计数)
#define SERVO_MIN_PULSE 500
#define SERVO_MAX_PULSE 2500

void PWM_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef TIM_OCInitStructure;
    
    // 1. 开启所有需要的时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3 | RCC_APB1Periph_TIM4, ENABLE);
    
    // 2. 配置PA6和PA7 (TIM3通道1和2) - 保留
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_TIM3);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_TIM3);
    
    // 3. 配置PD14和PD15 (TIM4通道3和4) - 更换为通道3/4
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource14, GPIO_AF_TIM4);  // TIM4_CH3
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource15, GPIO_AF_TIM4);  // TIM4_CH4
    
    // 4. 初始化TIM3 (保留通道)
    TIM_TimeBaseStructure.TIM_Period = PWM_PERIOD;
    TIM_TimeBaseStructure.TIM_Prescaler = PWM_PRESCALER;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
    
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    
    // TIM3通道1配置
    TIM_OCInitStructure.TIM_Pulse = SERVO_MIN_PULSE;
    TIM_OC1Init(TIM3, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
    
    // TIM3通道2配置
    TIM_OCInitStructure.TIM_Pulse = SERVO_MIN_PULSE;
    TIM_OC2Init(TIM3, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM3, TIM_OCPreload_Enable);
    
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, ENABLE);
    
    // 5. 初始化TIM4 (使用通道3和4)
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
    
    // TIM4通道3配置
    TIM_OCInitStructure.TIM_Pulse = SERVO_MIN_PULSE;
    TIM_OC3Init(TIM4, &TIM_OCInitStructure);  // 使用OC3初始化
    TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);
    
    // TIM4通道4配置
    TIM_OCInitStructure.TIM_Pulse = SERVO_MIN_PULSE;
    TIM_OC4Init(TIM4, &TIM_OCInitStructure);  // 使用OC4初始化
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);
    
    TIM_ARRPreloadConfig(TIM4, ENABLE);
    TIM_Cmd(TIM4, ENABLE);
}

void Servo_SetAngle(ServoChannel ch, uint8_t angle) {
    uint16_t pulse;
    
    // 角度限幅
    if(angle < SERVO_MIN_ANGLE) angle = SERVO_MIN_ANGLE;
    if(angle > SERVO_MAX_ANGLE) angle = SERVO_MAX_ANGLE;
    
    // 角度转脉宽
    pulse = SERVO_MIN_PULSE + (uint16_t)((SERVO_MAX_PULSE - SERVO_MIN_PULSE) * angle / SERVO_MAX_ANGLE);
    
    // 设置对应通道的脉宽
    switch(ch) {
        case SERVO_CH1:  // TIM3_CH1 (PA6)
            TIM3->CCR1 = pulse;
            break;
        case SERVO_CH2:  // TIM3_CH2 (PA7)
            TIM3->CCR2 = pulse;
            break;
        case SERVO_CH3:  // TIM4_CH3 (PD14)  // 改为通道3
            TIM4->CCR3 = pulse;  // 修改CCR寄存器
            break;
        case SERVO_CH4:  // TIM4_CH4 (PD15)  // 改为通道4
            TIM4->CCR4 = pulse;  // 修改CCR寄存器
            break;
    }
}
