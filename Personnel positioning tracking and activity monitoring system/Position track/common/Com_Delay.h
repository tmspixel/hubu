#ifndef __COM_DELAY_H
#define __COM_DELAY_H
#include "main.h"
#include "time.h"
#include "stdio.h"
#include "Com_Debug.h"
void Com_Delay_us(uint16_t us);

void Com_Delay_ms(uint16_t ms);

void Com_Delay_s(uint16_t s);

// 函数运行 判断运行结果是否成功
typedef enum
{
    COMMON_OK,
    COMMON_ERROR,
} CommonStatus;


#endif
