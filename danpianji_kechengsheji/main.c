#include <regx52.h>
#include <absacc.h>
#include "LCD1602.h"
#include "Delay.h"
#include <intrins.h>
#include "DS1302.h"
#include "DS18B20.h"

// 硬件定义
#define PA XBYTE[0xfff8] 
#define PB XBYTE[0xfff9] 
#define PC XBYTE[0xfffa] 
#define COM XBYTE[0xfffb] 

// 按键定义
sbit key_start = P3^1;  // 计时控制键
sbit key_set = P3^0;    // 设置键
sbit key_up = P3^2;     // 增加值
sbit key_down = P3^3;   // 减少值

// 外设控制
sbit Buzzer = P1^3;     // 蜂鸣器
sbit LED = P1^4;        // 指示灯

// DS1302接口
sbit DS1302_RST = P1^0;  // 复位
sbit DS1302_SCLK = P1^1; // 时钟
sbit DS1302_IO = P1^2;   // 数据

// 数码管段码表（共阴极）
unsigned char code segCode[] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};  
unsigned char code segCodeDP[] = {0xBF, 0x86, 0xDB, 0xCF, 0xE6, 0xED, 0xFD, 0x87, 0xFF, 0xEF}; 

// 全局变量
unsigned char digit[4];        // 数码管显示缓存
unsigned char state = 0;       // 系统状态：0-初始 1-计时 2-暂停 3-完成
unsigned int timeCount = 0;    // 计时计数器(10ms为单位)
bit isSetting = 0;             // 设置模式标志
unsigned int cycleCount = 0;   // 周期计数器
bit ledState = 0;              // LED状态
bit buzzerState = 0;           // 蜂鸣器状态
unsigned int buzzerCount = 0;  // 蜂鸣器计数器
bit showRealTime = 0;          // 显示实时时间标志
unsigned int updateCount = 0;  // 更新计数器

// 数码管显示函数
void display() {
    P2 = 0x08;  // 第1位数码管
    PA = segCode[digit[0]];
    Delay(1);
    
    P2 = 0x04;  // 第2位数码管
    PA = segCode[digit[1]];
    Delay(1);
    
    P2 = 0x02;  // 第3位数码管(带小数点)
    PA = segCodeDP[digit[2]];
    Delay(1);
    
    P2 = 0x01;  // 第4位数码管
    PA = segCode[digit[3]];
    Delay(1);
}

// 定时器0初始化(10ms定时)
void timer0Init() {
    TMOD |= 0x01;       // 定时器0模式1
    TH0 = (65536 - 10000) / 256;  // 10ms初值
    TL0 = (65536 - 10000) % 256;
    ET0 = 1;            // 使能定时器中断
    EA = 1;             // 开总中断
    TR0 = 0;            // 初始停止定时器
}

// 按键扫描函数
unsigned char KeyScan() {
    static unsigned char key_cache = 0xFF;
    unsigned char key_value, key_return = 0;
    
    key_value = P3 & 0x0F;  // 读取低4位按键状态
    
    if(key_value != 0x0F) {  // 检测到按键按下
        Delay(10);           // 消抖
        if(key_value != 0x0F) {  // 确认按下
            key_cache = key_value;
            switch(key_value) {
                case 0x0E: key_return = 1; break;  // key_set
                case 0x0D: key_return = 2; break;  // key_start
                case 0x0B: key_return = 3; break;  // key_up
                case 0x07: key_return = 4; break;  // key_down
            }
        }
    }
    
    while((P3 & 0x0F) != 0x0F);  // 等待按键释放
    
    return key_return;
}

// 更新DS1302时间到数码管显示(HH.MM格式)
void UpdateDS1302TimeToDigit() {
    DS1302_ReadTime();		
    // 格式化到数码管显示
    digit[3] = DS1302_Time[3] / 10;     // 小时十位
    digit[2] = DS1302_Time[3] % 10;     // 小时个位
    digit[1] = DS1302_Time[4] / 10;   // 分钟十位
    digit[0] = DS1302_Time[4] % 10;   // 分钟个位
}

// 在LCD上显示DS1302时间(HH:MM:SS格式)
void ShowDS1302TimeOnLCD() { 
    DS1302_ReadTime();		
    // 显示到LCD
    LCD_SetCursor(1, 1);
    LCD_ShowString(1, 1, "DS1302 Time:");
    
    LCD_SetCursor(2, 1);
    LCD_ShowNum(2, 1, DS1302_Time[3], 2);     // 显示小时
    LCD_WriteChar(':');
    LCD_ShowNum(2, 4,  DS1302_Time[4], 2);   // 显示分钟
    LCD_WriteChar(':');
    LCD_ShowNum(2, 7,  DS1302_Time[5], 2);   // 显示秒
}

