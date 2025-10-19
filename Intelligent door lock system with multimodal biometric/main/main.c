#include "Utils.h"
#include "dri/AUDIO_Driver.h"
#include "dri/BT_Driver.h"
#include "dri/FINGER_Driver.h"
#include "dri/KEYBORAD_Driver.h"
#include "dri/LED_Driver.h"
#include "dri/MOTOR_Driver.h"
#include "dri/OTA_Driver.h"
#include "dri/PASSWORD_Driver.h"
#include "dri/WIFI_Driver.h"
#include "driver/gpio.h"
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "freertos/idf_additions.h"
#include "nvs_flash.h"

// 按键输入的次数
static uint8_t anjian_count = 0;
// 保存输入的按键值
static uint8_t anjian_array[6] = {0};
// 是否要录入指纹
uint8_t is_enroll_flag = 0;
// 是否有手指放在指纹模块上面
static uint8_t is_finger_on = 0;
//是否要进行OTA
static uint8_t is_ota_flag = 0;
//创建一个队列句柄
static QueueHandle_t gpio_event_queue = NULL;

// 当回调函数执行时，参数 arg 是产生中断的 GPIO 引脚号。
// `IRAM_ATTR`宏定义表示回调函数在内存的某个特定位置
static void IRAM_ATTR gpio_isr_handler(void *arg) {
  // arg中保存了触发中断的GPIO引脚号
  uint32_t gpio_num = (uint32_t)arg;
  // 当由手指按在指纹模块上时，要么是验证指纹，要么是录入指纹
  // 都需要禁用所有外部中断
  if (gpio_num == FINGER_TOUCH_INT) {
    gpio_isr_handler_remove(FINGER_TOUCH_INT);
    gpio_isr_handler_remove(KEYBOARD_INT);//避免多次触发中断因为指纹中断引脚在指纹模块检测到手指会多次触发故而先移除
    is_finger_on = 1;                                   
  }
  //将 GPIO 引脚号添加到 gpio_event_queue 队列中。
  // 在将gpio_num发送到队列时，需要屏蔽中断 ，因为我要保证该过程一定成功不能被中断所影响
  xQueueSendFromISR(gpio_event_queue, &gpio_num, NULL);
  // 为什么不直接在中断处理函数中读取按键值呢？因为读取按键值需要i2c通信可能需要一定时间，如果通信出现问题整个单片机就跑飞了
}

//录入指纹的rtos任务
static void enroll_finger_task(void *arg) {
  while (1) {
    // 当进入录入指纹流程时
    // 连续按下3次M键，则is_enroll_flag置为1
    if (is_enroll_flag) {
      AUDIO_Play(80); // 请放置手指的语音
      // 轮询直到有手指按在指纹模块上is_finger_on置为1跳出循环
      while (!is_finger_on) {
        DelayMs(10);
      }
      // 获取已经存储的模板数量
      uint8_t templates_count = FINGER_GetTemplatesNumber();
      //录入指纹
      FINGER_Enroll(templates_count + 1);

      // 清除标志位
      is_enroll_flag = 0;
      is_finger_on = 0;
      FINGER_Cancel();
      while (FINGER_Sleep() == 1)
        ;
      //重新将中断服务程序与中断引脚绑定
      gpio_isr_handler_add(KEYBOARD_INT, gpio_isr_handler,
                           (void *)KEYBOARD_INT);
      gpio_isr_handler_add(FINGER_TOUCH_INT, gpio_isr_handler,
                           (void *)FINGER_TOUCH_INT);
    }
    DelayMs(200);
  }
}
// 识别指纹的rtos任务
static void identify_finger_task(void *arg) {
  while(1) {
    //确保该过程是在验证指纹而不是录入指纹
    //识别指纹置1,录入指纹置0时才进入
    if (!is_enroll_flag && is_finger_on) {  
      if (FINGER_Identify() == 0) {
        
        AUDIO_Play(85);
        MOTOR_OpenLock();
        printf("指纹识别成功.\r\n");

      } else {

        AUDIO_Play(86);
        printf("指纹识别失败.\r\n");

      }
      //清除标志位
      is_finger_on = 0;
      // 指纹模块先睡眠，然后再将指纹中断添加回来。
      FINGER_Cancel();
      while (FINGER_Sleep() == 1);
      //重新将中断服务程序与中断引脚绑定
      gpio_isr_handler_add(KEYBOARD_INT, gpio_isr_handler,(void *)KEYBOARD_INT);
      gpio_isr_handler_add(FINGER_TOUCH_INT, gpio_isr_handle,(void *)FINGER_TOUCH_INT);
    }

    DelayMs(100);
  }
}

