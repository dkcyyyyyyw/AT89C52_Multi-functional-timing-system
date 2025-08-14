#include "DS18B20.h"
#include "Delay.h"   // 需包含延时函数（如：Delay_us、Delay_ms ）

/**
 * @brief 初始化 DS18B20（复位 + 等待响应）
 * @param 无
 * @return 无
 */
void DS18B20_Init(void) {
    DS18B20_DQ = 0;  // 拉低总线，发复位脉冲
    Delay(2);     // 延时 2ms（复位脉冲宽度 ≥480us ）
    DS18B20_DQ = 1;  // 释放总线
    Delay_us(60);    // 等待 DS18B20 响应（存在脉冲 15~60us ）
    // 无需显式检查存在脉冲，若需严谨可判断总线电平
}

/**
 * @brief 向 DS18B20 写入 1 字节数据
 * @param dat：要写入的字节
 * @return 无
 */
void DS18B20_WriteByte(unsigned char dat) {
    unsigned char i;
    for (i = 0; i < 8; i++) {
        DS18B20_DQ = 0;          // 拉低总线，准备写时间隙
        Delay_us(2);             // 延时 2us（写时间隙开始）
        DS18B20_DQ = dat & 0x01; // 写最低位
        Delay_us(60);            // 保持时间隙 ≥60us
        DS18B20_DQ = 1;          // 释放总线
        dat >>= 1;               // 移位，准备写下一位
    }
}

/**
 * @brief 从 DS18B20 读取 1 字节数据
 * @param 无
 * @return 读取的字节
 */
unsigned char DS18B20_ReadByte(void) {
    unsigned char i, dat = 0;
    for (i = 0; i < 8; i++) {
        DS18B20_DQ = 0;          // 拉低总线，发起读取时间隙
        Delay_us(2);             // 延时 2us
        DS18B20_DQ = 1;          // 释放总线，等待 DS18B20 输出数据
        Delay_us(8);             // 等待数据稳定（≥15us 采样）
        dat >>= 1;               // 高位先存，需右移（或根据时序调整）
        if (DS18B20_DQ) dat |= 0x80; // 读取当前位
        Delay_us(50);            // 保持总线稳定
    }
    return dat;
}

/**
 * @brief 读取 DS18B20 温度值（浮点型）
 * @param 无
 * @return 温度值（如：25.5℃ 返回 25.5 ）
 */
float DS18B20_ReadTemp(void) {
    unsigned char TL, TH;  // 温度低字节、高字节
    short temp;            // 暂存原始温度值（16 位）
    float result;

    DS18B20_Init();            // 初始化
    DS18B20_WriteByte(0xCC);   // 跳过 ROM（单总线只有 1 个设备时用）
    DS18B20_WriteByte(0x44);   // 启动温度转换
    Delay(750);             // 等待转换完成（最大 750ms ）

    DS18B20_Init();            // 重新初始化
    DS18B20_WriteByte(0xCC);   // 跳过 ROM
    DS18B20_WriteByte(0xBE);   // 读取暂存器

    TL = DS18B20_ReadByte();   // 读温度低字节
    TH = DS18B20_ReadByte();   // 读温度高字节

    temp = (TH << 8) | TL;     // 合并为 16 位原始数据
    if (temp < 0) {            // 负温度处理（DS18B20 补码）
        temp = ~temp + 1;      // 取反 +1 得绝对值
        result = -temp / 16.0; // 转换为浮点型（负温度）
    } else {
        result = temp / 16.0;  // 正温度直接转换
    }
    return result;
}