#include "QS100.h"

#define IOT_BUFF_MAX_LEN 128
uint8_t iot_buff[IOT_BUFF_MAX_LEN];
uint16_t iot_buff_len;


#define IOT__FULL_BUFF_MAX_LEN 256
uint8_t iot_full_buff[IOT_BUFF_MAX_LEN];
uint16_t iot_full_buff_len;

#define SEQUENCE 1 //是否需要确认的数据包的发送状态。这是拼接指令时需要通过sprintf传入
void In_QS100_Wkup(void)
{
    HAL_GPIO_WritePin(NB_WKUP_GPIO_Port,NB_WKUP_Pin,GPIO_PIN_SET);
	HAL_Delay(5);
	HAL_GPIO_WritePin(NB_WKUP_GPIO_Port,NB_WKUP_Pin,GPIO_PIN_RESET);
	HAL_Delay(5);
}

void Int_QS100_Reset(void)
{
     //1.发送一条命令
	uint8_t *cmd="AT+RB\r\n";
	HAL_UART_Transmit(&huart1,cmd,strlen((char*)cmd),1000);//strlen((char*)cmd)代表传递多个字节
	//2.处理接收数据
	//AT+RB不会回复标志位ok或者error 等待满3s==>打印接收到的全部消息 => 中间会有多次idle信号
	HAL_UART_Receive(&huart3,iot_buff,IOT_BUFF_MAX_LEN,5000);
	iot_buff_len=strlen((char*)iot_buff);
	if(iot_buff>0)
	{
	    debug_println("%s", iot_buff);
		debug_println("IOT芯片初始化完成");
		iot_buff_len=0;
		memset(iot_buff,0,IOT_BUFF_MAX_LEN);
	}
}
void Int_QS100_Send_Cmd(uint8_t *cmd)
{
	HAL_UART_Transmit(&huart3,cmd,IOT_BUFF_MAX_LEN,1000);
	//每次需要重新接收数据的时候清除缓存
	memset(iot_full_buff,0,iot_full_buff_len);
	iot_full_buff_len=0;
	while(strstr((char*)iot_full_buff,"OK")==NULL)
	{
		HAL_UARTEx_ReceiveToIdle(&huart3,iot_buff,IOT_BUFF_MAX_LEN,&iot_buff_len,1000);
		iot_full_buff_len+=iot_buff_len;
		memset(iot_buff,0,iot_buff_len);
		iot_buff_len=0;
	}
	debug_println("%s", iot_full_buff);

}
void In_QS100_Init(void)
{
	//1.初始化芯片
	MX_USART3_UART_Init();
	//2.唤醒芯片
	In_QS100_Wkup();
	//3.软件重启芯片
	Int_QS100_Reset();
	//4.打开串口回显，该命令用于在 AT 命令模式下，回显串口收到的数据到串口。ATE0:不回显；ATE1:需要回显。默认为不回显且掉电/断电之后指令不保存
	Int_QS100_Send_Cmd("ATE1\r\n");
	//5.查询软件版本信息
	Int_QS100_Send_Cmd("AT+CGMR\r\n");
}

//在qs100芯片上创建客户端
CommonStatus Int_QS100_Create_Client(uint8_t *socket)
{
	//发送创建客户端的命令
	Int_QS100_Send_Cmd("AT+NSOCR=STREAM,6,0,0\r\n");
	//接收返回的socket的值
	if(strstr((char*)iot_full_buff,"OK")==NULL)
	{
		return COMMON_ERROR;	
	}
	    /**
     *  AT+NSOCR=STREAM,6,0,0
        +NSOCR:0
        OK
     */
	char* tmp=strstr((char*)iot_full_buff,"+NSOCR:");//为了获取socket的编号的指针变量
	debug_println("socket:%s", tmp);
	//由于该socket代表一个字符也就是字符‘0’其ascii码值为48
	*socket = tmp[7] - 48;
	debug_println("socket11:%d", *socket);
	return COMMON_OK;
}

