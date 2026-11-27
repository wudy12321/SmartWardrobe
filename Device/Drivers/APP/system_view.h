#ifndef SYSTEM_VIEW_H
#define SYSTEM_VIEW_H

#include "sample_types.h"
#include "door.h"
#include "environment.h"

//APP 汇总的系统状态，由 APP 填写，OLED 负责读取和显示
typedef struct
{
	PersonState person;//柜子前面是否有人
	EnvState    env;//温湿度超是否超限
	EnvSample   reading;//拿到的具体温湿度数据
	
	uint8_t     door_open_cmd;
	uint8_t     fan_on_cmd;
	uint8_t     light_on_cmd;
	uint8_t     alarm_on_cmd;
}SystemView;

#endif
