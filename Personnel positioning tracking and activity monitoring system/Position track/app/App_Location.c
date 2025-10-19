#include "App_Location.h"
typedef struct
{
    // 唯一标识符 => 开发板主控芯片stm32ID
    uint8_t uuid[33];

    // GPS定位信息
    double lon;        // 经度
    uint8_t lonDir[2]; // 经度方向
    double lat;        // 维度
    uint8_t latDir[2]; // 维度方向

    // 定位时间
    uint8_t dateTime[21]; // 2025-01-21 12:26:30

    // 计步信息
    uint32_t stepCount;

    // 最终整理发送的数据
    uint8_t data[512];
    int16_t dataLen;
} Upload_Struct;
Upload_Struct upload_data;
void Com_UTC_to_Bj_Time(uint8_t *UTC_Time, uint8_t *Bj_Time)
{
    struct tm utc;
    uint32_t year, month, day, hour, minute, second;
    sscanf((char *)UTC_Time, "%d-%d-%d %d:%d:%d",
           &year,
           &month,
           &day,
           &hour,
           &minute,
           &second);

    utc.tm_year = year - 1900;
    utc.tm_mon = month - 1;
    utc.tm_mday = day;
    utc.tm_hour = hour;
    utc.tm_min = minute;
    utc.tm_sec = second;

    // 对时间戳进行处理
    time_t time_stamp = mktime(&utc);
    
    time_stamp += 8 * 3600;
    debug_println("UTC时间戳：%ld", time_stamp);

    struct tm *local_time = localtime(&time_stamp);
    sprintf((char *)Bj_Time, "%04d-%02d-%02d %02d:%02d:%02d", local_time->tm_year + 1900, local_time->tm_mon + 1, local_time->tm_mday, local_time->tm_hour, local_time->tm_min, local_time->tm_sec);

    debug_println("北京时间：%s", Bj_Time);
}
void App_Location_Get_GPS_Data(void)
{
	//使用AT6558R获取定位数据
	Int_AT6558R_Init();
	//死循环=>一直等待获取有效的gps信息
	char *gnrmcStart = NULL;
	while (1)
    {
		Int_AT6558R_Read_GPS();
		if(gps_full_buff_len>0)
		{
			// 读取到当前的一次数据
            /**
               核心定位数据RMC 时间,有效,维度,维度方向,经度,经度方向,速度,航向,日期....
               $GNRMC,013050.000,A,3106.67898,N,12113.52954,E,5.19,77.74,160125,,,A,V*31
           */
			uint8_t tmp=0;
			gnrmcStart = strstr((char *)gps_full_buff, "$GNRMC");

			sscanf(gnrmcStart, "%*[^AV]%c", &tmp);
			if (tmp == 'A')
            {
                // 获取到了有效的定位数据
                debug_println("获取到有效的定位数据");
                break;
            }
			else
            {
                // 获取到无效的定位数据
                debug_println("获取到无效的定位数据");
            }
		}
	}
    //获取有效的定位数据
	char time[7]; //时间
    char date[7]; //日期
    double lat, lon;  //具体纬度  经度
    uint8_t lat_dir, lon_dir;  //纬度方向  经度方向
	
    sscanf(gnrmcStart, "$GNRMC,%6c%*6c,%lf,%c,%lf,%c,%*f,%*f,%6c",
           time, &lat, (char *)&lat_dir, &lon, (char *)&lon_dir, date);//*代表读取但不存储
	 
    debug_println("time:%s,lat:%lf,lat_dir:%c,lon:%lf,lon_dir:%c,data:%s", time, lat, lat_dir, lon, lon_dir, date);
	 //数据格式转换
	sprintf((char*)upload_data.dateTime,"20%c%c-%c%c-%c%c %c%c:%c%c:%c%c",
		date[4],date[5],date[2],date[3],date[0],date[1],
	    time[0],time[1],time[2],time[3],time[4],time[5]);
    // 将0时区的时间转换为北京时间
    Com_UTC_to_Bj_Time(upload_data.dateTime, upload_data.dateTime);

    // 转换经纬度

    upload_data.lat = (uint8_t)(lat / 100) + (lat - ((uint8_t)(lat / 100)) * 100) / 60;
    upload_data.lon = (uint8_t)(lon / 100) + (lon - ((uint8_t)(lon / 100)) * 100) / 60;

    upload_data.latDir[0] = lat_dir;
    upload_data.lonDir[0] = lon_dir;

    debug_println("datetime:%s,lat:%lf,lon:%lf,latDir:%c,lonDir:%c", upload_data.dateTime, upload_data.lat, upload_data.lon, upload_data.latDir[0], upload_data.lonDir[0]);
}

void App_Location_Get_Step_Count(void)
{
	//1。初始化芯片
	In_DS3553_Init();
	//2.读取运动步数
	uint32_t *step;
	Int_DS3553_Get_Step(step);
	upload_data.stepCount = step;
	debug_println("step:%d", upload_data.stepCount);
	
}

void App_Location_Data_to_JSON(void)
{
    // 添加UUID
    sprintf((char *)upload_data.uuid, "%08X%08X%08X", HAL_GetUIDw2(), HAL_GetUIDw1(), HAL_GetUIDw0());


    // 1. 创建cjson结构体对象
    cJSON *json = cJSON_CreateObject();

    // 2. 添加结构体数据到JSON对象中
    cJSON_AddStringToObject(json, "uuid", (char *)upload_data.uuid);
    cJSON_AddNumberToObject(json, "lat", upload_data.lat);
    cJSON_AddNumberToObject(json, "lon", upload_data.lon);
    cJSON_AddStringToObject(json, "latDir", (char *)upload_data.latDir);
    cJSON_AddStringToObject(json, "lonDir", (char *)upload_data.lonDir);
    cJSON_AddStringToObject(json, "dateTime", (char *)upload_data.dateTime);
    cJSON_AddNumberToObject(json, "stepCount", upload_data.stepCount);

    // 3. 将JSON对象转换为JSON字符串

    char *json_str = cJSON_PrintUnformatted(json);
    upload_data.dataLen = strlen(json_str);
    memcpy(upload_data.data, (uint8_t *)json_str, upload_data.dataLen);
    debug_println("json_str:%s", upload_data.data);

    // 4. 释放堆内存 => C语言特色 用户自己管理堆内存
    cJSON_Delete(json);
    // 5. 清除常量池中的字符串
    cJSON_free(json_str);
}

void App_Location_Send_Data(void)
{
	//1.优先使用qs100发送数据成功返回失败使用lora发送数据
	In_QS100_Init();
	CommonStatus cs=Int_QS100_SendData(upload_data.data,upload_data.dataLen);
	//判断qs100发送数据是否成功
	cs = COMMON_ERROR;
	if(cs == COMMON_ERROR)
	{
		debug_println("IOT发送数据成功");
	}
	else
	{
		debug_println("IOT发送数据失败");
		//2.使用lora发送数据
		Int_LoRa_Init();
		// LoRa一次通信能够传输的字符串长度有限因为pdata为8位 => 需要进行分片处理
		//如果数据长度大于255进行分批发送
		uint8_t tmp;
		while(upload_data.dataLen > 255)
		{
			Int_LoRa_Send_Data(upload_data.data[tmp*255],255);	
            tmp++;
			upload_data.dataLen -= 255;		
		}//每次发送255个数据，当数据不足255跳出循环
		//发送最后一次剩余的数据
	    Int_LoRa_Send_Data(&(upload_data.data[tmp * 255]), upload_data.dataLen);
	}	
}