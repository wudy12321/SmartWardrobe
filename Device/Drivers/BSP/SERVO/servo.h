#ifndef __SERVO_H
#define __SERVO_H

//导入依赖
#include "./SYSTEM/sys/sys.h"

//初始化
void SG90_Init(void);
//设置角度
void SG90_SetAngle(uint8_t angle);
void Servo_SetOpen(void);
void Servo_SetClose(void);
#endif
