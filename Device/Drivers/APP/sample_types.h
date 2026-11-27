#ifndef SAMPLE_TYPES_H
#define SAMPLE_TYPES_H

#include <stdint.h>

//采样公共类型：只描述数据
typedef enum
{
	SAMPLE_WAITING = 0,     //还没拿到数据(刚上电)
	SAMPLE_VALID,           //数据有效
	SAMPLE_ERROR,           //采样出错(校验失败/通信失败)
	SAMPLE_STALE            //数据过期, 不能当作当前值
}SampleStatus;

//距离采样，单位 mm；时间单位 ms（当前 APP 尚未使用此结构）
typedef struct
{
	SampleStatus status;
	uint16_t     mm;
	uint32_t     sampled_ms;
}DistanceSample;

//温湿度采样，单位 0.1℃、0.1%RH；时间单位 ms
typedef struct
{
	//这份数据靠不靠谱：还没读到 / 有效 / 读失败 / 过期
	SampleStatus status;
	int16_t      temp_c10;      //0.1℃  温度
	uint16_t     rh10;          //0.1%RH  湿度
	uint32_t     sampled_ms;    //这份数据是什么时候测的（毫秒时间戳）
}EnvSample;

#endif
