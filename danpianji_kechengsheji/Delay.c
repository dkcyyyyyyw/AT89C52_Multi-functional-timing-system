#include <intrins.h>
void Delay(unsigned int xms)
{
	unsigned char i, j;
	while(xms--)
	{
		i = 2;
		j = 239;
		do
		{
			while (--j);
		} while (--i);
	}
}

void Delay_us(unsigned int xus)
{
	while(xus--)
		_nop_();
}