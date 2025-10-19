#if !defined(__APP_BLUETOOTH_H__)
#define __APP_BLUETOOTH_H__

#include "app_message.h"
#include "app_serial.h"

int app_bluetooth_setConnectionType(SerialDevice *serial_device);

int app_bluetooth_status(SerialDevice *serial_device);
//波特率
int app_bluetooth_setBaudRate(SerialDevice *serial_device, SerialBaudRate baud_rate);
//复位
int app_bluetooth_reset(SerialDevice *serial_device);
int app_bluetooth_setNetID(SerialDevice *serial_device, char *net_id);
int app_bluetooth_setMAddr(SerialDevice *serial_device, char *m_addr);
//读前处理函数
int app_bluetooth_postRead(Device *device, void *ptr, int *len);
//写前处理函数
int app_bluetooth_preWrite(Device *device, void *ptr, int *len);

#endif // __APP_BLUETOOTH_H__
