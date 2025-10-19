#ifndef __AT6558R_H
#define __AT6558R_H

#include "Com_Debug.h"
#include "usart.h"
#include "Com_Delay.h"
#define GPS_BUFF_MAX_LEN 512
#define GPS_FULL_BUFF_MAX_LEN 1024
void Int_AT6558R_Init(void);

void Int_AT6558R_Read_GPS(void);
void Int_AT6558R_Enter_Low_Power(void);

void Int_AT6558R_Exit_Low_Power(void);
#endif
