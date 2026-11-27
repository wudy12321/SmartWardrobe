#ifndef __IIC_H
#define __IIC_H

//公共头文件
#include "./SYSTEM/sys/sys.h"

//I2C句柄
extern I2C_HandleTypeDef g_i2c_handle;

//初始化 I2C1: PB6=SCL, PB7=SDA, 100kHz, 7位地址
void IIC_Init(void);

//探测某个8位地址有没有器件应答, 返回 0 = 有应答
uint8_t IIC_Probe(uint16_t addr8);

#endif