// 更新计时值到LCD显示，同时在右侧显示温度
void UpdateTimerDisplay() {
    unsigned int minutes = timeCount / 6000;  // 分钟
    unsigned int seconds = (timeCount % 6000) / 100;  // 秒
	  int temp = 25;
    //int temp = DS18B20_ReadTemp();  // 读取温度
    unsigned char tempInt = (unsigned char)temp;  // 温度整数部分
    //unsigned char tempDec = (unsigned char)((temp - tempInt) * 10);  // 温度小数部分（1位）
    
    LCD_SetCursor(1, 1);
    if (state == 1) {
        LCD_ShowString(1, 1, "Timing:    ");
    } else {
        LCD_ShowString(1, 1, "Stopped:   ");
    }
    // 在 Stopped/Timing 右侧显示温度
    LCD_SetCursor(1, 9);
    LCD_ShowNum(1, 9, tempInt, 2); 
    //LCD_WriteChar('.');
    //LCD_ShowNum(1, 12, tempDec, 1); 
    LCD_WriteChar('C');
    
    LCD_SetCursor(2, 1);
    LCD_ShowNum(2, 1, minutes, 2);  // 显示分钟
    LCD_WriteChar(':');
    LCD_ShowNum(2, 4, seconds, 2);  // 显示秒
}

// 设置时间函数
void SetTime() {
    unsigned char key = KeyScan();

    // 设置键(P3^0)：切换到DS1302时间显示模式
    if (key == 1) {
        showRealTime = !showRealTime;
        
        if (showRealTime) {
            TR0 = 0;  // 暂停计时
            ShowDS1302TimeOnLCD();  // 显示DS1302时间
            UpdateDS1302TimeToDigit();  // 更新数码管显示
        } else {
            UpdateTimerDisplay();  // 恢复计时显示（包含温度）
        }
    }

    // 计时键(P3^1)：控制计时状态
    if (key == 2 && !showRealTime) {
        static unsigned char pressCount = 0;
        pressCount++;
        
        switch (pressCount) {
            case 1:  // 开始计时
                state = 1;
                TR0 = 1;  // 启动定时器
                UpdateTimerDisplay();
                break;
                
            case 2:  // 暂停计时
                state = 2;
                TR0 = 0;  // 停止定时器
                UpdateTimerDisplay();
                break;
                
            case 3:  // 继续计时
                state = 1;
                TR0 = 1;  // 启动定时器
                UpdateTimerDisplay();
                break;
                
            case 4:  // 暂停计时
                state = 2;
                TR0 = 0;  // 停止定时器
                UpdateTimerDisplay();
                break;
                
            case 5:  // 重置计时
                state = 4;
                TR0 = 0;  // 停止定时器
                timeCount = 0;  // 清零计时
                pressCount = 0;  // 重置计数
                UpdateTimerDisplay();
                break;
        }
    }

    // 上键：增加计时值
    if (key == 3 && !TR0 && !showRealTime) {
        timeCount += 100;  // 增加1秒(100*10ms)
        if (timeCount > 9999) timeCount = 9999;  // 限制最大值
        UpdateTimerDisplay();
    }

    // 下键：减少计时值
    if (key == 4 && !TR0 && !showRealTime && timeCount >= 100) {
        timeCount -= 100;  // 减少1秒
        UpdateTimerDisplay();
    }
}

// 主函数
void main() {
    COM = 0x80;  // 初始化I/O控制寄存器
    
    timer0Init();  // 初始化定时器
    LCD_Init();    // 初始化LCD
	
    /*DS1302*/
    DS1302_Init(); // 初始化DS1302
    DS1302_SetTime();//写入时间
    /*DS1302*/
		
    LED = 0;       // 初始化LED
    Buzzer = 0;    // 初始化蜂鸣器
    
    // 初始化数码管显示
    digit[0] = digit[1] = digit[2] = digit[3] = 0;
    
    // 初始化LCD显示
    UpdateTimerDisplay();
    
    while (1) {
        SetTime();  // 处理按键输入
        
        // 实时更新显示
        if (showRealTime) {
            UpdateDS1302TimeToDigit();  // 更新数码管显示
            
            updateCount++;
            if (updateCount >= 100) {  // 约1秒更新一次LCD
                updateCount = 0;
                ShowDS1302TimeOnLCD();
            }
        } else {
            // 更新计时值到数码管
            digit[0] = timeCount % 10;
            digit[1] = (timeCount / 10) % 10;
            digit[2] = (timeCount / 100) % 10;
            digit[3] = (timeCount / 1000) % 10;
        }
        
        display();  // 数码管动态扫描显示
    }
}

// 定时器0中断服务函数(10ms)
void timer0() interrupt 1 {
    TH0 = (65536 - 10000) / 256;  // 重新加载初值
    TL0 = (65536 - 10000) % 256;
    
    if (!showRealTime) {  // 非实时时间显示模式
        timeCount++;
        if (timeCount >= 9999) {  // 计时结束
            timeCount = 0;
            state = 3;  // 完成状态
            TR0 = 0;    // 停止定时器
        }
    }

    // 周期控制（用于LED和蜂鸣器）
    if (state == 1 && !showRealTime) {  // 计时状态
        cycleCount++;

        if (cycleCount >= 500) {  // 5秒周期
            cycleCount = 0;
            buzzerCount = 0;
            LED = 1;           // 点亮LED
            buzzerState = 1;   // 开启蜂鸣器
        }

        if (cycleCount < 100) {  // 前1秒
            buzzerCount++;
            if (buzzerCount % 2 == 0) {  // 500Hz频率
                buzzerState = !buzzerState;  // 蜂鸣器切换状态
            }
        } else {
            buzzerState = 0;  // 关闭蜂鸣器
            LED = 0;          // 关闭LED
        }
    } else {
        cycleCount = 0;
        buzzerState = 0;
        LED = 0;
    }

    Buzzer = buzzerState;  // 更新蜂鸣器状态
}