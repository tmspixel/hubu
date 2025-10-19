#pragma once
//指纹中断引脚号
#define FINGER_TOUCH_INT 10
#include <stdint.h>

// 初始化指纹模块
void FINGER_Init(void);

// 获取指纹唯一的序列号
void FINGER_GetSerialNumber(void);

// 获取模板数量
uint8_t FINGER_GetTemplatesNumber(void);

// 指纹休眠指令
uint8_t FINGER_Sleep(void);


/* 取消指令
 *  - 取消验证指纹操作
 *  - 取消录入指纹操作
 */
void FINGER_Cancel(void);
// 获取指纹图像指令
// 见文档 3.3.1.1 验证用获取图像PS_GetImage
uint8_t FINGER_GetImage(void);
void FINGER_SetSecurityLevelAsZero(void);
// 录入指纹
// PageID表示要将指纹存储到指纹模块flash的哪一页
uint8_t FINGER_Enroll(uint8_t PageID);
// 验证指纹
uint8_t FINGER_Identify(void);