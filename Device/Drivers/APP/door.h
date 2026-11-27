#ifndef __DOOR_H
#define __DOOR_H

#include <stdint.h>

//人员状态由门控模块定义，供 APP 和显示模块使用
typedef enum
{
	PERSON_UNKNOWN = 0,     //开机未知
	PERSON_ABSENT,          //已确认无人
	PERSON_PRESENT          //已确认有人
}PersonState;

//初始化
void Door_Init(void);
//当前距离，当前计时值
void Door_Update(uint16_t distance_cm, uint32_t now_ms);

// 获取当前人员状态
PersonState Door_GetPersonState(void);

#endif