// 处理gpio中断的rtos任务
static void process_isr(void *arg) {
  uint32_t gpio_num;
  while (1)
  {
    // 如果队列中有 GPIO 中断事件，将 GPIO 引脚号存储到 gpio_num 变量中。
    if (xQueueReceive(gpio_event_queue, &gpio_num, portMAX_DELAY)) 
    {

      // 如果产生中断的GPIO引脚号是 GPIO_NUM_0，也就是键盘中断引脚。
      if (gpio_num == KEYBOARD_INT) {
        // 读取按键值。
        uint8_t key_num = KEYBOARD_ReadKey();
        printf("press key: %d\r\n", key_num);

        if (key_num == 'M')
          LED_Light(11);
        else if (key_num == '#')
          LED_Light(10);
        else
          LED_Light(key_num);

        // 将按键值保存到数组中
        anjian_array[anjian_count++] = key_num;

        // 连续按下3次M，进入录指纹流程
        if (anjian_count >= 3 && anjian_array[anjian_count - 1] == 'M' &&
            anjian_array[anjian_count - 2] == 'M' &&
            anjian_array[anjian_count - 3] == 'M') {
          //按键相关的变量清0
          anjian_count = 0;
          memset(anjian_array, 0, 6);
          //置1等待录入指纹
          is_enroll_flag = 1;
        }

        // 连续按下3次#，进入OTA流程
        if (anjian_count >= 3 && anjian_array[anjian_count - 1] == '#' &&
            anjian_array[anjian_count - 2] == '#' &&
            anjian_array[anjian_count - 3] == '#') {
          //按键相关的变量清0
          anjian_count = 0;
          memset(panjian_array, 0, 6);
          //置1等待OTA
          is_ota_flag = 1;
        }

        // 和flash中存储的密码进行比对
        if(password_count == 6)
        {
          nvs_handle password_nvs_handle;
          nvs_open("namespace",NVS_READWRITE,&password_handle);
          size_t length=7;
          char password_in_flash[7]={0};
          //从flash读取的存储的密码
          nvs_get_str(password_handle,"password",password_in_flash,&length);
          for(int i=0;i<6;i++)
          {
            if(password_array[i]-'0'==password_in_flash[i]-'0') continue;
            else break;
          }
          if(i==6)
          {
            password_count=0;
            memset(password_array,0,6);
            MOTOR_OpenLock();
          }
        }
          if (i < 6) {     
            //临时密码是随机的和flash中存储的密码肯定不同
            // 校验是否为临时密码
            uint32_t pwd = password_array[0] * 100000 +
                           password_array[1] * 10000 +
                           password_array[2] * 1000 + password_array[3] * 100 +
                           password_array[4] * 10 + password_array[5];
            if (PASSWORD_ValidateTempPassword(pwd)) {
              MOTOR_OpenLock();
            }
          }
          password_count = 0;
          memset(password_array, 0, 6);
        }
    }
  }
  vTaskDelay(10 / portTICK_PERIOD_MS);
}


void ota_rtos_task(void *args) {
  while (1) {
    if (is_ota_flag) {
      is_ota_flag = 0;
      OTA_Start();
    }
    DelayMs(5000);
  }
}

void app_main(void) {
  KEYBOARD_Init();
  MOTOR_Init();
  AUDIO_Init();
  LED_Init();
  FINGER_Init();

  FINGER_GetSerialNumber();
  FINGER_GetTemplatesNumber();
  FINGER_SetSecurityLevelAsZero();
  FINGER_Cancel();
  while (FINGER_Sleep() == 1);

  // 初始化nvs flash   
  esp_err_t ret;
  // Initialize NVS.
  // 初始化esp32自带的flash
  ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
      ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  BT_Init();
  WIFI_Init();

  // 创建一个队列，用来保存中断事件。
  gpio_event_queue = xQueueCreate(10, sizeof(uint32_t));

  // 启用中断
  gpio_install_isr_service(0);

  // 来自 GPIO_NUM_0 也就是 KEYBOARD_INT 的中断触发的回调函数是gpio_isr_handler 。
  // 将KEYBOARD_INT的中断处理逻辑代理给gpio_isr_handler
  // 当KEYBOARD_INT产生中断，将触发gpio_isr_handler的执行
  gpio_isr_handler_add(KEYBOARD_INT, gpio_isr_handler, (void *)KEYBOARD_INT);//KEYBOARD_INT将引脚号作为参数传入gpio_isr_handler
  //来自 GPIO_NUM_0 也就是 FINGER_TOUCH_INT 的中断触发的回调函数是gpio_isr_handler
  gpio_isr_handler_add(FINGER_TOUCH_INT, gpio_isr_handler,(void *)FINGER_TOUCH_INT);
  // 将 process_isr 注册为一个 RTOS 任务。
  xTaskCreate(process_isr, "process_isr", 2048, NULL, 10, NULL);
  //录入指纹任务
  xTaskCreate(enroll_finger_task, "enroll_finger", 2048, NULL, 10, NULL);
  //识别指纹任务
  xTaskCreate(identify_finger_task, "identify_finger_task", 2048, NULL, 10, NULL);
  //OTA任务
  xTaskCreate(ota_rtos_task, "ota", 8192, NULL, 10, NULL);
}
