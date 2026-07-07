#include "ds18b20.h"

// 初始化函数
void DS18B20_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIO时钟
    RCC_AHB1PeriphClockCmd(DS18B20_RCC, ENABLE);
    
    // 配置GPIO为推挽输出模式
    GPIO_InitStructure.GPIO_Pin = DS18B20_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;    // 初始化为输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;   // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;     // 上拉防止总线浮空
    GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
    
    // 总线拉高
    DS18B20_DQ_OUT_HIGH();
}

// 启动温度转换
void DS18B20_StartConvert(void) {
    DS18B20_Reset();               // 复位单总线
    DS18B20_WriteByte(0xCC);       // 跳过ROM命令
    DS18B20_WriteByte(0x44);       // 启动温度转换命令
}

// 获取温度值（单位：℃）
float DS18B20_GetTemp(void) {
    uint8_t temp_low, temp_high;
    int16_t temp;
    float temperature;
    
    DS18B20_Reset();               // 复位单总线
    DS18B20_WriteByte(0xCC);       // 跳过ROM命令
    DS18B20_WriteByte(0xBE);       // 读取暂存器命令
    
    // 读取两个字节的温度数据
    temp_low = DS18B20_ReadByte();
    temp_high = DS18B20_ReadByte();
    
    // 组合成16位温度值
    temp = (temp_high << 8) | temp_low;
    
    // 转换为实际温度值（DS18B20的分辨率为0.0625℃）
    temperature = (float)temp * 0.0625f;
    
    return temperature;
}

// 单总线复位
static void DS18B20_Reset(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 配置为推挽输出模式
    GPIO_InitStructure.GPIO_Pin = DS18B20_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
    
    // 主机拉低总线480us
    DS18B20_DQ_OUT_LOW();
    Delay_us(480);
    
    // 主机释放总线（上拉电阻将总线拉高）
    DS18B20_DQ_OUT_HIGH();
    
    // 等待15-60us
    Delay_us(60);
    
    // 切换到输入模式检测从机应答
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
    
    // 等待从机应答（低电平60-240us）
    while(DS18B20_DQ_IN() == SET);  // 等待总线变低
    while(DS18B20_DQ_IN() == RESET);// 等待总线释放（变高）
}

// 向DS18B20写入一个字节
static void DS18B20_WriteByte(uint8_t byte) {
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 设置为输出模式
    GPIO_InitStructure.GPIO_Pin = DS18B20_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
    
    // 逐位写入
    for(uint8_t i = 0; i < 8; i++) {
        // 写0时序：拉低总线60us，然后释放总线
        if(byte & 0x01) {
            DS18B20_DQ_OUT_LOW();
            Delay_us(1);      // 拉低1us以上
            DS18B20_DQ_OUT_HIGH();
            Delay_us(60);     // 等待60us结束
        } 
        // 写1时序：拉低总线15us，然后释放总线
        else {
            DS18B20_DQ_OUT_LOW();
            Delay_us(60);     // 拉低60us
            DS18B20_DQ_OUT_HIGH();
            Delay_us(10);     // 恢复时间
        }
        byte >>= 1;  // 准备写下一bit
    }
}

// 从DS18B20读取一个字节
static uint8_t DS18B20_ReadByte(void) {
    uint8_t byte = 0;
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 设置为输入模式（带内部上拉）
    GPIO_InitStructure.GPIO_Pin = DS18B20_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
    
    for(uint8_t i = 0; i < 8; i++) {
        // 主机拉低总线1us
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
        GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
        GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
        
        DS18B20_DQ_OUT_LOW();
        Delay_us(1);
        
        // 切换到输入模式检测数据
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
        GPIO_Init(DS18B20_PORT, &GPIO_InitStructure);
        
        // 延时后读取总线电平
        Delay_us(9);
        if(DS18B20_DQ_IN() == SET) {
            byte |= 0x01 << i;  // 读取到1
        } else {
            // 读取到0（不做操作，因为初始值为0）
        }
        
        // 等待至少45us完成整个时间槽
        Delay_us(45);
    }
    
    return byte;
}

// 微秒级延时函数
static void Delay_us(uint32_t nus) {
    uint32_t tickstart = DWT->CYCCNT; // 使用DWT周期计数器
    uint32_t delay = nus * (SystemCoreClock / 1000000);  // 将微秒转换为CPU周期数
    
    while((DWT->CYCCNT - tickstart) < delay);
}
