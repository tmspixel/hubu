#include "app/app_mqtt.h"
#include <assert.h>
#include <string.h>
#include <unistd.h>


static int receive_flag = 0;

int recvCallback(char* str, int len) {
    receive_flag = 1;
    assert(memcmp(str, "Hello world!", len) == 0);
    return 0;
}

int main(void) 
{
    app_mqtt_init();

    app_mqtt_registerRecvCallback(recvCallback);//注册回调函数不是调用函数

    app_mqtt_send("Hello world!", 12);

    sleep(1);

    assert(receive_flag == 1);

    app_mqtt_close();
    return 0;
}

//一旦发送数据会调用app_mqtt_messageArrived函数，在此函数又实现了
//recv_callback((char *)message->payload, message->payloadlen);