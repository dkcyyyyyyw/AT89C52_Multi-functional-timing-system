#include <REGX52.H>

sbit DS1302_IO = P1^6;
sbit DS1302_CE = P1^5;
sbit DS1302_SCLK = P1^7;

#define DS1302_SECOND      0X80//秒数，写入
#define DS1302_MINUTE      0X82//分钟，写入
#define DS1302_HOUR        0X84//小时，写入
#define DS1302_DATE        0X86//  日，写入
#define DS1302_MONTH       0X88//  月，写入
#define DS1302_DAY         0X8A//星期，写入
#define DS1302_YEAR        0X8C//  年，写入
#define DS1302_WP          0X8E//关闭写保护，写入

char DS1302_Time[] = {25,6,11,16,35,00,4};//年、月、日、小时、分钟、秒钟、星期

//由于DS1302读出的是BCD码所以需要将他转为十进制码才能正常显示

/**
  * @brief DS1302控制端初始化
  * @param 无
  * @retval 无
  */
void DS1302_Init(void)
{
	DS1302_CE = 0;
	DS1302_SCLK = 0;
}

/**
  * @brief DS1302写入时间或日期数据  
  * @param Command，DS1302写入功能，定义写入的是那个时间或者日期，从低位到高位
  * @param Data，时间或日期数据写入
  * @retval 无
  */

void DS1302_WriteByte(unsigned char Command,Data)
{
	unsigned char i;
	DS1302_CE = 1;
	
	for(i=0;i<8;i++)
	{
		DS1302_IO = Command & (0X01 << i);
		DS1302_SCLK = 1;//一共八个上升沿，设置功能，一个上升沿对应一个功能的设置，从低位到高位
		DS1302_SCLK = 0;
	}
	
	for(i=0;i<8;i++)
	{
		DS1302_IO = Data & (0X01 << i);
		DS1302_SCLK = 1;//一共八个上升沿，共八个字节，写入8位数据，一个上升沿对应一位数据，从低位到高位
		DS1302_SCLK = 0;
	}
	
	DS1302_CE = 0;
}


/**
  * @brief DS1302时间、日期数据读出
  * @param Command，DS1302读出功能，定义读出的是那个时间或者日期，从低位到高位
  * @retval Data，读出的一个时间或日期的数据
  */
unsigned char DS1302_ReadByte(unsigned char Command)
{
	unsigned char i,Data = 0X00;//赋初值后方便接收数据
	Command |= 0X01;//读出最低位肯定为1，刚好和写入的相与后就是读出
	DS1302_CE = 1;
	
	for(i=0;i<8;i++)
	{
		DS1302_IO = Command & (0X01 << i);
		DS1302_SCLK = 0;
		DS1302_SCLK = 1;//一共八个上升沿，设置功能，一个上升沿对应一个功能的设置，从低位到高位，由于是下降沿读出数据，所以这里0和1掉过来了
	}
	
	for(i=0;i<8;i++)
	{
		DS1302_SCLK = 1;//由八个下降沿控制接收数据，共八个字节，每一个下降沿对应一个数据，从低位到高位
		DS1302_SCLK = 0;
		
		if(DS1302_IO)
		{
			Data |= (0x01<<i);
		}
	}
	DS1302_CE = 0;
	DS1302_IO = 0;
	return Data;
}


/**
  * @brief DS1302统一数据写入，对应 年、月、日、小时、分钟、秒钟、星期
  * @param 无
  * @retval无
  */
void DS1302_SetTime(void)
{
	DS1302_WriteByte(DS1302_WP , 0x00);//如果读出时间为一个大于59并且不动的数，则芯片有可能是处于写保护状态，在这里加上这一句即可解除芯片写保护，关闭写保护
	
	DS1302_WriteByte(DS1302_YEAR , DS1302_Time[0]/10*16+DS1302_Time[0]%10);//年
	
	DS1302_WriteByte(DS1302_MONTH , DS1302_Time[1]/10*16+DS1302_Time[1]%10);//月
	
	DS1302_WriteByte(DS1302_DATE , DS1302_Time[2]/10*16+DS1302_Time[2]%10);//日
	
	DS1302_WriteByte(DS1302_HOUR , DS1302_Time[3]/10*16+DS1302_Time[3]%10);//小时
	
	DS1302_WriteByte(DS1302_MINUTE , DS1302_Time[4]/10*16+DS1302_Time[4]%10);//分钟
	
	DS1302_WriteByte(DS1302_SECOND , DS1302_Time[5]/10*16+DS1302_Time[5]%10);//秒钟   //Second/10为取它的高位，Second%10取低位，然后相加，将十进制码转为BCD码，这一段只能转换两位的BCD码
	
	DS1302_WriteByte(DS1302_DAY , DS1302_Time[6]/10*16+DS1302_Time[6]%10);//星期
	
	DS1302_WriteByte(DS1302_WP , 0x80);//打开写保护
	
}
/**
  * @brief DS1302统一数据读出，对应 年、月、日、小时、分钟、秒钟、星期
  * @param 无
  * @retval 无
  */
void DS1302_ReadTime(void)
{
	unsigned char Temp;
	
	Temp = DS1302_ReadByte(DS1302_YEAR);
	DS1302_Time[0] = Temp/16*10+Temp%16;
	
	Temp = DS1302_ReadByte(DS1302_MONTH);
	DS1302_Time[1] = Temp/16*10+Temp%16;
	
	Temp = DS1302_ReadByte(DS1302_DATE);
	DS1302_Time[2] = Temp/16*10+Temp%16;
	
	Temp = DS1302_ReadByte(DS1302_HOUR);
	DS1302_Time[3] = Temp/16*10+Temp%16;
	
	Temp = DS1302_ReadByte(DS1302_MINUTE);
	DS1302_Time[4] = Temp/16*10+Temp%16;
	
	Temp = DS1302_ReadByte(DS1302_SECOND);
	DS1302_Time[5] = Temp/16*10+Temp%16;//Second/16为取它的高位，Second%16取低位，然后相加，将BCD码转为十进制码，这一段只能转换两位的十进制码
	
	Temp = DS1302_ReadByte(DS1302_DAY);
	DS1302_Time[6] = Temp/16*10+Temp%16;
	
}
