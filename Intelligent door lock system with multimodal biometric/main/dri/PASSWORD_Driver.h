#pragma once

#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "stdint.h"
#include <stdio.h>
#include "inttypes.h"

// 校验临时密码是否正确
uint8_t PASSWORD_ValidateTempPassword(uint32_t input_password);
