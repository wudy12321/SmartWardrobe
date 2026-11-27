#ifndef __ENVIRONMENT_H
#define __ENVIRONMENT_H

#include <stdint.h>

//环境状态由环境判断模块定义，供 APP 和显示模块使用
typedef enum
{
	ENV_UNKNOWN = 0,        //未知
	ENV_NORMAL,             //温湿度都在范围内
	ENV_HIGH,               //至少一路超上限
	ENV_FAULT               //传感器故障, 不能算正常
}EnvState;

//初始化环境判断模块 
void Environment_Init(void);

//根据当前温度、湿度和时间，更新环境状态

// temp_c：温度，单位 ℃
// humi_rh：湿度，单位 %RH
// now_ms：当前系统时间，单位 ms
void Environment_Update(int16_t temp_c,
                        uint16_t humi_rh,
                        uint32_t now_ms);

//获取当前环境状态 
EnvState Environment_GetState(void);

//获取报警请求

//返回 1：需要报警
//返回 0：不需要报警
uint8_t Environment_GetAlarmRequest(void);

/* 传感器读取失败或数据过期时调用。 */
void Environment_Invalidate(void);

#endif
