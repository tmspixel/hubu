#include "PASSWORD_Driver.h"

// 用来计算临时密码的hash code
// 将字符串s转换成int32_t数值类型
// 密码格式：TmsDoorLock001+8位时间戳
int32_t hash_code(char *s)
{
    int32_t h = 0;
    int i = 0;
    while (i < 19 + 8)
    {
        h = (h << 5) - h + ((uint8_t)s[i] | 0);
        i++;
    }
    return h;
}

// 校验临时密码是否正确
uint8_t PASSWORD_ValidateTempPassword(uint32_t input_password)
{
    // 获取当前时间
    time_t now;
    time(&now);
    // now是unix时间戳，以秒为单位
    // 转成以分钟为单位的时间戳
    uint64_t now_in_minutes = now / 60;

    // length of 2**64 - 1, +1 for nul.
    char buff[21];

    // 校验过去20分钟
    for (int k = 0; k < 20; k++)
    {
        // copy to buffer
        sprintf(buff, "%" PRIu64, now_in_minutes - k);

        printf("buff: %s\r\n", buff);

        char *serial_number = "tmsdoorLock001";

        // 用于计算临时密码的key=serial_number+now_in_minutes
        char key[27] = {0};

        // 拷贝序列号
        for (int i = 0; i < 19; i++)
        {
            key[i] = serial_number[i];
        }

        // 拷贝now_in_minutes
        for (int j = 19; j < 27; j++)
        {
            key[j] = buff[j - 19];
        }

        // 根据"序列号+时间戳"计算出一个i32的数值
        int32_t code = hash_code(key);
        // 对100_0000求余，得到6位数字
        int32_t temp_password = ((code % 1000000) + 1000000) % 1000000;

        printf("calculated temp_password: %ld\r\n", temp_password);

        if (temp_password == input_password)
        {
            return 1;
        }
    }

    return 0;
}