CommonStatus Int_QS100_Connect_Server(uint8_t socket, uint8_t *ip, uint16_t port)
{
	//拼接命令
	uint8_t cmd[64]={0};
	sprintf((char*)cmd,"AT+NSOCO=%d,%s,%d\r\n",socket,ip,port);
	//发送连接命令
	Int_QS100_Send_Cmd(cmd);
	//判断连接成功还是失败==》返回Ok或error
	if(strstr((char*)iot_full_buff,"OK")==NULL)
	{
		return COMMON_ERROR;
	
	}
	return COMMON_OK;
}
CommonStatus Int_QS100_Close_Client(uint8_t socket)
{
    //拼接命令
	uint8_t cmd[64];
	sprintf((char*)cmd,"AT+NSOCL=%d\r\n",socket);
	//发送拼接的命令
	Int_QS100_Send_Cmd(cmd);
	//判断关闭是否成功
	if(strstr((char*)iot_full_buff,"OK")==NULL)
	{
		return COMMON_ERROR;
	
	}
	return COMMON_OK;	
}
// 拼接命令为什么在外面拼接命令因为
uint8_t cmd[512] = {0};
CommonStatus Int_QS100_Send_Data_to_Server(uint8_t socket, uint8_t *pData, uint16_t len)
{
	// 拼接命令由于该命令包含发送的数据故定义为512
     uint8_t cmd[512] = {0};
	 //需要将数据转换为16进制字符串，而原本一个字节变为两个16进制位因为在16进制中两个数字代表一个字节 11111111(一个字节)==》1111 1111(两个16进制位)
	 uint16_t hex_len=len*2+1;//加1是为了填补\0构成字符串
	 uint8_t hex_data[hex_len];
	 memset(hex_data,0,hex_len);
	 for (uint16_t i = 0; i < len; i++)
    {
        sprintf((char *)hex_data + i * 2, "%02X", pData[i]);//X代表一个字节转化为16进制位数，2代表两个字段宽度，0代表0填充，sprintf是拼接为字符串
    }
	sprintf((char *)cmd, "AT+NSOSD=%d,%d,%s,0x200,%d\r\n", socket, len, hex_data, SEQUENCE);
    debug_println("%s", pData);
	// 发送命令
	Int_QS100_Send_Cmd(cmd);
	debug_println("%s", pData);
    // 发送数据成功和失败 => 不等于对方收到数据了 => ACK机制 => 回复ACK
    memset(cmd, 0, sizeof(cmd));
	// 发送确认收到ACK的命令
	sprintf((char *)cmd, "AT+SEQUENCE=%d,%d\r\n", socket, SEQUENCE);
	 // 发送确认收到ACK的命令
    /**
     *  AT+SEQUENCE=0,1

        2//1代表发送成功 0代表发送不成功 2代表发送中

        OK
     */
	char tmp =0xff;//初始化一个字符的大小
	while (tmp != '0' && tmp != '1')
    {
        // 手动在这里加延迟
        Com_Delay_ms(5);
        Int_QS100_Send_Cmd(cmd);
        tmp = iot_full_buff[iot_full_buff_len - 9];//找到0，1，2出现的位置
    }
	if(tmp==0)
	{
	   return COMMON_ERROR;
	}
	return COMMON_OK;


}
CommonStatus Int_QS100_SendData(uint8_t *pData,uint16_t len)
{
	CommonStatus status = COMMON_ERROR;//开始的时候肯定上面的函数都是失败的
	int8_t count = 5;//重复运行上述定义的函数的容忍次数
	//1.开始在qs100芯片上创建客户端
	uint8_t socket = 0xff;
	while(status==COMMON_ERROR&count>0)
	{
	   status=Int_QS100_Create_Client(&socket);
	   count--;	
	}
	if(count==0)
	{
	    // 重试次数全部用完了
        debug_println("QS100不能连接外网");
        return COMMON_ERROR;
	}
    status = COMMON_ERROR;//开始的时候肯定上面的函数都是失败的
	count = 5;//重复运行上述定义的函数的容忍次数
	//2.连接服务端
	while(status==COMMON_ERROR&count>0)
	{
	   status=Int_QS100_Connect_Server(socket, HTTP_SERVER_IP, HTTP_SERVER_PORT);
	   count--;	
	}
	if(count==0)
	{
	    // 重试次数全部用完了
        debug_println("QS100连接服务端失败");
        return COMMON_ERROR;
	}
	status = COMMON_ERROR;//开始的时候肯定上面的函数都是失败的
	count = 5;//重复运行上述定义的函数的容忍次数
	while(status==COMMON_ERROR&count>0)
	{
	   status=Int_QS100_Send_Data_to_Server(socket, pData, len);
	   count--;	
	}
	if(count==0)
	{
	    // 重试次数全部用完了
        debug_println("QS100发送数据失败");
        return COMMON_ERROR;
	}
	status = COMMON_ERROR;//开始的时候肯定上面的函数都是失败的
	count = 5;//重复运行上述定义的函数的容忍次数
	while(status==COMMON_ERROR&count>0)
	{
	   status=Int_QS100_Close_Client(socket);
	   count--;	
	}
	if(count==0)
	{
	    // 重试次数全部用完了
        debug_println("QS100关闭客户端失败");
        return COMMON_ERROR;
	}
	Com_Delay_s(1);//延迟一次确保客户端关闭成功
    return COMMON_OK;				
}

void Int_QS100_Enter_Low_Power(void)
{
	uint8_t *cmd="AT+FASTOFF=0\r\n";
	Int_QS100_Send_Cmd(cmd);
}

void Int_QS100_Exit_Low_Power(void)
{
     In_QS100_Wkup();
}