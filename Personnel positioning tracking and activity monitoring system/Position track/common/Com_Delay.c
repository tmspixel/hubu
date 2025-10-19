#include "Com_Delay.h"
void Com_Delay_us(uint16_t us)
{
	//主频72Mhz运行一次需要1/72us
	uint32_t tmp=(us*72)/9; 
	while (tmp--) //耗时代码、运行一次需要主频9次 怎么测主频次数假设5次6次7次直到计时精准
    {
        __NOP();
    }
}

void Com_Delay_ms(uint16_t ms)
{
	HAL_Delay(ms);

}

void Com_Delay_s(uint16_t s)
{
	while(s--)
	{
		HAL_Delay(1000);
	}
}
