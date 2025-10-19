#ifndef __QS100_H
#define __QS100_H

#include "usart.h"
#include "Com_Debug.h"
#include "Com_Delay.h"
#define HTTP_SERVER_IP "112.125.89.8"  //云服务器的ip
#define HTTP_SERVER_PORT 42313    //云服务器的端口号
void In_QS100_Init(void);

CommonStatus Int_QS100_SendData(uint8_t *pData,uint16_t len);

void Int_QS100_Enter_Low_Power(void);
void Int_QS100_Exit_Low_Power(void);
#endif
