#ifndef __APP_LOCATION_H
#define __APP_LOCATION_H

#include "AT6558R.h"
#include "DS3553.h"
#include "QS100.h"
#include "lora.h"
#include "cJSON.h"
void App_Location_Get_GPS_Data(void);

void App_Location_Get_Step_Count(void);
void App_Location_Data_to_JSON(void);

void App_Location_Send_Data(void);

#endif