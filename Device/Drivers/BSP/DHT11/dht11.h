#ifndef __DHT11_H
#define __DHT11_H

//包含基础头文件
#include "./SYSTEM/sys/sys.h"
#include "./SYSTEM/delay/delay.h"

//引脚移植的宏定义:PA4
#define DHT11_GPIO_PORT 			GPIOA
#define DHT11_GPIO_PIN 		 		GPIO_PIN_11
#define DHT11_GPIO_CLK_ENABLE() 	__HAL_RCC_GPIOA_CLK_ENABLE()

//输出数据信号宏函数
#define DHT11_DQ(x) do{ x ? HAL_GPIO_WritePin(DHT11_GPIO_PORT,DHT11_GPIO_PIN,GPIO_PIN_SET) : \
														HAL_GPIO_WritePin(DHT11_GPIO_PORT,DHT11_GPIO_PIN,GPIO_PIN_RESET); \
										}while(0)
//输入读取信号宏函数
#define DHT11_READ() HAL_GPIO_ReadPin(DHT11_GPIO_PORT,DHT11_GPIO_PIN)

//初始化
void DHT11_Init(void);
//引脚切换为输出模式
void DHT11_Output(void);
//引脚切换为输入模式
void DHT11_Input(void);

//发送起始信号
void DHT11_Start(void);
//校验DHT11是否在线(接收从机响应信号)
uint8_t DHT11_Check(void);

//接收从机返回的单字节数据
uint8_t DHT11_ReadByte(void);
//读取温湿度数据(从读取的5个字节中，提取温湿度数据)
uint8_t DHT11_ReadData(uint8_t * temp,uint8_t * humi);


#endif
