#include "App_Low_Power.h"

void App_Enter_Low_Power(void)
{
	//外设芯片进入低功耗
	Int_AT6558R_Enter_Low_Power();
	Int_QS100_Enter_Low_Power();
	RTC_TimeTypeDef rtc_time
	RTC_AlarmTypeDef alarm
   
    // 获取当前RTC时间
	HAL_RTC_GetTime(&hrtc,&rtc_time,RTC_FORMAT_BIN);
   
   // 设置20秒后的闹钟时间
	alarm.AlarmTime.Hours=rtc_time.Hours;
	alarm.AlarmTime.Minutes = rtc_time.Minutes;
	alarm.AlarmTime.Seconds = rtc_time.Seconds + 20;
   
	//配置RTC闹钟
   //配置了RTC在20秒后产生闹钟事件，该事件会触发STM32从待机模式中唤醒。
	HAL_RTC_SetAlarm(&hrtc, &alarm, RTC_FORMAT_BIN);

	__HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU); // 唤醒标志位 不清楚无法下次唤醒，在调用进入唤醒模式时该位置1不手动清0下次进入唤醒时默认唤醒而无法执行唤醒
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB); // 待机标志位 不清除无法进入待机，在调用进入待机模式时该位置1不手动清0下次进入待机时默认待机而无法执行待机
    
   // 延时确保前面操作完成
    HAL_Delay(100);
     // 进入待机模式
    HAL_PWR_EnterSTANDBYMode();
}

void App_Exit_Low_Power(void)
{
	    // 外设芯片退出低功耗

    Int_AT6558R_Exit_Low_Power();
    Int_QS100_Exit_Low_Power();
    debug_println("退出低功耗");

}