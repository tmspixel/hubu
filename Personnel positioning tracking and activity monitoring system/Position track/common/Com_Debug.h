#ifndef __COM_DEBUG__
#define __COM_DEBUG__

#include "usart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
/* 开发调试的过程中  保留打印输出  一旦项目上线 开关 关闭掉所有的串口输出 */
//#define DEBUG_ENABLE
void Com_Debug_Init(void);

#ifndef DEBUG_ENABLE
#define debug_printf(format, ...) printf(format, ...)
#define debug_println(format, ...) printf(format, ...)

#else
#define FILE__NAME
#define __FILE__NAME__
#define debug_printf(format, ...) 
#define debug_println(format, ...)

#endif

#endif

