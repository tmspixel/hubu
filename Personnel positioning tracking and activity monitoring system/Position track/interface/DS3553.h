#ifndef __DS3553_H
#define __DS3553_H 

#include "i2c.h"
#include "Com_Delay.h"
#include "Com_Debug.h"
//i2c从设备地址
#define DS3553_ADDR 0x27
//i2c从设备地址+读写指令
#define DS3553_ADDR_W 0x4E
#define DS3553_ADDR_R 0x4F
//寄存器的地址

#define DS3553_REG_CHIP_ID    0X01
#define DS3553_REG_USER_SET   0XC3
#define DS3553_REG_STEP_CNT_L 0XC4
#define DS3553_REG_STEP_CNT_M 0XC5
#define DS3553_REG_STEP_CNT_H 0XC6

//片选线控制‘
#define DS3553_CS_H (HAL_GPIO_WritePin(DS3553_CS_GPIO_Port,DS3553_CS_Pin,GPIO_PIN_SET))
#define DS3553_CS_L (HAL_GPIO_WritePin(DS3553_CS_GPIO_Port,DS3553_CS_Pin,GPIO_PIN_RESET))

void In_DS3553_Init(void);
void Int_DS3553_Get_Step(uint32_t* step);

#endif
