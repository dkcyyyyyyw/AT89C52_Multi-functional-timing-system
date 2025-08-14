#ifndef __DS18B20_H__
#define __DS18B20_H__

#include <REGX52.H>  // 51 单片机寄存器定义，根据实际 MCU 调整

// 定义 DS18B20 数据引脚（根据硬件接线修改！）
sbit DS18B20_DQ = P3^4;  

// 函数声明
void DS18B20_Init(void);                // 初始化 DS18B20
float DS18B20_ReadTemp(void);           // 读取温度值（返回浮点型）
unsigned char DS18B20_ReadByte(void);   // 从 DS18B20 读取 1 字节
void DS18B20_WriteByte(unsigned char dat); // 向 DS18B20 写入 1 字节

#endif